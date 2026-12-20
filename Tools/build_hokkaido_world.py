"""Build the explorable Hokkaido mountain source scene.

Run with Blender 5.3:
  blender --background --python Tools/build_hokkaido_world.py

Run with --factory-startup. Pass -- --export after loading the saved scene
to bake edited vertex heights. Grid rows follow the 24 degree ski slope.
"""

import math
import struct
from pathlib import Path

import bpy
import sys
from mathutils import Vector

ROOT = Path(__file__).resolve().parents[1]
BLEND_PATH = ROOT / "Tools" / "HokkaidoExplore.blend"
RAW_PATH = ROOT / "Content" / "Mountain" / "Hokkaido.bin"
GRID_SIZE = 513
STEP = 8
PITCH = math.radians(24)
SLOPE = math.sin(PITCH)
NORMAL = math.cos(PITCH)

# Outcrops beside the five entrances, in full-scale downhill/across metres.
# The abrupt side is the cut. A longer ramp on its back lets skis traverse it.
SPURS = ((80, -48), (344, -112), (416, 312), (1504, 16), (2960, -1032))


def volcanic_spurs(along, across):
    for center, crest in SPURS:
        u = (along - center) / 42
        if abs(u) >= 1:
            continue
        offset = (across - crest) * (-1 if crest in (-48, 312) else 1)
        width = 8 if offset < 0 else 28
        v = offset / width
        if abs(v) < 1:
            return 7.6 * (1 - u * u) ** 3 * (1 - v * v) ** 2
    return 0


def gaussian(x, y, cx, cy, sx, sy):
    return math.exp(-(((x - cx) / sx) ** 2 + ((y - cy) / sy) ** 2))


def elevation(x, y):
    # North rises toward an old volcanic summit. Wide asymmetric shoulders
    # create traversable side slopes instead of a single downhill corridor.
    z = 0.0
    z += 285.0 * gaussian(x, y, 40.0, 690.0, 470.0, 360.0)
    z += 115.0 * gaussian(x, y, -580.0, 350.0, 310.0, 620.0)
    z += 92.0 * gaussian(x, y, 620.0, 260.0, 350.0, 560.0)

    # Three broad bowls cut into the mountain. Their shoulders remain
    # connected, allowing traverses and route changes above the tree line.
    z -= 130.0 * gaussian(x, y, -360.0, 370.0, 230.0, 300.0)
    z -= 156.0 * gaussian(x, y, 70.0, 300.0, 270.0, 340.0)
    z -= 112.0 * gaussian(x, y, 470.0, 210.0, 220.0, 300.0)

    # Fall-line gullies and wind lips break the faces into skiable terrain.
    for center, width, depth in ((-470.0, 90.0, 42.0), (-120.0, 72.0, 36.0), (270.0, 84.0, 40.0)):
        meander = center + 70.0 * math.sin((y + 120.0) * 0.004)
        z -= depth * math.exp(-((x - meander) / width) ** 2) * gaussian(x, y, center, 30.0, 900.0, 780.0)

    # Connected rollers and pillows are strongest inside the glades. They
    # disappear near the summit ridge and village so both remain readable.
    glade = gaussian(x, y, 0.0, -70.0, 920.0, 720.0)
    rollers = (
        math.sin(0.022 * y + 0.006 * x)
        + 0.55 * math.sin(0.037 * y - 0.011 * x + 1.7)
        + 0.30 * math.sin(0.064 * y + 0.025 * x)
    )
    z += glade * 13.0 * rollers
    for px, py, radius, height in (
        (-410, 40, 48, 26), (-330, -75, 58, 31), (-245, -210, 65, 35),
        (-55, 110, 54, 28), (25, -35, 72, 38), (115, -190, 62, 32),
        (330, 35, 70, 36), (440, -125, 61, 30), (520, -275, 76, 39),
    ):
        z += height * gaussian(x, y, px, py, radius, radius * 0.78)

    # Quiet runout and village bench at the south edge.
    village = gaussian(x, y, 80.0, -830.0, 520.0, 150.0)
    bench = 0.05 * x
    z = z * (1.0 - 0.84 * village) + bench * 0.84 * village
    return z


def position(x, y):
    # Design coordinates are half scale, with north uphill in the source scene.
    along = 2 * (1024 - y)
    relief = 0.42 * elevation(x, y) + volcanic_spurs(along, 2 * x)
    return (2 * x, -along * NORMAL - relief * SLOPE, relief * NORMAL - along * SLOPE)


def export():
    terrain = bpy.data.objects["HokkaidoMountain"]
    vertices = terrain.data.vertices
    if len(vertices) != GRID_SIZE ** 2:
        raise ValueError("Preserve grid topology when sculpting")
    data = bytearray()
    for index, vertex in enumerate(vertices):
        x, y, z = terrain.matrix_world @ vertex.co
        row, col = divmod(index, GRID_SIZE)
        if abs(x - (col * STEP - 2048)) > 0.01 or abs(y * NORMAL + z * SLOPE + row * STEP) > 0.01:
            raise ValueError("Move vertices along the slope normal only")
        data.extend(struct.pack("<h", round((z * NORMAL - y * SLOPE) * 100)))
    RAW_PATH.parent.mkdir(parents=True, exist_ok=True)
    RAW_PATH.write_bytes(data)


def make_material(name, color, roughness=0.8):
    material = bpy.data.materials.new(name)
    material.diffuse_color = (*color, 1.0)
    material.roughness = roughness
    return material


def make_route(name, points, color):
    curve = bpy.data.curves.new(name, "CURVE")
    curve.dimensions = "3D"
    curve.bevel_depth = 1.8
    curve.bevel_resolution = 2
    spline = curve.splines.new("BEZIER")
    spline.bezier_points.add(len(points) - 1)
    for point, (x, y) in zip(spline.bezier_points, points):
        point.co = Vector(position(x, y)) + Vector((0, 0, 4))
        point.handle_left_type = "AUTO"
        point.handle_right_type = "AUTO"
    route = bpy.data.objects.new(name, curve)
    route.data.materials.append(make_material(f"{name}_Guide", color, 0.45))
    bpy.context.collection.objects.link(route)
    route.hide_render = True
    route["purpose"] = "designer_route"
    return route


def add_landmark(name, x, y, kind):
    bpy.ops.object.empty_add(type="CUBE", location=Vector(position(x, y)) + Vector((0, 0, 8)))
    marker = bpy.context.object
    marker.name = name
    marker.empty_display_size = 22.0
    marker["japow_landmark"] = kind
    return marker


def build():
    bpy.ops.wm.read_factory_settings(use_empty=True)
    bpy.ops.object.select_all(action="SELECT")
    bpy.ops.object.delete(use_global=False)

    vertices = []
    for row in range(GRID_SIZE):
        for column in range(GRID_SIZE):
            vertices.append(position(column * STEP / 2 - 1024, 1024 - row * STEP / 2))

    faces = []
    for row in range(GRID_SIZE - 1):
        for column in range(GRID_SIZE - 1):
            a = row * GRID_SIZE + column
            faces.append((a, a + GRID_SIZE, a + GRID_SIZE + 1, a + 1))

    mesh = bpy.data.meshes.new("HokkaidoMountain_4km")
    mesh.from_pydata(vertices, [], faces)
    mesh.update()
    terrain = bpy.data.objects.new("HokkaidoMountain", mesh)
    bpy.context.collection.objects.link(terrain)
    terrain.data.materials.append(make_material("ReadableSnow", (0.72, 0.78, 0.86)))
    terrain["source_of_truth"] = "Blender sculpt and Hokkaido.bin"
    terrain["world_size_m"] = GRID_SIZE * STEP - STEP
    terrain["grid_size"] = GRID_SIZE

    routes = bpy.data.collections.new("Designer Routes")
    bpy.context.scene.collection.children.link(routes)
    bpy.context.view_layer.active_layer_collection = bpy.context.view_layer.layer_collection.children[routes.name]
    make_route("North Bowl Traverse", [(-80, 890), (-310, 660), (-430, 400), (-370, 110), (-470, -250), (-260, -610)], (0.82, 0.05, 0.05))
    make_route("Central Porpoise Line", [(30, 900), (80, 650), (-60, 430), (35, 190), (-50, -80), (95, -360), (40, -690)], (0.95, 0.22, 0.08))
    make_route("East Pillow Line", [(180, 850), (430, 610), (520, 330), (360, 40), (510, -270), (300, -620)], (0.68, 0.02, 0.12))
    make_route("Village Traverse", [(-540, -420), (-280, -580), (40, -700), (270, -780)], (0.12, 0.18, 0.24))

    landmarks = bpy.data.collections.new("Japanese Landmarks")
    bpy.context.scene.collection.children.link(landmarks)
    bpy.context.view_layer.active_layer_collection = bpy.context.view_layer.layer_collection.children[landmarks.name]
    add_landmark("Summit Wind Shrine", -85, 850, "hokora_shrine")
    add_landmark("Old Ropeway Top", 315, 710, "ropeway_station")
    add_landmark("Birch Glade Gate", -15, 310, "trail_marker")
    add_landmark("Sasa Bamboo Belt", -600, -170, "sasa_biome")
    add_landmark("Snow Road Cut", 520, -690, "snow_road")
    add_landmark("Onsen Village", 80, -850, "onsen_village")

    # Japanese winter light. The terrain material stays light enough to read
    # tracks while the low sun creates the approved crimson-black shadows.
    world = bpy.context.scene.world or bpy.data.worlds.new("Hokkaido Storm")
    bpy.context.scene.world = world
    world.color = (0.025, 0.032, 0.055)
    bpy.ops.object.light_add(type="SUN", location=(-500, -700, 1500))
    sun = bpy.context.object
    sun.name = "Low Winter Sun"
    sun.rotation_euler = (math.radians(41), math.radians(-17), math.radians(-28))
    sun.data.energy = 2.1
    sun.data.color = (1.0, 0.30, 0.18)
    sun.data.angle = math.radians(3.0)

    bpy.ops.object.camera_add(location=(1300, -1550, 1250))
    camera = bpy.context.object
    camera.name = "World Overview"
    bpy.context.scene.camera = camera
    camera.location = (2800, -5400, 2200)
    direction = Vector((0, -1800, -800)) - camera.location
    camera.rotation_euler = direction.to_track_quat("-Z", "Y").to_euler()
    camera.data.lens = 30
    camera.data.clip_end = 15000
    bpy.ops.wm.save_as_mainfile(filepath=str(BLEND_PATH), compress=True)


if "--export" not in sys.argv:
    build()
export()
