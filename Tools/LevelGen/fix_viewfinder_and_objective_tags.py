"""
One-time content fix, run after the C++ objective-system redesign (tag-based
subject matching replacing box+facing checks):

1. BP_FilmCameraPickup's CameraComponent had no ViewfinderWidgetClass set, so
   raising the viewfinder showed only the native fallback mask with no real
   UI content. Sets it to WBP_Viewfinder, matching BP_CameraPickup.

2. Tags the real L_PhotoVillage actors each objective now checks against:
   Bridge -> Objective.Bridge, the background mountain mesh -> Objective.Mountain,
   the four village buildings -> Objective.Village.

3. The level currently has no lake/water body at all (removed at some point --
   no PhotoVillage/Water folder, no water-mesh actor found). Spawns a new
   invisible, collision-only plane tagged Objective.Lake at PhotoObjective_1's
   location so that objective has something real to photograph against.

4. Points the 3 existing PhotoObjectiveArea instances at their matching
   subject tag (by which one they already sit closest to) and adds a 4th
   for Mountain, since nothing in the level currently represents it.

Run headless:
  UnrealEditor-Cmd.exe <uproject> -unattended -nosplash -RenderOffscreen
    -ExecutePythonScript="Tools/LevelGen/fix_viewfinder_and_objective_tags.py"
"""
import unreal

LEVEL_PATH = "/Game/PhotoSim/Maps/L_PhotoVillage"
VIEWFINDER_WIDGET = "/Game/PhotoSim/UI/WBP_Viewfinder.WBP_Viewfinder_C"

TAG_BRIDGE = "Objective.Bridge"
TAG_MOUNTAIN = "Objective.Mountain"
TAG_VILLAGE = "Objective.Village"
TAG_LAKE = "Objective.Lake"

VILLAGE_BUILDING_LABELS = {"SM_HouseA", "SM_Market", "SM_HouseB", "SM_HouseC"}

LAKE_PLANE_MESH = "/Engine/BasicShapes/Plane.Plane"
LAKE_PLANE_SCALE = 30.0  # /Engine/BasicShapes/Plane is 100x100 unscaled -> 3000x3000


def fix_viewfinder_widget_class():
    blueprint = unreal.load_asset("/Game/BP_FilmCameraPickup")
    cls = unreal.load_class(None, "/Game/BP_FilmCameraPickup.BP_FilmCameraPickup_C")
    widget_cls = unreal.load_class(None, VIEWFINDER_WIDGET)
    if blueprint is None or cls is None or widget_cls is None:
        unreal.log_error("[VFFIX] Could not load BP_FilmCameraPickup or WBP_Viewfinder_C - skipping viewfinder fix.")
        return False

    cdo = unreal.get_default_object(cls)
    camera_component = cdo.get_editor_property("camera_component")
    if camera_component is None:
        unreal.log_error("[VFFIX] BP_FilmCameraPickup CDO has no CameraComponent - skipping viewfinder fix.")
        return False

    camera_component.set_editor_property("viewfinder_widget_class", widget_cls)
    unreal.BlueprintEditorLibrary.compile_blueprint(blueprint)
    unreal.EditorAssetLibrary.save_loaded_asset(blueprint)

    cls_after = unreal.load_class(None, "/Game/BP_FilmCameraPickup.BP_FilmCameraPickup_C")
    cdo_after = unreal.get_default_object(cls_after)
    result = cdo_after.get_editor_property("camera_component").get_editor_property("viewfinder_widget_class")
    unreal.log_warning("[VFFIX] BP_FilmCameraPickup ViewfinderWidgetClass now = {}".format(result))
    return result is not None


def add_tag(actor, tag_name):
    tag = unreal.Name(tag_name)
    tags = list(actor.tags)
    if tag not in tags:
        tags.append(tag)
        actor.set_editor_property("tags", tags)


def ground_z(world, x, y, ignore_actors=None):
    start = unreal.Vector(x, y, 50000.0)
    end = unreal.Vector(x, y, -50000.0)
    hit = unreal.SystemLibrary.line_trace_single(
        world, start, end, unreal.TraceTypeQuery.TRACE_TYPE_QUERY1,
        False, ignore_actors or [], unreal.DrawDebugTrace.NONE, ignore_self=True,
    )
    if hit is None:
        return None
    return hit.to_tuple()[4].z


def main():
    fix_viewfinder_widget_class()

    level_subsystem = unreal.get_editor_subsystem(unreal.LevelEditorSubsystem)
    level_subsystem.load_level(LEVEL_PATH)
    world = unreal.EditorLevelLibrary.get_editor_world()

    actors = unreal.EditorLevelLibrary.get_all_level_actors()

    bridge, mountain = None, None
    village_buildings = []
    objectives_by_label = {}
    for a in actors:
        label = a.get_actor_label()
        cls_name = a.get_class().get_name()
        if label == "Bridge":
            bridge = a
        elif label == "SM_MWAM_MountainB":
            mountain = a
        elif label in VILLAGE_BUILDING_LABELS:
            village_buildings.append(a)
        elif "PhotoObjectiveArea" in cls_name:
            objectives_by_label[label] = a

    if bridge is not None:
        add_tag(bridge, TAG_BRIDGE)
        unreal.log_warning("[VFFIX] Tagged {} with {}".format(bridge.get_actor_label(), TAG_BRIDGE))
    else:
        unreal.log_error("[VFFIX] Bridge actor not found - Objective.Bridge not tagged on anything.")

    if mountain is not None:
        add_tag(mountain, TAG_MOUNTAIN)
        unreal.log_warning("[VFFIX] Tagged {} with {}".format(mountain.get_actor_label(), TAG_MOUNTAIN))
    else:
        unreal.log_error("[VFFIX] SM_MWAM_MountainB actor not found - Objective.Mountain not tagged on anything.")

    for b in village_buildings:
        add_tag(b, TAG_VILLAGE)
    unreal.log_warning("[VFFIX] Tagged {} village building(s) with {}".format(len(village_buildings), TAG_VILLAGE))

    # --- Lake: no water body exists in the level at all right now, so spawn
    # an invisible collision-only plane to stand in for it, at the existing
    # "PhotoObjective_1" location (the one objective not already accounted
    # for by Bridge/Village proximity).
    lake_anchor = objectives_by_label.get("PhotoObjective_1")
    lake_plane = None
    if lake_anchor is not None:
        loc = lake_anchor.get_actor_location()
        mesh = unreal.EditorAssetLibrary.load_asset(LAKE_PLANE_MESH)
        lake_plane = unreal.EditorLevelLibrary.spawn_actor_from_object(mesh, loc, unreal.Rotator(0, 0, 0))
        if lake_plane is not None:
            lake_plane.set_actor_label("Objective_LakeCollisionPlane")
            lake_plane.set_actor_scale3d(unreal.Vector(LAKE_PLANE_SCALE, LAKE_PLANE_SCALE, 1.0))
            z = ground_z(world, loc.x, loc.y, ignore_actors=[lake_plane])
            if z is not None:
                lake_plane.set_actor_location(unreal.Vector(loc.x, loc.y, z), False, False)
            comp = lake_plane.get_component_by_class(unreal.StaticMeshComponent)
            if comp is not None:
                # The mesh's "BlockAll" profile reasserts CollisionEnabled/responses on
                # save/reload unless the profile itself is switched to Custom first -
                # setting enabled/responses without this gets silently overwritten back.
                # QUERY_ONLY + ignore-everything-but-Visibility: the camera's shutter trace
                # can hit this, but the player walks straight through it.
                comp.set_collision_profile_name("Custom", True)
                comp.set_collision_enabled(unreal.CollisionEnabled.QUERY_ONLY)
                comp.set_collision_response_to_all_channels(unreal.CollisionResponseType.ECR_IGNORE)
                comp.set_collision_response_to_channel(unreal.CollisionChannel.ECC_VISIBILITY, unreal.CollisionResponseType.ECR_BLOCK)
            lake_plane.set_actor_hidden_in_game(True)
            lake_plane.set_folder_path("PhotoVillage/Gameplay")
            add_tag(lake_plane, TAG_LAKE)
            unreal.log_warning("[VFFIX] Spawned invisible Objective.Lake collision plane at ({:.0f},{:.0f},{:.0f})".format(
                loc.x, loc.y, z if z is not None else loc.z))
    else:
        unreal.log_error("[VFFIX] PhotoObjective_1 not found - could not place the Lake collision plane.")

    # --- Point each existing objective at its subject tag, by what it already sits next to.
    def set_subject(label, tag, display_name):
        area = objectives_by_label.get(label)
        if area is None:
            unreal.log_error("[VFFIX] {} not found in level - cannot set SubjectTag {}".format(label, tag))
            return
        area.set_editor_property("subject_tag", unreal.Name(tag))
        subject = area.get_editor_property("photo_subject")
        if subject is not None:
            subject.set_editor_property("display_name", display_name)
        unreal.log_warning("[VFFIX] {} SubjectTag = {} ({})".format(label, tag, display_name))

    set_subject("PhotoObjective_1", TAG_LAKE, "Lake")
    set_subject("PhotoObjective_2", TAG_BRIDGE, "Bridge")
    set_subject("PhotoObjective_3", TAG_VILLAGE, "Village")

    # --- A 4th objective for Mountain - nothing in the level currently covers it.
    if mountain is not None and "PhotoObjective_4" not in objectives_by_label:
        objective_class = unreal.load_class(None, "/Script/PhotoSim.PhotoObjectiveArea")
        mountain_loc = mountain.get_actor_location()
        new_area = unreal.EditorLevelLibrary.spawn_actor_from_class(objective_class, mountain_loc, unreal.Rotator(0, 0, 0))
        if new_area is not None:
            new_area.set_actor_label("PhotoObjective_4")
            new_area.set_editor_property("subject_tag", unreal.Name(TAG_MOUNTAIN))
            subject = new_area.get_editor_property("photo_subject")
            if subject is not None:
                subject.set_editor_property("display_name", "Mountain")
            new_area.set_folder_path("PhotoVillage/Gameplay")
            unreal.log_warning("[VFFIX] Spawned PhotoObjective_4 for {} at ({:.0f},{:.0f},{:.0f})".format(
                TAG_MOUNTAIN, mountain_loc.x, mountain_loc.y, mountain_loc.z))

    level_subsystem.save_current_level()
    unreal.log_warning("===OBJECTIVE_TAG_FIX_COMPLETE===")


main()
unreal.SystemLibrary.quit_editor()
