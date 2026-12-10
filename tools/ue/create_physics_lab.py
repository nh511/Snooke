"""Create Map_PhysicsLab in a fresh UE 5.8.4 project from the four CLI presets.

Set SNOOKER_LAB_INPUTS to the output directory of snooker_physics_lab.
Run with UnrealEditor-Cmd -run=pythonscript -script=<this file>.
"""

import json
import os
from pathlib import Path

import unreal


PACKAGE = "/Game/Snooker/Maps/Map_PhysicsLab"
PRESETS = ("single-ball", "ball-collision", "cushion", "pocket")


def create_map():
    version = unreal.SystemLibrary.get_engine_version()
    if not version.startswith("5.8.4-"):
        raise RuntimeError(f"Map_PhysicsLab requires UE 5.8.4. Installed engine is {version}")

    content = Path(unreal.Paths.convert_relative_path_to_full(unreal.Paths.project_content_dir()))
    map_file = content / "Snooker/Maps/Map_PhysicsLab.umap"
    assets = unreal.get_editor_subsystem(unreal.EditorAssetSubsystem)
    if map_file.exists() or assets.does_asset_exist(PACKAGE):
        raise FileExistsError(f"Map already exists at {PACKAGE}")
    if unreal.EditorLoadingAndSavingUtils.get_dirty_map_packages():
        raise RuntimeError("Save existing map changes before creating the lab")

    root = Path(__file__).resolve().parents[2]
    bundle = (root / "data/bundles/six-pocket-engineering.bundle").read_text(encoding="utf-8")
    inputs = Path(os.environ["SNOOKER_LAB_INPUTS"])
    manifest = json.loads((inputs / "manifest.json").read_text(encoding="utf-8"))
    if (manifest["schema"] != "snooker-physics-lab-index-v1"
            or sorted(manifest["scenarios"]) != sorted(PRESETS)
            or manifest["parameterVersion"] != bundle.split(maxsplit=2)[1]):
        raise ValueError("Expected the four CLI presets for the six-pocket engineering bundle")
    snapshots = {name: (inputs / name / "initial.snapshot").read_text(encoding="utf-8") for name in PRESETS}
    shots = {name: (inputs / name / "shot.input").read_text(encoding="utf-8") for name in PRESETS}

    lab_class = unreal.load_class(None, "/Script/SnookerPhysicsUE.SnookerPhysicsLab")
    mode_class = unreal.load_class(None, "/Script/SnookerPhysicsUE.SnookerPhysicsLabGameMode")
    if not lab_class or not mode_class:
        raise RuntimeError("Build the SnookerPhysicsUE module with the physics lab classes first")
    world = unreal.EditorLoadingAndSavingUtils.new_blank_map(False)
    if not world:
        raise RuntimeError("Could not create a blank lab map")
    world.get_world_settings().set_editor_property("default_game_mode", mode_class)
    actors = unreal.get_editor_subsystem(unreal.EditorActorSubsystem)
    lab = actors.spawn_actor_from_class(lab_class, unreal.Vector(0, 0, 0), unreal.Rotator())
    lab.set_actor_label("Physics Lab Table")
    lab.set_editor_property("bundle_text", bundle)
    lab.set_editor_property("initial_snapshots", snapshots)
    lab.set_editor_property("shot_inputs", shots)

    # Camera local forward, right and up point along world -Z, +X and -Y.
    camera = actors.spawn_actor_from_class(
        unreal.CameraActor, unreal.Vector(0, 0, 350), unreal.Rotator(pitch=-90, yaw=-90, roll=0))
    camera.set_actor_label("Physics Lab Overhead")
    camera.set_editor_property("auto_activate_for_player", unreal.AutoReceiveInput.PLAYER0)
    lens = camera.camera_component
    lens.set_editor_property("projection_mode", unreal.CameraProjectionMode.ORTHOGRAPHIC)
    lens.set_editor_property("ortho_width", 430.0)
    lens.set_editor_property("aspect_ratio", 16.0 / 9.0)
    lens.set_editor_property("constrain_aspect_ratio", True)
    actors.spawn_actor_from_class(unreal.PlayerStart, unreal.Vector(0, 0, 450), unreal.Rotator())
    if not unreal.EditorLoadingAndSavingUtils.save_map(world, PACKAGE) or not map_file.is_file():
        raise RuntimeError(f"Failed to save {PACKAGE}")
    unreal.log(f"VAL-001 saved {PACKAGE} with {len(PRESETS)} physics lab presets")


create_map()
