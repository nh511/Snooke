"""Create/verify FND-003 fixtures in a dedicated UE5.8.4 editor process.

SNOOKER_RESOURCE_MODE=create|validate|gui (default: validate).
SNOOKER_RESOURCE_REPORT must point outside Content. Existing assets are loaded,
never replaced. The map switch is refused if an editor map has unsaved changes.
"""
import json
import math
import os
from pathlib import Path
import traceback

import unreal

ROOT = Path(__file__).resolve().parents[2]
LAYOUT = json.loads((Path(__file__).parent / "resource-layout.json").read_text(encoding="utf-8"))
CONTENT = ROOT / LAYOUT["diskRoot"]
EXAMPLES = {entry["class"]: entry for entry in LAYOUT["examples"]}
REPORT = Path(os.environ["SNOOKER_RESOURCE_REPORT"]).resolve()
MODE = os.environ.get("SNOOKER_RESOURCE_MODE", "validate")


def require(condition, message):
    if not condition:
        raise RuntimeError(message)


def save_asset(asset):
    require(unreal.get_editor_subsystem(unreal.EditorAssetSubsystem).save_loaded_asset(asset, False),
            "Could not save " + asset.get_path_name())


def create_material(asset_tools, assets):
    entry = EXAMPLES["Material"]
    material = assets.load_asset(entry["package"]) if assets.does_asset_exist(entry["package"]) else None
    if material:
        require(material.get_class().get_name() == "Material", "Existing material path has another type")
        return material
    folder, name = entry["package"].rsplit("/", 1)
    material = asset_tools.create_asset(name, folder, unreal.Material, unreal.MaterialFactoryNew())
    require(material is not None, "Material factory failed")
    material.set_editor_property("shading_model", unreal.MaterialShadingModel.MSM_UNLIT)
    color = unreal.MaterialEditingLibrary.create_material_expression(material, unreal.MaterialExpressionVectorParameter, -300, 0)
    color.set_editor_property("parameter_name", "PreviewColor")
    color.set_editor_property("default_value", unreal.LinearColor(0.04, 0.35, 0.08, 1.0))
    require(unreal.MaterialEditingLibrary.connect_material_property(color, "", unreal.MaterialProperty.MP_EMISSIVE_COLOR),
            "Could not connect preview material")
    unreal.MaterialEditingLibrary.recompile_material(material)
    save_asset(material)
    return material


def create_mesh(asset_tools, assets, material):
    entry = EXAMPLES["StaticMesh"]
    if assets.does_asset_exist(entry["package"]):
        mesh = assets.load_asset(entry["package"])
        require(mesh.get_class().get_name() == "StaticMesh", "Existing mesh path has another type")
        return mesh
    task = unreal.AssetImportTask()
    task.set_editor_property("filename", str(CONTENT / entry["source"]))
    task.set_editor_property("destination_path", entry["package"].rsplit("/", 1)[0])
    task.set_editor_property("destination_name", entry["package"].rsplit("/", 1)[1])
    task.set_editor_property("automated", True)
    task.set_editor_property("replace_existing", False)
    task.set_editor_property("save", True)
    task.set_editor_property("factory", unreal.FbxFactory())
    options = unreal.FbxImportUI()
    options.set_editor_property("import_as_skeletal", False)
    options.set_editor_property("mesh_type_to_import", unreal.FBXImportType.FBXIT_STATIC_MESH)
    options.set_editor_property("automated_import_should_detect_type", False)
    options.set_editor_property("import_materials", False)
    options.set_editor_property("import_textures", False)
    task.set_editor_property("options", options)
    asset_tools.import_asset_tasks([task])
    mesh = assets.load_asset(entry["package"])
    require(mesh is not None and mesh.get_class().get_name() == "StaticMesh", "OBJ static mesh import failed")
    mesh.set_material(0, material)
    save_asset(mesh)
    return mesh


def create_map(assets, mesh, material):
    entry = EXAMPLES["World"]
    if assets.does_asset_exist(entry["package"]):
        return
    world = unreal.EditorLoadingAndSavingUtils.new_blank_map(False)
    require(world is not None, "Could not create a blank fixture map")
    actor = unreal.get_editor_subsystem(unreal.EditorActorSubsystem).spawn_actor_from_class(
        unreal.StaticMeshActor, unreal.Vector(0, 0, 25), unreal.Rotator())
    require(actor is not None, "Could not create fixture actor")
    actor.set_actor_label("FoundationExample")
    component = actor.static_mesh_component
    require(component.set_static_mesh(mesh), "Could not assign fixture mesh")
    component.set_material(0, material)
    require(not component.is_simulating_physics(), "Fixture must remain a static display object")
    require(unreal.EditorLoadingAndSavingUtils.save_map(world, entry["package"]), "Could not save fixture map")


def validate(assets):
    records = []
    for entry in LAYOUT["examples"]:
        asset = (unreal.EditorLoadingAndSavingUtils.load_map(entry["package"])
                 if entry["class"] == "World" else assets.load_asset(entry["package"]))
        require(asset is not None and asset.get_class().get_name() == entry["class"], "Asset failed real UE loading: " + entry["package"])
        disk = CONTENT / entry["file"]
        require(disk.is_file(), "Saved package missing: " + entry["file"])
        records.append({"package": entry["package"], "class": asset.get_class().get_name(), "file": entry["file"], "bytes": disk.stat().st_size})
    mesh = assets.load_asset(EXAMPLES["StaticMesh"]["package"])
    bounds = mesh.get_bounds()
    require(all(math.isfinite(v) and v > 0 for v in (bounds.box_extent.x, bounds.box_extent.y, bounds.box_extent.z)), "Imported mesh has invalid geometry bounds")
    source = Path(mesh.get_editor_property("asset_import_data").get_first_filename()).resolve()
    require(source == (CONTENT / EXAMPLES["StaticMesh"]["source"]).resolve(), "Mesh import source is not the repository geometry file")
    world = unreal.EditorLoadingAndSavingUtils.load_map(EXAMPLES["World"]["package"])
    require(world is not None, "Saved map failed to reopen")
    actors = unreal.get_editor_subsystem(unreal.EditorActorSubsystem).get_all_level_actors()
    cubes = [actor for actor in actors if actor.get_actor_label() == "FoundationExample"]
    require(len(cubes) == 1, "Saved map does not contain exactly one example cube")
    component = cubes[0].static_mesh_component
    require(component.static_mesh == mesh, "Saved actor has the wrong mesh reference")
    require(component.get_material(0) == assets.load_asset(EXAMPLES["Material"]["package"]), "Saved actor has the wrong material reference")
    require(not component.is_simulating_physics(), "Example must not simulate game physics")
    return records, [2 * bounds.box_extent.x, 2 * bounds.box_extent.y, 2 * bounds.box_extent.z]


def main():
    version = unreal.SystemLibrary.get_engine_version()
    require(LAYOUT["engineVersion"] == "5.8.4" and version.startswith("5.8.4-"), "Resource validation requires UE5.8.4, got " + version)
    require(MODE in ("create", "validate", "gui"), "Unknown resource mode")
    require(not REPORT.is_relative_to(CONTENT.resolve()), "Reports must not be written into Content")
    require(not unreal.EditorLoadingAndSavingUtils.get_dirty_map_packages(), "Save existing map changes before running this tool")
    assets = unreal.get_editor_subsystem(unreal.EditorAssetSubsystem)
    for entry in LAYOUT["examples"]:
        if (CONTENT / entry["file"]).exists():
            require(assets.does_asset_exist(entry["package"]),
                    "Existing package is not registered/loadable; restore Git LFS before creating assets: " + entry["file"])
    folders = []
    for folder in LAYOUT["folders"]:
        path = LAYOUT["virtualRoot"] + "/" + folder
        if MODE == "create" and not assets.does_directory_exist(path):
            require(assets.make_directory(path), "Could not create resource folder " + path)
        require(assets.does_directory_exist(path), "Resource folder not available in UE: " + path)
        folders.append(path)
    if MODE == "create":
        tools = unreal.AssetToolsHelpers.get_asset_tools()
        material = create_material(tools, assets)
        mesh = create_mesh(tools, assets, material)
        create_map(assets, mesh, material)
    records, dimensions = validate(assets)
    if MODE == "gui":
        unreal.get_editor_subsystem(unreal.UnrealEditorSubsystem).set_level_viewport_camera_info(
            unreal.Vector(160, -160, 110), unreal.Rotator(-23, 135, 0))
    REPORT.parent.mkdir(parents=True, exist_ok=True)
    REPORT.write_text(json.dumps({"status": "passed", "engine": version, "mode": MODE, "folders": folders, "assets": records, "source_geometry": EXAMPLES["StaticMesh"]["source"], "mesh_dimensions_cm": dimensions, "map_actor_references_valid": True}, indent=2) + "\n", encoding="utf-8")
    unreal.log("FND-003 real package, folder, geometry-source and saved map-reference validation passed")


try:
    main()
except Exception:
    REPORT.parent.mkdir(parents=True, exist_ok=True)
    REPORT.write_text(json.dumps({"status": "failed", "mode": MODE, "traceback": traceback.format_exc()}, indent=2) + "\n", encoding="utf-8")
    raise
