"""Import assets/ into Content/SlowBoom. Run through Scripts/import.sh.

SB_IMPORT limits the run to a comma-separated list of file names, for example SM_Missile,SK_Meera.
"""
import glob
import os

import unreal

ROOT = unreal.Paths.convert_relative_path_to_full(unreal.Paths.project_dir())
DEST = "/Game/SlowBoom"
SKELETON = DEST + "/Characters/SK_Meera_Skeleton"
ONLY = {n for n in os.environ.get("SB_IMPORT", "").split(",") if n}
HOLDER = []  # keeps the transient pipelines alive


def find_skeleton():
    for path in unreal.EditorAssetLibrary.list_assets(DEST + "/Characters"):
        asset = unreal.load_asset(path)
        if isinstance(asset, unreal.Skeleton):
            return asset
    return None


def mesh_pipeline(skeletal, skeleton=None, clips=False, nanite=False):
    p = unreal.InterchangeGenericAssetsPipeline()
    p.set_editor_property("use_source_name_for_asset", True)
    common = p.get_editor_property("common_meshes_properties")
    common.set_editor_property("vertex_color_import_option", unreal.InterchangeVertexColorImportOption.IVCIO_REPLACE)
    common.set_editor_property("use_full_precision_u_vs", True)
    common.set_editor_property("recompute_normals", False)
    mesh = p.get_editor_property("mesh_pipeline")
    mesh.set_editor_property("collision", False)
    mesh.set_editor_property("build_nanite", nanite)
    mesh.set_editor_property("generate_lightmap_u_vs", False)
    mesh.set_editor_property("import_static_meshes", not skeletal)
    mesh.set_editor_property("import_skeletal_meshes", skeletal)
    mesh.set_editor_property("create_physics_asset", False)
    mats = p.get_editor_property("material_pipeline")
    mats.set_editor_property("import_materials", False)
    mats.get_editor_property("texture_pipeline").set_editor_property("import_textures", False)
    p.get_editor_property("animation_pipeline").set_editor_property("import_animations", clips)
    if skeleton:
        p.get_editor_property("common_skeletal_meshes_and_animations_properties").set_editor_property("skeleton", skeleton)
    HOLDER.append(p)
    return p


def import_glb(path, folder, pipeline):
    params = unreal.ImportAssetParameters()
    params.set_editor_property("is_automated", True)
    params.set_editor_property("replace_existing", True)
    params.set_editor_property("override_pipelines", [unreal.SoftObjectPath(pipeline.get_path_name())])
    source = unreal.InterchangeManager.create_source_data(path)
    ok = unreal.InterchangeManager.get_interchange_manager_scripted().import_asset(folder, source, params)
    if not ok:
        unreal.log_error("SBIMPORT failed: " + path)


def wanted(path):
    return not ONLY or os.path.splitext(os.path.basename(path))[0] in ONLY


def import_simple(pattern, folder):
    """Sounds and pictures, with the stock importers."""
    # Interchange writes the full local path into each picture; the older importer keeps it relative.
    unreal.SystemLibrary.execute_console_command(None, "Interchange.FeatureFlags.Import.PNG 0")
    tasks = []
    for path in sorted(glob.glob(os.path.join(ROOT, pattern))):
        if wanted(path):
            t = unreal.AssetImportTask()
            t.set_editor_property("filename", path)
            t.set_editor_property("destination_path", folder)
            t.set_editor_property("automated", True)
            t.set_editor_property("replace_existing", True)
            t.set_editor_property("save", False)
            tasks.append(t)
    unreal.AssetToolsHelpers.get_asset_tools().import_asset_tasks(tasks)


def main():
    solid = mesh_pipeline(False, nanite=True)
    plain = mesh_pipeline(False)  # drawn with translucent or bending materials, which Nanite cannot do
    for path in sorted(glob.glob(os.path.join(ROOT, "assets/meshes/*/*.glb"))):
        if wanted(path):
            sub = os.path.basename(os.path.dirname(path)).title().replace("_", "")
            import_glb(path, DEST + "/Meshes/" + sub, plain if sub == "Fx" or "Bullet" in path else solid)

    people = sorted(glob.glob(os.path.join(ROOT, "assets/characters/*.glb")), key=lambda p: ("Meera" not in p, p))
    for path in people:
        if wanted(path):
            first = "Meera" in path
            import_glb(path, DEST + "/Characters", mesh_pipeline(True, None if first else find_skeleton(), first))

    import_simple("assets/audio/*.wav", DEST + "/Audio")
    import_simple("assets/textures/*.png", DEST + "/Textures")
    import_simple("assets/ui/*.png", DEST + "/UI")

    # The clips arrive as SK_MeeraA_Run; everyone shares them, so name them A_Run.
    for path in unreal.EditorAssetLibrary.list_assets(DEST + "/Characters"):
        name = path.split(".")[-1]
        if name.startswith("SK_MeeraA_"):
            unreal.EditorAssetLibrary.rename_asset(path, DEST + "/Characters/" + name[len("SK_Meera"):])

    for path in unreal.EditorAssetLibrary.list_assets(DEST, recursive=True):
        asset = unreal.load_asset(path)
        if isinstance(asset, unreal.StaticMesh):
            b = asset.get_bounding_box()
            s = b.max - b.min
            unreal.log("SBIMPORT mesh %s size %.1f %.1f %.1f min %.1f %.1f %.1f colours %s uvs %d" % (
                asset.get_name(), s.x, s.y, s.z, b.min.x, b.min.y, b.min.z,
                unreal.EditorStaticMeshLibrary.has_vertex_colors(asset), unreal.EditorStaticMeshLibrary.get_num_uv_channels(asset, 0)))
        elif isinstance(asset, unreal.SkeletalMesh):
            b = asset.get_bounds()
            unreal.log("SBIMPORT person %s origin %s extent %s skeleton %s" % (
                asset.get_name(), b.origin, b.box_extent, asset.get_editor_property("skeleton").get_name()))
        else:
            unreal.log("SBIMPORT other %s %s" % (type(asset).__name__, path))
    unreal.EditorAssetLibrary.save_directory(DEST, only_if_is_dirty=True, recursive=True)


main()
