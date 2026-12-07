"""Build one host-native UE Shipping archive; never publish build intermediates."""
import argparse
import hashlib
import platform
from pathlib import Path
import re
import shutil
import subprocess
import tempfile


def main():
    parser = argparse.ArgumentParser()
    parser.add_argument('--engine', required=True, type=Path)
    parser.add_argument('--version', required=True)
    args = parser.parse_args()
    if not re.fullmatch(r'v[0-9]+\.[0-9]+\.[0-9]+', args.version):
        parser.error('expected a version such as v1.0.0')
    target = {'Windows': 'Win64', 'Darwin': 'Mac', 'Linux': 'Linux'}[platform.system()]
    root = Path(__file__).resolve().parents[1]
    output = root / 'Artifacts'
    output.mkdir(exist_ok=True)
    uat = args.engine.resolve() / 'Engine/Build/BatchFiles' / ('RunUAT.bat' if target == 'Win64' else 'RunUAT.sh')
    with tempfile.TemporaryDirectory(dir=output) as stage:
        subprocess.run([str(uat), 'BuildCookRun', '-project=' + str(root / 'DiceMiniGame.uproject'),
                        '-platform=' + target, '-clientconfig=Shipping', '-build', '-cook', '-stage',
                        '-pak', '-iostore', '-archive', '-archivedirectory=' + stage, '-nodebuginfo', '-unattended', '-nop4'], check=True)
        archive = Path(shutil.make_archive(str(output / ('DiceMiniGame-' + args.version + '-' + target)),
                                           'zip' if target == 'Win64' else 'gztar', stage))
    digest = hashlib.sha256()
    with archive.open('rb') as f:
        for block in iter(lambda: f.read(1024 * 1024), b''):
            digest.update(block)
    archive.with_name(archive.name + '.sha256').write_text(digest.hexdigest() + '  ' + archive.name + '\n', encoding='ascii')
    print(archive)


if __name__ == '__main__':
    main()
