"""Build, re-export or check the 4 km Hokkaido contact mesh in Blender 5.3.

blender -b --factory-startup --python-exit-code 1 -P Tools/build_hokkaido_world.py
blender -b Tools/HokkaidoExplore.blend --python-exit-code 1 -P Tools/build_hokkaido_world.py -- --validate
Use --export after sculpting the local Z axis. It snaps to cm and saves the scene.
"""

import math
from pathlib import Path
import sys

import bpy
from mathutils import Matrix, Vector
import numpy as np

sys.path.insert(0, str(Path(__file__).resolve().parent))
from hokkaido_terrain import LINES, SIDE, SIZE, STEP, X, Y, centre, heights_cm, hits, traverses, validate_lines

ROOT = Path(__file__).resolve().parents[1]
BLEND_PATH = ROOT / "Tools" / "HokkaidoExplore.blend"
RAW_PATH = ROOT / "Content" / "Mountain" / "Hokkaido.bin"
PITCH = math.radians(24)
SLOPE = Matrix.Rotation(PITCH, 4, "X")


def triangles():
    # The diagonal from (row+1,col) to (row,col+1) matches DrawGrid in UE.
    corners = np.arange(SIDE ** 2, dtype=np.int32).reshape(SIDE, SIDE)[:-1, :-1]
    indices = [0, SIDE, 1, SIDE, SIDE + 1, 1]
    return corners.reshape(-1, 1) + np.array(indices, dtype=np.int32)


def coordinates(cm):
    # Keep the rotation on the object so local Z is the exact float value
    # SnowCourse loads. World positions never round-trip through a tilted plane.
    points = np.empty((SIDE, SIDE, 3), dtype=np.float32)
    points[:, :, 0] = Y
    points[:, :, 1] = -X
    points[:, :, 2] = cm * np.float32(.01)
    return points


def check_mesh(terrain, snap=False):
    mesh = terrain.data
    if (len(mesh.vertices) != SIDE ** 2 or len(mesh.polygons) != 2 * (SIDE - 1) ** 2
            or len(mesh.loops) != 3 * len(mesh.polygons) or terrain.modifiers or mesh.shape_keys):
        raise ValueError("Preserve the authored triangle grid")
    if not np.allclose(terrain.matrix_world, SLOPE, rtol=0, atol=1e-6):
        raise ValueError("Preserve the 24 degree object transform")
    indices = np.empty(len(mesh.loops), dtype=np.int32)
    mesh.loops.foreach_get("vertex_index", indices)
    if not np.array_equal(indices, triangles().ravel()):
        raise ValueError("Triangle diagonals or vertex order changed")
    points = np.empty((SIDE, SIDE, 3), dtype=np.float32)
    mesh.vertices.foreach_get("co", points.ravel())
    cm = np.rint(points[:, :, 2] * 100)
    if not np.all(np.isfinite(cm) & (np.abs(cm) <= 32767)):
        raise ValueError("Relief must fit signed centimetres")
    cm = cm.astype("<i2")
    expected = coordinates(cm)
    if not np.array_equal(points[:, :, :2], expected[:, :, :2]):
        raise ValueError("Move vertices along local Z only")
    if not np.array_equal(points, expected):
        if not snap:
            raise ValueError("Sub-centimetre edits require --export")
        mesh.vertices.foreach_set("co", expected.ravel())
        mesh.update()
    return cm


def material(name, color):
    paint = bpy.data.materials.new(name)
    paint.diffuse_color = (*color, 1)
    paint.roughness = .94
    shader = paint.node_tree.nodes["Principled BSDF"]
    shader.inputs["Base Color"].default_value = paint.diffuse_color
    shader.inputs["Roughness"].default_value = paint.roughness
    return paint


def mountain(cm):
    mesh = bpy.data.meshes.new("HokkaidoMountain_4km")
    faces = triangles()
    mesh.vertices.add(SIDE ** 2)
    mesh.vertices.foreach_set("co", coordinates(cm).ravel())
    mesh.loops.add(faces.size)
    mesh.loops.foreach_set("vertex_index", faces.ravel())
    mesh.polygons.add(faces.size // 3)
    mesh.polygons.foreach_set("loop_start", np.arange(0, faces.size, 3, dtype=np.int32))
    mesh.update(calc_edges=True)
    mesh.materials.append(material("Powder", (.91, .88, .87)))
    mesh.materials.append(material("Wind slab", (.52, .46, .51)))
    mesh.materials.append(material("Crimson scoria", (.26, .014, .033)))
    mesh.materials.append(material("Basalt", (.017, .009, .017)))
    normals = np.empty((len(mesh.polygons), 3), dtype=np.float32)
    mesh.polygons.foreach_get("normal", normals.ravel())
    vertical = normals @ np.array(SLOPE[2][:3])
    bands = np.select([vertical < .52, vertical < .59, vertical < .73], [3, 2, 1], default=0)
    mesh.polygons.foreach_set("material_index", bands.astype(np.int32))
    terrain = bpy.data.objects.new("HokkaidoMountain", mesh)
    bpy.context.scene.collection.objects.link(terrain)
    terrain.rotation_euler.x = PITCH
    terrain["world_size_m"] = SIZE
    terrain["grid_size"] = SIDE
    terrain["sculpt_axis"] = "Local Z, centimetre increments"
    return terrain


def position(cm, x, y):
    row, col = x / STEP, (y + SIZE / 2) / STEP
    i, j = min(int(row), SIDE - 2), min(int(col), SIDE - 2)
    u, v = row - i, col - j
    a, b, c, d = cm[i:i + 2, j:j + 2].astype(float).ravel()
    if u + v <= 1:
        z = a + u * (c - a) + v * (b - a)
    else:
        z = d + (1 - u) * (b - d) + (1 - v) * (c - d)
    return SLOPE @ Vector((y, -x, z / 100))


def guides(cm):
    routes = bpy.data.collections.new("Designer Routes")
    bpy.context.scene.collection.children.link(routes)
    routes.hide_render = True
    red = material("Ski lines", (.76, .011, .049))
    paths = {name: points for name, (points, _) in LINES.items()}
    paths.update(traverses())
    for name, points in paths.items():
        curve = bpy.data.curves.new(name, "CURVE")
        curve.dimensions = "3D"
        curve.bevel_depth = .68
        curve.bevel_resolution = 0
        spline = curve.splines.new("POLY")
        stations = range(points[0][0], points[-1][0] + 1, STEP)
        spline.points.add(len(stations) - 1)
        for point, x in zip(spline.points, stations):
            world = position(cm, x, centre(points, x)) + Vector((0, 0, 2))
            point.co = (*world, 1)
        route = bpy.data.objects.new(name, curve)
        route.data.materials.append(red)
        route["purpose"] = "designer_route"
        routes.objects.link(route)
        if name not in LINES:
            continue
        markers = bpy.data.collections.new(name + " features")
        routes.children.link(markers)
        markers.hide_viewport = True
        for x, kind, shift, _, _ in hits(name):
            marker = bpy.data.objects.new(f"{name} | {x} m | {kind}", None)
            marker.location = position(cm, x, centre(points, x) + shift)
            marker.empty_display_type = "CIRCLE"
            marker.empty_display_size = 6
            markers.objects.link(marker)

    landmarks = bpy.data.collections.new("Japanese Landmarks")
    bpy.context.scene.collection.children.link(landmarks)
    for name, x, y, kind in [
        ("Summit Wind Shrine", 348, -170, "hokora_shrine"),
        ("Old Ropeway Top", 628, 630, "ropeway_station"),
        ("Birch Glade Gate", 1428, -30, "trail_marker"),
        ("Sasa Bamboo Belt", 2388, -1200, "sasa_biome"),
        ("Snow Road Cut", 3428, 1040, "snow_road"),
        ("Onsen Village", 3748, 160, "onsen_village"),
    ]:
        marker = bpy.data.objects.new(name, None)
        marker.location = position(cm, x, y) + Vector((0, 0, 8))
        marker.empty_display_type = "CUBE"
        marker.empty_display_size = 12
        marker["japow_landmark"] = kind
        landmarks.objects.link(marker)


def lighting(scene, cm):
    scene.world = bpy.data.worlds.new("Winter dusk")
    scene.world.node_tree.nodes["Background"].inputs["Color"].default_value = (.12, .019, .04, 1)
    scene.render.engine = "CYCLES"
    scene.cycles.samples = 48
    scene.cycles.use_denoising = True
    scene.cycles.max_bounces = 1
    scene.render.resolution_x = 1600
    scene.render.resolution_y = 1000
    bpy.ops.object.light_add(type="SUN", location=(-500, -700, 1500))
    sun = bpy.context.object
    sun.name = "Low Winter Sun"
    sun.rotation_euler = (math.radians(24), math.radians(-64), math.radians(-12))
    sun.data.energy = 6.5
    sun.data.color = (1, .95, .93)
    sun.data.angle = math.radians(2)
    for name, target, offset, scale in [
        ("Summit and North Bowl", position(cm, 545, -100), (1060, -1750, 640), 1340),
        ("World Overview", position(cm, 2048, 0), (1450, -5400, 1950), 5500),
    ]:
        bpy.ops.object.camera_add(location=target + Vector(offset))
        camera = bpy.context.object
        camera.name = name
        camera.rotation_euler = (-Vector(offset)).to_track_quat("-Z", "Y").to_euler()
        camera.data.type = "ORTHO"
        camera.data.ortho_scale = scale
        camera.data.clip_end = 15000
        scene.camera = camera
    for area in bpy.context.screen.areas:
        if area.type == "VIEW_3D":
            view = area.spaces.active
            view.clip_end = 15000
            view.shading.color_type = "MATERIAL"
            view.region_3d.view_location = target
            view.region_3d.view_rotation = camera.rotation_euler.to_quaternion()
            view.region_3d.view_distance = 3700


def main():
    args = sys.argv[sys.argv.index("--") + 1:] if "--" in sys.argv else []
    if not args:
        bpy.ops.wm.read_factory_settings(use_empty=True)
        cm = heights_cm()
        validate_lines(cm)
        terrain = mountain(cm)
        guides(cm)
        lighting(bpy.context.scene, cm)
        bpy.context.view_layer.update()
        if not np.array_equal(check_mesh(terrain), cm):
            raise ValueError("Blender mesh differs from authored elevations")
    elif args in (["--export"], ["--validate"]):
        terrain = bpy.data.objects["HokkaidoMountain"]
        cm = check_mesh(terrain, snap=args == ["--export"])
        if args == ["--validate"]:
            validate_lines(cm)
            if RAW_PATH.read_bytes() != cm.tobytes():
                raise ValueError("Runtime terrain differs from the saved scene")
            print(f"Verified {cm.size} vertices and {len(terrain.data.polygons)} triangles")
            return
    else:
        raise ValueError("Expected --export or --validate")
    bpy.context.preferences.filepaths.save_version = 0
    bpy.ops.wm.save_as_mainfile(filepath=str(BLEND_PATH), compress=True)
    RAW_PATH.parent.mkdir(parents=True, exist_ok=True)
    RAW_PATH.write_bytes(cm.tobytes())


if __name__ == "__main__":
    main()
