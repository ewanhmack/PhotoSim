"""
Foliage optimization pass for L_PhotoVillage's 15 tree FoliageType assets
(Content/PhotoSim/Foliage/FT_*), painted into the level's single
InstancedFoliageActor.

Two real costs, both currently unaddressed:
  1. All 10 spruce meshes (PN_interactiveSpruceForest pack) render without
     Nanite, while the 6 pine meshes (Modular_Rural_Cabin pack) already
     have it - inconsistent draw cost between the two tree pools scattered
     through the same forest. Enables Nanite on every spruce mesh so all 15
     types get the same automatic LOD/culling behavior.
  2. Every FoliageType's CullDistance is (0, 0) - UE's shorthand for "never
     cull", so every tree, however far away and however small on screen,
     renders at full detail all the way to the camera's far clip plane.
     Sets a real per-size start/end cull distance per type instead (frustum
     culling is already automatic for HISM; distance culling is the actual
     lever "only render what's near/in view" means for foliage at this
     scale).

HISM foliage (what the Foliage tool paints into an InstancedFoliageActor)
already frustum-culls and batches draw calls automatically - that part of
"only render within view" was already true before this script. CullDistance
and Nanite are the two settings actually missing.

Run headless:
  UnrealEditor-Cmd.exe <uproject> -unattended -nosplash -RenderOffscreen
    -ExecutePythonScript="Tools/LevelGen/optimize_foliage.py"
"""
import unreal

FT_DIR = "/Game/PhotoSim/Foliage"

# (min, max) cull distance in cm, by how prominent/tall the tree silhouette is.
# Dithered fade between min and max instead of a hard pop at max.
FULL_SIZE_CULL = (20000, 25000)   # full-canopy spruce/pine - tallest, most visible far off
HALF_SIZE_CULL = (14000, 18000)   # half-height spruce
SMALL_SIZE_CULL = (9000, 12000)   # small spruce - least noticeable at distance, cull soonest

CULL_DISTANCE_BY_SUFFIX = [
    ("_small_", SMALL_SIZE_CULL),
    ("_half_", HALF_SIZE_CULL),
]
DEFAULT_CULL = FULL_SIZE_CULL  # full_* spruce and every pine type


def pick_cull_distance(asset_name):
    for suffix, cull in CULL_DISTANCE_BY_SUFFIX:
        if suffix in asset_name:
            return cull
    return DEFAULT_CULL


def enable_nanite(mesh):
    settings = mesh.get_editor_property("nanite_settings")
    if settings.get_editor_property("enabled"):
        return False
    settings.set_editor_property("enabled", True)
    mesh.set_editor_property("nanite_settings", settings)
    return True


def main():
    asset_paths = unreal.EditorAssetLibrary.list_assets(FT_DIR, recursive=False)
    nanite_enabled_count = 0
    cull_set_count = 0

    for path in asset_paths:
        ft = unreal.EditorAssetLibrary.load_asset(path)
        if ft is None or not isinstance(ft, unreal.FoliageType_InstancedStaticMesh):
            continue

        mesh = ft.get_editor_property("mesh")
        asset_name = path.rsplit("/", 1)[-1].split(".")[0]

        if mesh is not None and "spruce" in mesh.get_path_name().lower():
            if enable_nanite(mesh):
                unreal.EditorAssetLibrary.save_loaded_asset(mesh)
                nanite_enabled_count += 1
                unreal.log_warning("[FOLOPT] Enabled Nanite on {}".format(mesh.get_path_name()))

        cull_min, cull_max = pick_cull_distance(asset_name)
        ft.set_editor_property("cull_distance", unreal.Int32Interval(min=cull_min, max=cull_max))
        unreal.EditorAssetLibrary.save_loaded_asset(ft)
        cull_set_count += 1
        unreal.log_warning("[FOLOPT] {} cull_distance = ({}, {})".format(asset_name, cull_min, cull_max))

    unreal.log_warning("===FOLIAGE_OPTIMIZE_COMPLETE: {} meshes Nanite-enabled, {} foliage types given real cull distances===".format(
        nanite_enabled_count, cull_set_count))


main()
unreal.SystemLibrary.quit_editor()
