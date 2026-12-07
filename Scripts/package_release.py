"""Build one UE Shipping package for a supported platform; never publish build intermediates."""
import argparse
import hashlib
import os
import platform
import re
import shutil
import subprocess
import tempfile
from pathlib import Path

TARGETS = {
    ('Windows', 'auto'): (['Win64'], 'zip'),
    ('Darwin', 'auto'): (['Mac'], 'gztar'),
    ('Linux', 'auto'): (['Linux'], 'gztar'),
    ('Windows', 'android'): (['Android'], 'zip'),
    ('Linux', 'android'): (['Android'], 'zip'),
    ('Darwin', 'android'): (['Android'], 'zip'),
}


def find_tools(android_home):
    """Locate zipalign/apksigner from the build-tools revision that UE expects."""
    builds = sorted((android_home / 'build-tools').glob('*'), reverse=True) if (android_home / 'build-tools').is_dir() else []
    if not builds:
        return None, None
    tools = builds[0]
    return tools / ('zipalign.exe' if os.name == 'nt' else 'zipalign'), tools / ('apksigner.bat' if os.name == 'nt' else 'apksigner')


def signing_material(java_home):
    signing = Path(os.environ.get('DICE_ANDROID_SIGNING', 'Z:/DiceToolchains/android-signing'))
    keystore = signing / 'release.keystore'
    store_password = signing / 'keystore-password.txt'
    key_password = signing / 'key-password.txt'
    if not keystore.is_file():
        signing.mkdir(parents=True, exist_ok=True)
        password = hashlib.sha256(os.urandom(32)).hexdigest()[:24]
        keytool = (java_home / 'bin' / 'keytool.exe') if java_home and (java_home / 'bin' / 'keytool.exe').is_file() else Path('keytool')
        subprocess.run([str(keytool), '-genkeypair', '-keystore', str(keystore), '-alias', 'diceminigame', '-keyalg', 'RSA',
                        '-keysize', '2048', '-validity', '10000', '-storepass', password, '-keypass', password,
                        '-dname', 'CN=DiceMiniGame, O=DiceMiniGame'], check=True)
        store_password.write_text(password + '\n', encoding='ascii')
        key_password.write_text(password + '\n', encoding='ascii')
    return keystore, store_password, key_password


def sign_apk(apk, android_home, java_home):
    align, signer = find_tools(android_home)
    if not align or not signer:
        raise SystemExit('Android build-tools not found in ' + str(android_home))
    keystore, keystore_password, key_password = signing_material(java_home)
    aligned = apk.with_name('aligned-' + apk.name)
    subprocess.run([str(align), '-f', '-p', '4', str(apk), str(aligned)], check=True)
    subprocess.run([str(signer), 'sign', '--ks', str(keystore), '--ks-key-alias', 'diceminigame',
                    '--ks-pass', 'file:' + str(keystore_password), '--key-pass', 'file:' + str(key_password),
                    '--out', str(apk), str(aligned)], check=True)
    aligned.unlink()
    subprocess.run([str(signer), 'verify', '--print-certs', str(apk)], check=True, stdout=subprocess.DEVNULL)


def main():
    parser = argparse.ArgumentParser()
    parser.add_argument('--engine', required=True, type=Path)
    parser.add_argument('--version', required=True)
    parser.add_argument('--platform', default='auto', choices=['auto', 'android'])
    args = parser.parse_args()
    if not re.fullmatch(r'v[0-9]+\.[0-9]+\.[0-9]+', args.version):
        parser.error('expected a version such as v1.0.0')
    platforms, format = TARGETS[(platform.system(), args.platform)]
    root = Path(__file__).resolve().parents[1]
    output = root / 'Artifacts'
    output.mkdir(exist_ok=True)
    host = {'Windows': 'Win64', 'Linux': 'Linux', 'Darwin': 'Mac'}[platform.system()]
    uat = args.engine.resolve() / 'Engine/Build/BatchFiles' / ('RunUAT.bat' if host == 'Win64' else 'RunUAT.sh')
    android_home = Path(os.environ.get('ANDROID_HOME', 'Z:/DiceToolchains/android-sdk'))
    saved_config = None
    if args.platform == 'android':
        java_home = Path(os.environ['JAVA_HOME']) if 'JAVA_HOME' in os.environ else None
        keystore, store_password, key_password = signing_material(java_home)
        android_intermediate = root / 'Intermediate' / 'Android' / 'arm64'
        android_intermediate.mkdir(parents=True, exist_ok=True)
        shutil.copy2(keystore, android_intermediate / 'dice-release.keystore')
        config = root / 'Config' / 'DefaultEngine.ini'
        saved_config = config.read_bytes()
        settings = ('\n[/Script/AndroidRuntimeSettings.AndroidRuntimeSettings]\n'
                    'KeyStore=dice-release.keystore\nKeyAlias=diceminigame\n'
                    'KeyStorePassword=' + store_password.read_text().strip() + '\n'
                    'KeyPassword=' + key_password.read_text().strip() + '\n')
        config.write_bytes(saved_config + settings.encode('utf-8'))
    try:
        with tempfile.TemporaryDirectory(dir=output) as stage:
            cmd = [str(uat), 'BuildCookRun', '-project=' + str(root / 'DiceMiniGame.uproject'),
                   '-platform=' + '+'.join(platforms), '-clientconfig=Shipping', '-build', '-cook', '-stage',
                   '-pak', '-iostore', '-archive', '-archivedirectory=' + stage, '-nodebuginfo', '-unattended', '-nop4']
            if args.platform == 'android':
                cmd += ['-distribution', '-cookflavor=ASTC', '-package']
            subprocess.run(cmd, check=True)
            if args.platform == 'android':
                apks = list(Path(stage).rglob('*.apk'))
                if not apks:
                    raise SystemExit('no APK produced')
                for apk in apks:
                    sign_apk(apk, android_home, Path(os.environ['JAVA_HOME']) if 'JAVA_HOME' in os.environ else None)
            suffix = 'Android' if args.platform == 'android' else platforms[0]
            archive = Path(shutil.make_archive(str(output / ('DiceMiniGame-' + args.version + '-' + suffix)), format, stage))
    finally:
        if saved_config is not None:
            config.write_bytes(saved_config)
    digest = hashlib.sha256()
    with archive.open('rb') as f:
        for block in iter(lambda: f.read(1024 * 1024), b''):
            digest.update(block)
    archive.with_name(archive.name + '.sha256').write_text(digest.hexdigest() + '  ' + archive.name + '\n', encoding='ascii')
    print(archive)


if __name__ == '__main__':
    main()
