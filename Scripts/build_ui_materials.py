# -*- coding: utf-8 -*-
"""对战 HUD 的 UI 材质生成脚本。

用法（编辑器启动时跑一次，或控制台 ``py <path>/build_ui_materials.py``）：

    UnrealEditor.exe DiceMiniGame.uproject -ExecCmds="py Z:/Temp/dice_ui/build_ui_materials.py"

产物（/Game/UI/Materials）：
    M_UI_InkField   全屏背景：血墨有机边框 + 中心压暗 + 缓慢蠕动
    M_UI_Slab       中央石板：石纹噪点 + 裂纹 + 圆角 + 内暗角
    M_UI_DieTile    骰子格：圆角骨面 + 墨边 + 纸纹 + 外发光（预览/选中）
    M_UI_PaneFrame  机位窗：圆角 + 暗角 + 扫描线 + 玻璃调色 + 显影
    M_UI_Rune       角色纹章：程序化墨环 + 放射刻痕（没有立绘时的占位）
    M_UI_Panel      通用面板底：圆角 + 颗粒 + 细描边

约定：
    * 全部是 Material Domain = User Interface、Unlit、Translucent；
    * 图形算法集中在 MaterialExpressionCustom 里（HLSL），节点少、编译快、好读；
    * 每个材质都乘 VertexColor，所以 C++ 里 SetColorAndOpacity 就能整体调色；
    * 使用直通 Alpha（RGB 不乘覆盖率），由 Translucent 混合处理圆角。

按工程记录生成器版本，原地更新资产。DICE_UI_FORCE_REBUILD=1 可强制重建。
"""

import unreal

FOLDER = "/Game/UI/Materials"
MEL = unreal.MaterialEditingLibrary
EAL = unreal.EditorAssetLibrary

ERRORS = []


def log(msg):
    unreal.log("[DiceUI] " + str(msg))


# --------------------------------------------------------------------------- HLSL

INK_FIELD = """
float2 p = UV - 0.5;
float2 ap = abs(p) * 2.0;
float edge = max(ap.x, ap.y);
float n1 = sin(UV.x * NoiseScale + T * 0.06) * sin(UV.y * NoiseScale * 0.8 - T * 0.05);
float n2 = sin(UV.x * NoiseScale * 2.6 - T * 0.13 + 1.3) * sin(UV.y * NoiseScale * 1.9 + T * 0.09 + 0.7);
float wob = (n1 * 0.55 + n2 * 0.45) * 0.09;
float inkMask = smoothstep(1.0 - EdgeWidth, 1.0 - EdgeWidth + 0.30, edge + wob);
float vein = smoothstep(0.45, 0.95, abs(n2)) * inkMask;
float3 col = lerp(CenterColor, InkColor, saturate(inkMask * 0.95 + vein * 0.35));
float vig = smoothstep(0.35, 1.15, edge);
col *= (1.0 - vig * 0.55);
return float4(col * VTint, 1.0);
"""

SLAB = """
float2 p = UV - 0.5;
float2 q = abs(p) - (float2(0.5, 0.5) - CornerRadius);
float d = length(max(q, 0.0)) + min(max(q.x, q.y), 0.0) - CornerRadius;
float inside = saturate(-d * 260.0);
float g1 = sin((UV.x * 23.0 + 3.0) * 3.7 + sin(UV.y * 17.0) * 2.3) * 0.5 + 0.5;
float g2 = sin((UV.x * 61.0 - 0.5) * 2.1 + sin(UV.y * 53.0) * 1.7) * 0.5 + 0.5;
float g3 = sin((UV.x * 7.0 + UV.y * 11.0) * 5.3 + sin(UV.x * 31.0 - UV.y * 23.0) * 1.9) * 0.5 + 0.5;
float grain = (g1 * 0.40 + g2 * 0.35 + g3 * 0.25 - 0.5) * Grain;
float crack = smoothstep(0.86, 1.0, g2 * 0.6 + g3 * 0.55);
float depth = saturate(-d * 2.0);
float3 col = lerp(StoneShadow, Stone, saturate(0.52 + grain * 0.16 + depth * 0.30));
col = lerp(col, Ink, crack * 0.22);
float vig = smoothstep(0.0, 0.62, length(p));
col *= (1.0 - vig * 0.30);
float rim = smoothstep(0.006, 0.0, abs(d + 0.004));
col += float3(0.35, 0.32, 0.28) * rim * 0.35;
float a = inside;
return float4(col * VTint, a);
"""

DIE_TILE = """
float2 p = UV - 0.5;
float2 q = abs(p) - (float2(0.5, 0.5) - CornerRadius);
float d = length(max(q, 0.0)) + min(max(q.x, q.y), 0.0) - CornerRadius;
float a = saturate(-d * 220.0);
float tt = -d;
float g = sin(UV.x * 39.0 + Seed) * sin(UV.y * 43.0 - Seed) * 0.5 + sin((UV.x + UV.y) * 29.0 + Seed * 1.7) * 0.5;
float3 col = Fill * (0.92 + g * 0.08);
float band = 1.0 - smoothstep(0.0, 0.085, tt);
col = lerp(col, Ink, band * 0.85);
col *= 1.0 - smoothstep(0.13, 0.30, tt) * 0.16;
float halo = smoothstep(0.022, 0.0, abs(d - 0.008));
col += GlowColor * Glow * (halo * 1.4 + 0.10);
float alpha = saturate(a + Glow * halo * 0.6);
return float4(col * VTint, alpha);
"""

PANE = """
float2 p = UV - 0.5;
float2 q = abs(p) - (float2(0.5, 0.5) - 0.022);
float d = length(max(q, 0.0)) + min(max(q.x, q.y), 0.0) - 0.022;
float inside = saturate(-d * 200.0);
float tt = -d;
float vig = smoothstep(0.0, 0.58, length(p));
float3 col = Src * (1.0 - vig * Vignette * 0.95);
col = lerp(FrameColor * 0.05, col, SrcWeight);
float scan = 0.5 + 0.5 * sin(UV.y * 220.0 + T * ScanSpeed);
col *= 0.95 + scan * 0.05;
float sweep = exp(-pow((frac(T * 0.09) - UV.y) * 6.5, 2.0));
col += FrameColor * sweep * 0.12;
float lum = dot(col, float3(0.3, 0.59, 0.11));
col = lerp(col, float3(lum, lum, lum) * FrameColor * 1.6, 0.22);
float band = 1.0 - smoothstep(0.0, 0.018, tt);
col = lerp(col, FrameColor * 0.6, band * 0.9);
float2 cp = abs(p) * 2.0;
float ticks = step(0.90, cp.x) * step(0.90, cp.y) + step(0.82, cp.x) * step(0.96, cp.y) * 0.6 + step(0.96, cp.x) * step(0.82, cp.y) * 0.6;
col += FrameColor * ticks * 0.5;
float alpha = inside * Reveal;
return float4(col * VTint, alpha);
"""

RUNE = """
float2 p = UV - 0.5;
float r = length(p);
float ang = atan2(p.y, p.x);
float ring = smoothstep(0.020, 0.0, abs(r - 0.30)) + smoothstep(0.016, 0.0, abs(r - 0.36)) * 0.6 + smoothstep(0.012, 0.0, abs(r - 0.44)) * 0.35;
float spokes = pow(abs(sin(ang * 7.0 + T * 0.15 + Seed)), 14.0) * smoothstep(0.28, 0.34, r) * smoothstep(0.46, 0.38, r);
float glyph = pow(abs(sin(ang * 13.0 - T * 0.08)), 22.0) * smoothstep(0.14, 0.22, r) * smoothstep(0.30, 0.22, r);
float core = smoothstep(0.16, 0.0, r) * 0.22;
float3 col = Ink * (ring + spokes * 0.7 + glyph * 0.6 + core) + Accent * (spokes + glyph) * 0.25;
float alpha = saturate(ring + spokes + glyph + core);
return float4(col * VTint, alpha);
"""

PANEL = """
float2 p = UV - 0.5;
float2 q = abs(p) - (float2(0.5, 0.5) - CornerRadius);
float d = length(max(q, 0.0)) + min(max(q.x, q.y), 0.0) - CornerRadius;
float inside = saturate(-d * 220.0);
float g = sin(UV.x * 57.0 + 1.7) * sin(UV.y * 61.0 - 0.4);
float3 col = Color * (0.96 + g * 0.04);
col *= 1.0 - smoothstep(0.0, 0.55, length(p)) * 0.25;
float rim = smoothstep(0.008, 0.0, abs(d + 0.005));
col += Color * rim * 0.6;
float a = inside;
return float4(col * VTint, a);
"""


# --------------------------------------------------------------------------- builder

class MaterialBuilder(object):
    """重建材质：已有资产不清盘（避免「被其他资产引用」时删除失败），只清空节点图重建。"""

    def __init__(self, name):
        self.name = name
        path = FOLDER + "/" + name
        if EAL.does_asset_exist(path):
            self.mat = unreal.load_asset(path)
            MEL.delete_all_material_expressions(self.mat)
        else:
            self.mat = unreal.AssetToolsHelpers.get_asset_tools().create_asset(
                name, FOLDER, unreal.Material, unreal.MaterialFactoryNew())
        self.mat.set_editor_property("material_domain", unreal.MaterialDomain.MD_UI)
        self.mat.set_editor_property("blend_mode", unreal.BlendMode.BLEND_TRANSLUCENT)
        self.mat.set_editor_property("shading_model", unreal.MaterialShadingModel.MSM_UNLIT)
        self.mat.set_editor_property("two_sided", False)
        self.x = -1500

    def expr(self, cls, x=0, y=0):
        return MEL.create_material_expression(self.mat, cls, x, y)

    def scalar(self, name, value, x=None, y=0):
        node = self.expr(unreal.MaterialExpressionScalarParameter, self.x if x is None else x, y)
        node.set_editor_property("parameter_name", name)
        node.set_editor_property("default_value", float(value))
        self.x += 200
        return node

    def vector(self, name, color, x=None, y=200):
        node = self.expr(unreal.MaterialExpressionVectorParameter, self.x if x is None else x, y)
        node.set_editor_property("parameter_name", name)
        node.set_editor_property("default_value", color)
        self.x += 200
        return node

    def standard(self):
        uv = self.expr(unreal.MaterialExpressionTextureCoordinate, -1500, -320)
        time = self.expr(unreal.MaterialExpressionTime, -1500, -120)
        vcolor = self.expr(unreal.MaterialExpressionVertexColor, -1500, 420)
        return uv, time, vcolor

    def custom(self, code, input_names):
        node = self.expr(unreal.MaterialExpressionCustom, 1100, 0)
        node.set_editor_property("code", code)
        node.set_editor_property("output_type", unreal.CustomMaterialOutputType.CMOT_FLOAT4)
        node.set_editor_property("description", self.name)
        inputs = []
        for input_name in input_names:
            ci = unreal.CustomInput()
            ci.set_editor_property("input_name", input_name)
            inputs.append(ci)
        node.set_editor_property("inputs", inputs)
        return node

    @staticmethod
    def link(from_node, to_node, to_input, from_output=""):
        MEL.connect_material_expressions(from_node, from_output, to_node, to_input)

    def finish(self, custom_node):
        mask = self.expr(unreal.MaterialExpressionComponentMask, 1500, 300)
        mask.set_editor_property("r", False)
        mask.set_editor_property("g", False)
        mask.set_editor_property("b", False)
        mask.set_editor_property("a", True)
        self.link(custom_node, mask, "")

        MEL.connect_material_property(custom_node, "", unreal.MaterialProperty.MP_EMISSIVE_COLOR)
        MEL.connect_material_property(mask, "", unreal.MaterialProperty.MP_OPACITY)
        MEL.layout_material_expressions(self.mat)
        MEL.recompile_material(self.mat)
        if EAL.save_loaded_asset(self.mat):
            log("built " + self.name)
        else:
            raise RuntimeError("save failed (editor busy / PIE running?)")


def build_ink_field():
    m = MaterialBuilder("M_UI_InkField")
    uv, time, vcolor = m.standard()
    center = m.vector("CenterColor", unreal.LinearColor(0.043, 0.035, 0.055, 1.0))
    ink = m.vector("InkColor", unreal.LinearColor(0.45, 0.045, 0.055, 1.0))
    edge = m.scalar("EdgeWidth", 0.24)
    noise = m.scalar("NoiseScale", 7.0)
    c = m.custom(INK_FIELD, ["UV", "T", "VTint", "CenterColor", "InkColor", "EdgeWidth", "NoiseScale"])
    m.link(uv, c, "UV")
    m.link(time, c, "T")
    m.link(vcolor, c, "VTint")
    m.link(center, c, "CenterColor")
    m.link(ink, c, "InkColor")
    m.link(edge, c, "EdgeWidth")
    m.link(noise, c, "NoiseScale")
    m.finish(c)


def build_slab():
    m = MaterialBuilder("M_UI_Slab")
    uv, time, vcolor = m.standard()
    stone = m.vector("Stone", unreal.LinearColor(0.46, 0.41, 0.355, 1.0))
    shadow = m.vector("StoneShadow", unreal.LinearColor(0.135, 0.115, 0.115, 1.0))
    ink = m.vector("Ink", unreal.LinearColor(0.075, 0.06, 0.075, 1.0))
    corner = m.scalar("CornerRadius", 0.055)
    grain = m.scalar("Grain", 1.0)
    c = m.custom(SLAB, ["UV", "T", "VTint", "Stone", "StoneShadow", "Ink", "CornerRadius", "Grain"])
    m.link(uv, c, "UV")
    m.link(time, c, "T")
    m.link(vcolor, c, "VTint")
    m.link(stone, c, "Stone")
    m.link(shadow, c, "StoneShadow")
    m.link(ink, c, "Ink")
    m.link(corner, c, "CornerRadius")
    m.link(grain, c, "Grain")
    m.finish(c)


def build_die_tile():
    m = MaterialBuilder("M_UI_DieTile")
    uv, time, vcolor = m.standard()
    fill = m.vector("Fill", unreal.LinearColor(0.90, 0.86, 0.78, 1.0))
    ink = m.vector("Ink", unreal.LinearColor(0.09, 0.075, 0.07, 1.0))
    glow_color = m.vector("GlowColor", unreal.LinearColor(1.0, 0.72, 0.25, 1.0))
    glow = m.scalar("Glow", 0.0)
    corner = m.scalar("CornerRadius", 0.10)
    seed = m.scalar("Seed", 0.0)
    c = m.custom(DIE_TILE, ["UV", "T", "VTint", "Fill", "Ink", "GlowColor", "Glow", "CornerRadius", "Seed"])
    m.link(uv, c, "UV")
    m.link(time, c, "T")
    m.link(vcolor, c, "VTint")
    m.link(fill, c, "Fill")
    m.link(ink, c, "Ink")
    m.link(glow_color, c, "GlowColor")
    m.link(glow, c, "Glow")
    m.link(corner, c, "CornerRadius")
    m.link(seed, c, "Seed")
    m.finish(c)


def build_pane():
    m = MaterialBuilder("M_UI_PaneFrame")
    uv, time, vcolor = m.standard()

    tex_param = m.expr(unreal.MaterialExpressionTextureObjectParameter, -1200, -600)
    tex_param.set_editor_property("parameter_name", "CaptureTexture")
    if not tex_param.get_editor_property("texture"):
        tex_param.set_editor_property("texture", unreal.load_asset("/Engine/EngineResources/WhiteSquareTexture"))

    sample = m.expr(unreal.MaterialExpressionTextureSample, -900, -600)
    m.link(tex_param, sample, "tex")
    m.link(uv, sample, "UVs")

    frame_color = m.vector("FrameColor", unreal.LinearColor(0.72, 0.66, 0.54, 1.0))
    reveal = m.scalar("Reveal", 1.0)
    vignette = m.scalar("Vignette", 1.0)
    scan = m.scalar("ScanSpeed", 2.0)
    src_weight = m.scalar("SrcWeight", 0.0)

    c = m.custom(PANE, ["UV", "T", "VTint", "Src", "FrameColor", "Reveal", "Vignette", "ScanSpeed", "SrcWeight"])
    m.link(uv, c, "UV")
    m.link(time, c, "T")
    m.link(vcolor, c, "VTint")
    m.link(sample, c, "Src")
    m.link(frame_color, c, "FrameColor")
    m.link(reveal, c, "Reveal")
    m.link(vignette, c, "Vignette")
    m.link(scan, c, "ScanSpeed")
    m.link(src_weight, c, "SrcWeight")
    m.finish(c)


def build_rune():
    m = MaterialBuilder("M_UI_Rune")
    uv, time, vcolor = m.standard()
    ink = m.vector("Ink", unreal.LinearColor(0.62, 0.58, 0.50, 1.0))
    accent = m.vector("Accent", unreal.LinearColor(0.62, 0.08, 0.10, 1.0))
    seed = m.scalar("Seed", 0.0)
    c = m.custom(RUNE, ["UV", "T", "VTint", "Ink", "Accent", "Seed"])
    m.link(uv, c, "UV")
    m.link(time, c, "T")
    m.link(vcolor, c, "VTint")
    m.link(ink, c, "Ink")
    m.link(accent, c, "Accent")
    m.link(seed, c, "Seed")
    m.finish(c)


def build_panel():
    m = MaterialBuilder("M_UI_Panel")
    uv, time, vcolor = m.standard()
    color = m.vector("Color", unreal.LinearColor(0.075, 0.065, 0.075, 0.85))
    corner = m.scalar("CornerRadius", 0.08)
    c = m.custom(PANEL, ["UV", "T", "VTint", "Color", "CornerRadius"])
    m.link(uv, c, "UV")
    m.link(time, c, "T")
    m.link(vcolor, c, "VTint")
    m.link(color, c, "Color")
    m.link(corner, c, "CornerRadius")
    m.finish(c)


def run():
    import hashlib
    import os
    from pathlib import Path

    source = Path(__file__)
    stamp = Path(unreal.Paths.convert_relative_path_to_full(unreal.Paths.project_saved_dir())) / "DiceUI" / "materials.sha256"
    digest = hashlib.sha256(source.read_bytes()).hexdigest()
    targets = {"InkField": build_ink_field, "Slab": build_slab, "DieTile": build_die_tile,
               "PaneFrame": build_pane, "Rune": build_rune, "Panel": build_panel}
    current = stamp.is_file() and stamp.read_text().strip() == digest
    force = os.environ.get("DICE_UI_FORCE_REBUILD") == "1"
    for name, builder in targets.items():
        if current and not force and EAL.does_asset_exist(FOLDER + "/M_UI_" + name):
            continue
        builder()
    stamp.parent.mkdir(parents=True, exist_ok=True)
    stamp.write_text(digest)
    log("Material assets current")


run()
