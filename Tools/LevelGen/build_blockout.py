"""
Builds /Game/PhotoSim/Maps/Blockout: the brief's required Stage 1 (Blockout/
Prototype Pass) map, named exactly "Blockout".

v2: duplicates L_PhotoVillage itself (new_level_from_template) and strips it
back down, rather than reconstructing a schematic layout from scratch --
"reversing" the polish pass, per Julien's own framing. This inherits the
real landscape, the real GoodSky + DirectionalLight + SkyLight rig (so it
is actually lit, with none of the SkyAtmosphere/real-time-capture problems
a from-scratch empty level hit), and the real gameplay actors (PlayerStart,
the 3 PhotoObjectiveArea, the 3 PatrolNPC, the camera pickup, the 15 lens
pickups) already sitting at their real, final positions -- nothing about
them needs re-deriving or re-placing.

What actually gets stripped for the blockout pass:
  - Village buildings + the bridge: StaticMeshComponent swapped to a
    coloured /Engine/BasicShapes/Cube sized to the ORIGINAL mesh's own
    measured world-space bounds, so the real footprint/position survives
    even though the detailed mesh and its texture are gone.
  - Lamps, the water mesh + its safety floor, and every tree/foliage actor:
    removed outright -- decoration, not layout.
  - Landscape, lighting and every gameplay actor: left untouched.

Run headless:
  UnrealEditor-Cmd.exe <uproject> -unattended -nosplash -RenderOffscreen
    -ExecutePythonScript="Tools/LevelGen/build_blockout.py"
"""
import unreal

NEW_LEVEL = "/Game/PhotoSim/Maps/Blockout"
SOURCE_LEVEL = "/Game/PhotoSim/Maps/L_PhotoVillage"
MAT_DIR = "/Game/PhotoSim/Blockout/Materials"
CUBE = "/Engine/BasicShapes/Cube.Cube"
CONE = "/Engine/BasicShapes/Cone.Cone"


# ---------------------------------------------------------------- materials
COLOURS = {}


def make_colour_material(name, rgb):
    if unreal.EditorAssetLibrary.does_asset_exist(MAT_DIR + "/" + name):
        return unreal.EditorAssetLibrary.load_asset(MAT_DIR + "/" + name)
    asset_tools = unreal.AssetToolsHelpers.get_asset_tools()
    factory = unreal.MaterialFactoryNew()
    mat = asset_tools.create_asset(name, MAT_DIR, unreal.Material, factory)
    const = unreal.MaterialEditingLibrary.create_material_expression(
        mat, unreal.MaterialExpressionConstant3Vector, -320, 0)
    const.set_editor_property("constant", unreal.LinearColor(rgb[0], rgb[1], rgb[2], 1.0))
    unreal.MaterialEditingLibrary.connect_material_property(const, "", unreal.MaterialProperty.MP_BASE_COLOR)
    unreal.MaterialEditingLibrary.recompile_material(mat)
    unreal.EditorAssetLibrary.save_asset(MAT_DIR + "/" + name)
    return mat


def init_materials():
    for key, name, rgb in [
        ("building", "M_Blockout_Building", (0.55, 0.55, 0.2)),
        ("spawn", "M_Blockout_Spawn", (0.1, 0.9, 0.2)),
        ("objective", "M_Blockout_Objective", (0.1, 0.3, 0.95)),
        ("npc", "M_Blockout_NPC", (0.95, 0.1, 0.1)),
        ("equipment", "M_Blockout_Equipment", (0.95, 0.75, 0.1)),
        ("facing", "M_Blockout_Facing", (0.95, 0.95, 0.95)),
    ]:
        try:
            COLOURS[key] = make_colour_material(name, rgb)
        except Exception as e:
            unreal.log_warning("Could not create material {}: {}".format(name, e))


# ---------------------------------------------------------------- helpers
def actor_bounds(actor):
    return actor.get_actor_bounds(only_colliding_components=False)


def primitive_ify(actor, material_key, min_thickness=None):
    """Swaps actor's static mesh to a coloured Cube sized/placed to match
    its ORIGINAL mesh's own measured world bounds -- real footprint and
    position survive, the detailed mesh and texture don't."""
    origin, extent = actor_bounds(actor)
    comp = actor.get_component_by_class(unreal.StaticMeshComponent)
    if comp is None:
        return False
    cube = unreal.EditorAssetLibrary.load_asset(CUBE)
    if cube is None:
        return False
    actor.set_actor_rotation(unreal.Rotator(0, 0, 0), False)
    comp.set_static_mesh(cube)
    ex = unreal.Vector(max(extent.x, min_thickness or 1.0), max(extent.y, min_thickness or 1.0),
                        max(extent.z, min_thickness or 1.0))
    actor.set_actor_scale3d(unreal.Vector(ex.x / 50.0, ex.y / 50.0, ex.z / 50.0))
    actor.set_actor_location(origin, False, False)
    try:
        comp.set_material(0, COLOURS[material_key])
    except Exception as e:
        unreal.log_warning("Could not tint {}: {}".format(actor.get_actor_label(), e))
    return True


def spawn_text(text, loc, yaw=0.0, scale=1.0, colour=(1, 1, 1), folder=""):
    try:
        actor = unreal.EditorLevelLibrary.spawn_actor_from_class(
            unreal.TextRenderActor, loc, unreal.Rotator(roll=0.0, pitch=0.0, yaw=yaw))
    except Exception as e:
        unreal.log_warning("TextRenderActor spawn failed: {}".format(e))
        return None
    if actor is None:
        return None
    try:
        comp = actor.text_render
        comp.set_text(text)
        comp.set_world_size(60.0 * scale)
        try:
            comp.set_text_render_color(unreal.Color(int(colour[0] * 255), int(colour[1] * 255), int(colour[2] * 255), 255))
        except Exception as e:
            unreal.log_warning("set_text_render_color failed: {}".format(e))
        try:
            comp.set_horizontal_alignment(unreal.HorizTextAligment.EHTA_CENTER)
        except Exception as e:
            unreal.log_warning("set_horizontal_alignment failed: {}".format(e))
    except Exception as e:
        unreal.log_warning("TextRenderActor configuration failed: {}".format(e))
    if folder:
        try:
            actor.set_folder_path(folder)
        except Exception:
            pass
    return actor


def spawn_facing_arrow(loc, yaw, folder=""):
    cone = unreal.EditorAssetLibrary.load_asset(CONE)
    if cone is None:
        return None
    actor = unreal.EditorLevelLibrary.spawn_actor_from_object(
        cone, loc + unreal.Vector(0, 0, 60.0), unreal.Rotator(roll=0.0, pitch=0.0, yaw=yaw + 90.0))
    if actor is None:
        return None
    actor.set_actor_scale3d(unreal.Vector(0.6, 0.6, 1.4))
    comp = actor.get_component_by_class(unreal.StaticMeshComponent)
    if comp is not None and "facing" in COLOURS:
        comp.set_material(0, COLOURS["facing"])
    if folder:
        actor.set_folder_path(folder)
    return actor


# ---------------------------------------------------------------- main
def main():
    level_subsystem = unreal.get_editor_subsystem(unreal.LevelEditorSubsystem)
    if unreal.EditorAssetLibrary.does_asset_exist(NEW_LEVEL):
        unreal.EditorAssetLibrary.delete_asset(NEW_LEVEL)
    if not level_subsystem.new_level_from_template(NEW_LEVEL, SOURCE_LEVEL):
        unreal.log_error("Failed to duplicate {} as {}".format(SOURCE_LEVEL, NEW_LEVEL))
        return

    init_materials()

    actors = unreal.EditorLevelLibrary.get_all_level_actors()

    # The duplicated level inherits whatever GoodSky preset L_PhotoVillage
    # currently has, which turned out to be the overcast/grey STYLE_SNOW
    # look rather than a bright daytime one -- force it bright, same fix
    # build_photo_village.py already applies for the same reason.
    for a in actors:
        if a.get_class().get_name() == "BP_GoodSky_C":
            try:
                old_preset = a.get_editor_property("SkyPreset")
                preset_enum = type(old_preset)
                a.set_editor_property("SkyPreset", preset_enum.NOON_CLEAR_SKY)
                unreal.log("GoodSky preset forced to NOON_CLEAR_SKY (was {})".format(old_preset))
            except Exception as e:
                unreal.log_warning("Could not set GoodSky preset: {}".format(e))

    water_loc = None
    for a in actors:
        if str(a.get_folder_path()) == "PhotoVillage/Water":
            loc = a.get_actor_location()
            if water_loc is None or loc.z > water_loc.z:
                water_loc = loc

    to_remove = []
    buildings, bridge = [], None
    player_start = None
    objectives, patrols, lenses, camera_pickup = [], [], [], None

    for a in actors:
        folder = str(a.get_folder_path())
        cls_name = a.get_class().get_name()

        if folder.startswith("PhotoVillage/Trees") or folder == "PhotoVillage/Foliage" or folder == "PhotoVillage/Water":
            to_remove.append(a)
        elif cls_name in ("BP_Lamp_C", "BP_BoatA_C", "BP_BoatB_C", "BP_Wood_C", "InstancedFoliageActor"):
            to_remove.append(a)
        elif folder == "PhotoVillage/Village" and isinstance(a, unreal.StaticMeshActor):
            loc = a.get_actor_location()
            if water_loc is not None and abs(loc.x - water_loc.x) < 50.0 and abs(loc.y - water_loc.y) < 50.0:
                bridge = a
            else:
                buildings.append(a)
        elif isinstance(a, unreal.PlayerStart):
            player_start = a
        elif "PhotoObjectiveArea" in cls_name:
            objectives.append(a)
        elif "PatrolNPC" in cls_name:
            patrols.append(a)
        elif cls_name == "LensPickup":
            lenses.append(a)
        elif "CameraPickup" in cls_name:
            camera_pickup = a

    unreal.log("Found: {} buildings, bridge={}, {} objectives, {} patrols, {} lenses, camera={}, "
               "{} actors to remove (trees/foliage/water/lamps)".format(
                   len(buildings), bridge is not None, len(objectives), len(patrols), len(lenses),
                   camera_pickup is not None, len(to_remove)))

    for b in buildings:
        label = b.get_actor_label()
        primitive_ify(b, "building", min_thickness=100.0)
        spawn_text(label, b.get_actor_location() + unreal.Vector(0, 0, 220.0), scale=0.6,
                   colour=(0.9, 0.9, 0.6), folder="Blockout/Annotations")

    if bridge is not None:
        primitive_ify(bridge, "building", min_thickness=50.0)

    removed = 0
    for a in to_remove:
        try:
            unreal.EditorLevelLibrary.destroy_actor(a)
            removed += 1
        except Exception as e:
            unreal.log_warning("Could not remove {}: {}".format(a.get_actor_label(), e))
    unreal.log("Removed {} decorative actors (trees/foliage/water/lamps)".format(removed))

    # --- Annotations on the real gameplay actors, wherever they really sit --
    if player_start is not None:
        loc = player_start.get_actor_location()
        spawn_text("PLAYER START", loc + unreal.Vector(0, 0, 180.0), scale=0.9,
                   colour=(0.1, 0.9, 0.2), folder="Blockout/Annotations")

    for o in objectives:
        loc = o.get_actor_location()
        rot = o.get_actor_rotation()
        dn = "Objective"
        try:
            dn = o.photo_subject.get_editor_property("display_name")
        except Exception:
            pass
        for prop_name in ("b_show_label_in_game", "show_label_in_game", "bShowLabelInGame"):
            try:
                o.set_editor_property(prop_name, True)
                break
            except Exception:
                continue
        spawn_facing_arrow(loc, rot.yaw, folder="Blockout/Annotations")
        spawn_text("{}\n(Mechanic 4 - Win Condition)".format(dn), loc + unreal.Vector(0, 0, 200.0),
                   scale=0.8, colour=(0.2, 0.4, 0.95), folder="Blockout/Annotations")

    for n in patrols:
        loc = n.get_actor_location()
        spawn_text("{}\n(Mechanic 4 - NPC Zone)".format(n.get_actor_label()), loc + unreal.Vector(0, 0, 220.0),
                   scale=0.7, colour=(0.95, 0.2, 0.2), folder="Blockout/Annotations")

    if lenses:
        xs = [l.get_actor_location().x for l in lenses]
        ys = [l.get_actor_location().y for l in lenses]
        zs = [l.get_actor_location().z for l in lenses]
        centre = unreal.Vector(sum(xs) / len(xs), sum(ys) / len(ys), max(zs) + 250.0)
        spawn_text("LENS & CAMERA RACK ({} lenses)\n(Mechanic 3 - Advanced)".format(len(lenses)), centre,
                   yaw=90.0, scale=0.9, colour=(0.95, 0.75, 0.1), folder="Blockout/Annotations")

    if player_start is not None:
        spawn_text(
            "BLOCKOUT - PhotoSim\n"
            "Green = Player Start (Mechanic 1: Movement & Endurance)\n"
            "Yellow = Lens/Camera Rack (Mechanic 3: Lens & Grid Equipment - ADVANCED)\n"
            "Red = Patrol NPC (Mechanic 4: moving objective)\n"
            "Blue = Photo Objective + facing arrow (Mechanic 2 & 4: frame, expose, capture)\n"
            "Olive blocks = stripped building massing (no texture, real footprint)",
            player_start.get_actor_location() + unreal.Vector(-400.0, -600.0, 350.0), yaw=90.0, scale=0.7,
            colour=(1.0, 1.0, 1.0), folder="Blockout/Annotations")

    level_subsystem.save_current_level()
    unreal.log("===BLOCKOUT_BUILD_COMPLETE===")


main()
unreal.SystemLibrary.quit_editor()
