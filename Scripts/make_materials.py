"""Build the game's materials in Content/SlowBoom/Materials. Run: Scripts/import.sh make_materials.py"""
import unreal

DEST = "/Game/SlowBoom/Materials"
LIB = unreal.MaterialEditingLibrary
MP = unreal.MaterialProperty
F1, F3 = unreal.CustomMaterialOutputType.CMOT_FLOAT1, unreal.CustomMaterialOutputType.CMOT_FLOAT3


def material(name, **props):
    path = DEST + "/" + name
    if unreal.EditorAssetLibrary.does_asset_exist(path):
        m = unreal.load_asset(path)
        LIB.delete_all_material_expressions(m)
    else:
        m = unreal.AssetToolsHelpers.get_asset_tools().create_asset(name, DEST, unreal.Material, unreal.MaterialFactoryNew())
    for key, value in props.items():
        m.set_editor_property(key, value)
    return m


def node(m, cls, x=0, y=0, **props):
    e = LIB.create_material_expression(m, cls, x, y)
    for key, value in props.items():
        e.set_editor_property(key, value)
    return e


def colour(m, name, value=(1, 1, 1, 1), slot=None):
    e = node(m, unreal.MaterialExpressionVectorParameter, -900, 0, parameter_name=name, default_value=unreal.LinearColor(*value))
    if slot is not None:
        e.set_editor_property("use_custom_primitive_data", True)
        e.set_editor_property("primitive_data_index", slot)
    return e


def number(m, name, value):
    return node(m, unreal.MaterialExpressionScalarParameter, -900, 300, parameter_name=name, default_value=value)


def custom(m, code, out, **inputs):
    e = node(m, unreal.MaterialExpressionCustom, -300, 0, code=code, output_type=out)
    pins = []
    for name in inputs:
        pin = unreal.CustomInput()
        pin.set_editor_property("input_name", name)
        pins.append(pin)
    e.set_editor_property("inputs", pins)
    for name, (source, pin) in inputs.items():
        if not LIB.connect_material_expressions(source, pin, e, name):
            unreal.log_error("SBIMPORT cannot connect " + name)
    return e


def finish(m):
    LIB.recompile_material(m)
    unreal.EditorAssetLibrary.save_loaded_asset(m)
    unreal.log("SBIMPORT material " + m.get_name())


def toon():
    """Mesh colours, tinted per slot. Vertex alpha: 1 matte, 0.5 glossy, 0 self-lit."""
    m = material("M_SBToon", used_with_skeletal_mesh=True, used_with_instanced_static_meshes=True, used_with_nanite=True)
    vc = node(m, unreal.MaterialExpressionVertexColor, -900, -300)
    uv = node(m, unreal.MaterialExpressionTextureCoordinate, -900, -200)
    wp = node(m, unreal.MaterialExpressionWorldPosition, -900, -100)
    n = node(m, unreal.MaterialExpressionVertexNormalWS, -900, -50)
    v = node(m, unreal.MaterialExpressionCameraVectorWS, -900, -20)
    grain = node(m, unreal.MaterialExpressionTextureObject, -900, 100, texture=unreal.load_asset("/Game/SlowBoom/Textures/T_Grain"),
                 sampler_type=unreal.MaterialSamplerType.SAMPLERTYPE_LINEAR_COLOR)
    base = custom(m, """
int s = (int)floor(UV.x + 0.5);
float3 tint = s == 1 ? Wall : s == 2 ? Ground : s == 3 ? Trim : s == 4 ? Awning : s == 5 ? Paint : s == 6 ? SignLight : float3(1, 1, 1);
float3 c = VC * tint;  // already linear after import
float3 a = abs(N);
float2 p = a.z > 0.6 ? WP.xy : (a.x > a.y ? WP.yz : WP.xz);
float g = Texture2DSampleLevel(Tex, TexSampler, p * 0.0006, 0).r * 0.65 + Texture2DSampleLevel(Tex, TexSampler, p * 0.0031, 0).r * 0.35;
c *= lerp(1, 0.84 + 0.3 * smoothstep(0.38, 0.62, g), Grain);
c *= lerp(1, 0.78 + 0.22 * saturate(WP.z / 220), Dirt * step(a.z, 0.6));
float2 f = frac(float2(dot(WP.xy, normalize(float2(-N.y, N.x) + 0.0001)), WP.z) * float2(0.004, 0.0033));
c *= lerp(1, 0.7, Windows * step(0.3, f.x) * step(f.x, 0.7) * step(0.35, f.y) * step(f.y, 0.75) * step(a.z, 0.5));
return saturate(c);
""", F3, VC=(vc, ""), UV=(uv, ""), WP=(wp, ""), N=(n, ""), Tex=(grain, ""),
                  Wall=(colour(m, "Wall"), ""), Ground=(colour(m, "Ground"), ""), Trim=(colour(m, "Trim"), ""),
                  Awning=(colour(m, "Awning"), ""), Paint=(colour(m, "Paint"), ""), SignLight=(colour(m, "SignLight"), ""),
                  Grain=(number(m, "Grain", 0.0), ""), Dirt=(number(m, "Dirt", 0.0), ""), Windows=(number(m, "Windows", 0.0), ""))
    rough = custom(m, "return A > 0.75 ? Matte : 0.22;", F1, A=(vc, "A"), Matte=(number(m, "Matte", 0.82), ""))
    glow = custom(m, "float e = pow(1 - saturate(dot(N, V)), 4); return C * (A < 0.25 ? Glow : 0) + (C * 0.6 + 0.05) * e * Rim;", F3,
                  C=(base, ""), A=(vc, "A"), N=(n, ""), V=(v, ""), Glow=(number(m, "Glow", 2.0), ""), Rim=(number(m, "Rim", 0.0), ""))
    LIB.connect_material_property(base, "", MP.MP_BASE_COLOR)
    LIB.connect_material_property(rough, "", MP.MP_ROUGHNESS)
    LIB.connect_material_property(glow, "", MP.MP_EMISSIVE_COLOR)
    finish(m)


NOISE = """
struct FN { float H(float3 p) { p = frac(p * 0.3183 + 0.1); p *= 17; return frac(p.x * p.y * p.z * (p.x + p.y + p.z)); }
float V(float3 x) { float3 i = floor(x), f = frac(x); f = f * f * (3 - 2 * f);
return lerp(lerp(lerp(H(i), H(i + float3(1,0,0)), f.x), lerp(H(i + float3(0,1,0)), H(i + float3(1,1,0)), f.x), f.y),
lerp(lerp(H(i + float3(0,0,1)), H(i + float3(1,0,1)), f.x), lerp(H(i + float3(0,1,1)), H(i + float3(1,1,1)), f.x), f.y), f.z); } };
FN n; float3 q = (P - O) / max(R, 1) * 2.6 + Seed * 37; float k = n.V(q) * 0.65 + n.V(q * 2.7) * 0.35;
"""


def puff():
    """Fire and smoke: lumpy balls that burn away in holes. Colour and burn come from custom primitive data."""
    m = material("M_SBPuff", shading_model=unreal.MaterialShadingModel.MSM_UNLIT, blend_mode=unreal.BlendMode.BLEND_MASKED, two_sided=True)
    tint = colour(m, "Tint", (1, 0.5, 0.1, 0), 0)       # rgb and burn 0..1
    inner = colour(m, "Shade", (0.6, 0.15, 0.05, 0), 4)  # rgb of the dark side, and seed
    shared = dict(P=(node(m, unreal.MaterialExpressionWorldPosition), ""), O=(node(m, unreal.MaterialExpressionObjectPositionWS), ""),
                  R=(node(m, unreal.MaterialExpressionObjectRadius), ""), Seed=(inner, "A"))
    n = node(m, unreal.MaterialExpressionVertexNormalWS)
    look = custom(m, NOISE + "float t = smoothstep(0.35, 0.6, N.z * 0.28 + 0.2 + k * 0.6); return lerp(Shade, Tint, t);", F3,
                  N=(n, ""), Tint=(tint, ""), Shade=(inner, ""), **shared)
    mask = custom(m, NOISE + "return k - Burn * 0.95 + 0.333;", F1, Burn=(tint, "A"), **shared)
    push = custom(m, NOISE + "return N * (k - 0.5) * R * 0.5;", F3, N=(n, ""), **shared)
    LIB.connect_material_property(look, "", MP.MP_EMISSIVE_COLOR)
    LIB.connect_material_property(mask, "", MP.MP_OPACITY_MASK)
    LIB.connect_material_property(push, "", MP.MP_WORLD_POSITION_OFFSET)
    finish(m)


def glow():
    m = material("M_SBGlow", shading_model=unreal.MaterialShadingModel.MSM_UNLIT, blend_mode=unreal.BlendMode.BLEND_TRANSLUCENT, two_sided=True)
    c = colour(m, "Tint", (1, 1, 1, 1), 0)
    LIB.connect_material_property(c, "", MP.MP_EMISSIVE_COLOR)
    LIB.connect_material_property(c, "A", MP.MP_OPACITY)
    finish(m)


def sign():
    m = material("M_SBSign")
    t = node(m, unreal.MaterialExpressionTextureSampleParameter2D, -600, 0, parameter_name="Picture",
             texture=unreal.load_asset("/Engine/EngineResources/DefaultTexture"))
    dim = custom(m, "return C * 0.35;", F3, C=(t, ""))
    LIB.connect_material_property(t, "", MP.MP_BASE_COLOR)
    LIB.connect_material_property(dim, "", MP.MP_EMISSIVE_COLOR)
    LIB.connect_material_property(node(m, unreal.MaterialExpressionConstant, -300, 200, r=0.6), "", MP.MP_ROUGHNESS)
    finish(m)


g = unreal.load_asset("/Game/SlowBoom/Textures/T_Grain")
g.set_editor_property("srgb", False)
g.set_editor_property("compression_settings", unreal.TextureCompressionSettings.TC_VECTOR_DISPLACEMENTMAP)
unreal.EditorAssetLibrary.save_loaded_asset(g)
toon()
puff()
glow()
sign()
