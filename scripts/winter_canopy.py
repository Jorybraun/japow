"""Build the JAPOW tree library with Blender 5.2 (metres, Z up).

blender -b --factory-startup -P scripts/winter_canopy.py -- WinterCanopy.blend
The optional argument saves the editable lineup. The game consumes only the
indexed, palette-baked geometry written to Content/Mountain/WinterCanopy.bin.
"""

import math
import random
import struct
import sys
from pathlib import Path

import bpy
from mathutils import Vector

UP = Vector((0, 0, 1))
LIGHT = Vector((-0.45, -0.75, 0.65)).normalized()
GOLDEN_ANGLE = math.radians(137.508)
# sRGB inks. Bake the cel steps into corner colours for the course material.
PALETTE = {
    "Sumi": "120f1c", "Lenticel": "372130", "Peel": "8d5760",
    "Paper": "e1c2b4", "Ivory": "f3dfc9", "Bark": "593442",
    "Needle": "18202a", "Bough": "303343", "Frost": "595066",
    "Ice": "887894", "Dusk": "c2b6ca", "Powder": "fff1e5",
    "Well": "483044", "Lip": "a496b0", "Drift": "f1dfdc",
}
BIRCH = ("Sumi", "Peel", "Paper", "Ivory")
WOOD = ("Sumi", "Lenticel", "Bark", "Peel")
FIR = ("Sumi", "Needle", "Bough", "Frost")
SNOW = ("Ice", "Dusk", "Dusk", "Powder")
WELL = ("Well", "Lip", "Drift")
MATERIALS = {}


def radial(angle):
    return Vector((math.cos(angle), math.sin(angle), 0.0))


class Canopy:
    def __init__(self, lod):
        self.lod = lod
        self.points = []
        self.faces = []
        self.inks = []

    def ring(self, points):
        start = len(self.points)
        self.points.extend(points)
        return list(range(start, len(self.points)))

    def face(self, indices, ink):
        self.faces.append(indices)
        self.inks.append(ink)

    def bridge(self, a, b, inks):
        for i in range(len(a)):
            self.face((a[i-1], a[i], b[i], b[i-1]), inks[i])

    def sweep(self, path, widths, sides, ramp, depth=1.0):
        """Closed tapered section, parallel-transported around crooked joints."""
        tangent = (path[1] - path[0]).normalized()
        across = UP.cross(tangent)
        if across.length < 0.1:
            across = Vector((1, 0, 0))
        for i, (centre, width) in enumerate(zip(path, widths)):
            tangent = (path[min(i+1, len(path)-1)] - path[max(0, i-1)]).normalized()
            normal = tangent.cross(across).normalized()
            across = normal.cross(tangent)
            spokes = [across * math.cos(j * math.tau / sides) +
                      normal * (math.sin(j * math.tau / sides) * depth)
                      for j in range(sides)]
            ring = self.ring(centre + spoke * width for spoke in spokes)
            if i:
                inks = []
                for j in range(sides):
                    outward = (spokes[j-1] + spokes[j]).normalized()
                    sun = outward.dot(LIGHT)
                    if ramp == SNOW:
                        sun = outward.z + .22 * sun
                    elif ramp == FIR and sides == 3:
                        # Merge the two masses in the last LOD.
                        inks.append("Powder" if outward.z > .25 else "Needle")
                        continue
                    step = 0 if sun < -0.55 else 1 if sun < -0.15 else 2 if sun < 0.65 else 3
                    inks.append(ramp[step])
                self.bridge(last, ring, inks)
            else:
                self.face(ring[::-1], ramp[0])
            last = ring
        self.face(last, ramp[2])

    def well(self, seed, radius):
        # Coordinates follow the snow surface at placement, independently of
        # the vertical trunk. The outside skirt sinks into the powder.
        rng = random.Random(seed)
        count = 17 if self.lod == 0 else 9
        rays = [radial(i * math.tau / count) * rng.uniform(.87, 1.11) for i in range(count)]
        heights = [rng.uniform(.74, 1.25) for _ in rays]
        last = None
        for r, z, ink in ((.12, .025, None), (.38, .06, "Well"), (.57, .22, "Lip"),
                          (.74, .24, "Drift"), (1., -.09, "Drift")):
            ring = self.ring(ray * (r * radius) + UP * (z * h) for ray, h in zip(rays, heights))
            if last:
                self.bridge(ring, last, [ink] * count)
            last = ring

    def object(self, name, collection, x):
        mesh = bpy.data.meshes.new(name)
        mesh.from_pydata(self.points, [], self.faces)
        if mesh.validate():
            raise ValueError(f"Invalid mesh {name}")
        for mat in MATERIALS.values():
            mesh.materials.append(mat)
        for poly, ink in zip(mesh.polygons, self.inks):
            poly.material_index = list(PALETTE).index(ink)
        mesh.update()
        obj = bpy.data.objects.new(name, mesh)
        collection.objects.link(obj)
        obj.location.x = x
        return obj


def erman(tree, variant):
    lod = tree.lod
    seed = 357 + variant * 71
    rng = random.Random(seed)
    # Knee out of the snow creep, then turn back towards the light.
    bend = (.43, -.64, .84)[variant]
    path = [UP * -1.1, UP * 0., Vector((bend * .27, -.08, 1.35))]
    for i in range(10):
        path.append(Vector((bend * (1 + .43 * math.sin(i * .91)) + rng.uniform(-.2, .2),
                            .33 * math.cos(i * .74) + rng.uniform(-.16, .16), 2.7 + i * 1.02)))
    radii = [.34, .31, .24, .217, .19, .16, .14, .105, .084, .072, .053, .034, .009]
    tree.sweep(path, radii, (11, 6, 4)[lod], BIRCH)
    if lod < 2:
        tree.well(seed, 1.01)
    if not lod:
        # Broken horizontal scars follow the tangent of each section.
        for i in range(1, 8):
            tangent = (path[i+1] - path[i]).normalized()
            for _ in range(9):
                t = rng.uniform(.1, .89)
                r = radii[i] * (1-t) + radii[i+1] * t
                centre = path[i].lerp(path[i+1], t)
                side = tangent.cross(radial(rng.random() * math.tau)).normalized()
                outward = side.cross(tangent)
                span = r * rng.uniform(.29, .8)
                scar = centre + outward * r
                tree.sweep([scar - side * span - outward * r * .29, scar,
                            scar + side * span - outward * r * .32],
                           [.006, rng.uniform(.024, .059), .004], 4, WOOD)

    for i in range(15):
        branch = random.Random(seed + 37 * i)
        angle = i * GOLDEN_ANGLE + variant + branch.uniform(-.43, .43)
        axis, side = radial(angle), radial(angle + math.pi / 2)
        node = 3 + i // 2
        root = path[node].lerp(path[node+1], (.43 if i % 2 else 0.) + branch.uniform(0, .21))
        span = branch.uniform(2.35, 3.61) * (1.0 - (i / 19) ** 2)
        rise = min(12.25 - root.z, branch.uniform(2.4, 4.2) + (2.2 if i < 2 else 0))
        # The lowest fork becomes a second leader on mature trees.
        width = radii[node] * (.74 if i < 2 else .51)
        elbow = root + axis * (span * .46) + UP * (rise * branch.uniform(.06, .31))
        joint = elbow + axis * (span * .23) + UP * (rise * .30) + side * branch.uniform(-.45, .45)
        tip = root + axis * span + UP * rise + side * branch.uniform(-.76, .76)
        if lod == 2:
            if i % 3 != 2:
                tree.sweep([root, elbow, tip], [width, width * .66, .027], 3,
                           BIRCH if i < 9 else WOOD)
                fork = elbow + (tip - elbow) * .68 + side * .91
                tree.sweep([elbow, fork], [width * .49, .018], 3, WOOD)
            continue
        tree.sweep([root, elbow, joint, tip], [width, width * .71, width * .38, .012],
                   6 if not lod else 4, BIRCH if i < 9 else WOOD)
        if i < 10:
            lift = UP * width
            tree.sweep([root.lerp(elbow, .09) + lift, root.lerp(elbow, .53) + lift * 1.35,
                        elbow + lift], [.43 * width, 1.35 * width, .59 * width],
                       6 if not lod else 4, SNOW, .84)
        for j in range(4 if not lod else 2):
            fork = (elbow, joint, joint.lerp(tip, .58), elbow.lerp(joint, .37))[j]
            sign = 1 if j % 2 else -1
            reach = (tip - fork).length * branch.uniform(.52, .93)
            shoot = (axis * branch.uniform(-.44, .53) + side * sign * .6 + UP * .88).normalized()
            crook = fork + shoot * (reach * .56) + axis * branch.uniform(-.25, .25)
            bud = fork + shoot * reach
            tree.sweep([fork, crook, bud], [width * .44, width * .23, .009], 4 if not lod else 3, WOOD)
            if not lod:
                twig = random.Random(seed + 1301 * i + j)
                for t in (.28, .61, .85):
                    start = fork.lerp(crook, t*2) if t < .5 else crook.lerp(bud, t*2-1)
                    end = start + (UP + radial(twig.random() * math.tau)) * twig.uniform(.25, .67)
                    tree.sweep([start, end], [.017, .004], 3, WOOD)


def ezo(tree, variant):
    lod = tree.lod
    seed = 191 + variant * 73
    tilt = (-.27, .31, .05)[variant]

    def spine(z):
        return Vector((tilt * (z/12) ** 2, .062 * math.sin(z), z))

    tree.sweep([spine(z) for z in (-1.15, 0, 3, 7, 10, 12.1)],
               [.38, .29, .22, .14, .087, .024], (10, 6, 4)[lod], WOOD)
    if lod < 2:
        tree.well(seed, 1.39)
    # Scattered short interior sprays hide the shaft between whorls.
    for i in range(8):
        base = 3.86 + i * .95
        axis = radial(i * GOLDEN_ANGLE)
        r = 1.05 - i * .107
        tree.sweep([spine(base) + axis * .07, spine(base+.26), spine(base+1.44)],
                   [r * .85, r, r * .15], 6 if lod < 2 else 4, FIR)
    whorls = (10, 11, 9)[variant]
    for i in range(whorls):
        t = i / (whorls-1)
        count = 6 if t < .76 else 5
        for j in range(count):
            rng = random.Random(seed + 17*i + j)
            angle = i * GOLDEN_ANGLE + j * math.tau / count + rng.uniform(-.18, .18)
            axis, side = radial(angle), radial(angle + math.pi/2)
            z = (3.1, 3.7, 3.35)[variant] * (1-t) + t * 11.64 + rng.uniform(-.22, .22)
            span = (2.44, 2.03, 2.66)[variant] * (1 - t * .83) * rng.uniform(.77, 1.18)
            root = spine(z)
            sag = span * rng.uniform(.31, .51) - .27 * t
            shoulder = root + axis * span * .43 - UP * sag * .28
            toe = root + axis * span - UP * sag + side * rng.uniform(-.16, .16)
            tip = toe + axis * span * .13 + UP * rng.uniform(.03, .27)
            width = .24 + span * .18
            loaded = rng.random() < .81 or t > .69
            if lod == 2:
                if j % 2 == 0 or j == 3:
                    tree.sweep([root, shoulder, tip], [width, width * 1.46, .049], 3,
                               FIR, .93)
                continue
            if not lod:
                tree.sweep([root, shoulder, toe], [.081, .051, .013], 4, WOOD)
            tree.sweep([root, shoulder, tip], [width * .65, width, .032],
                       6 if not lod else 4, FIR, .83)
            cap = UP * width
            if not lod:
                # Hanging sprays break up the lower silhouette beneath each pillow.
                for k in range(5):
                    start = shoulder.lerp(toe, k * .23)
                    flank = side * (1 if k % 2 else -1) * width
                    end = start + flank * rng.uniform(.67, 1.31) + axis * width * .53 - cap * rng.uniform(.47, 1.)
                    tree.sweep([start, start.lerp(end, .54), end], [width * .28, width * .34, .015],
                               4, FIR, .69)
                    if k < 2 and rng.random() < .72:
                        tree.sweep([start + cap * .45, start + flank * .62 + cap * .22,
                                    start + flank * .93 - cap * .11],
                                   [width * .28, width * .39, width * .13], 5, SNOW)
            if loaded:
                # Wind packs a deep shoulder, spilling over the ends in lobes.
                if not lod:
                    tree.sweep([root + cap * .23, shoulder + cap * .46,
                                shoulder.lerp(toe, .63) + cap * .28, toe + cap * .09],
                               [width * .49, width * .98, width * .65, width * .26], 7, SNOW, .74)
                else:
                    tree.sweep([root + cap * .23, shoulder + cap * .46, toe + cap * .09],
                               [width * .49, width * .97, width * .24], 4, SNOW, .81)
    tree.sweep([spine(11.25), spine(11.84), spine(12.28)], [.29, .37, .069], 6, SNOW)


def bake(obj):
    mesh = obj.data
    mesh.calc_loop_triangles()
    vertices = {}
    indices = []
    for triangle in mesh.loop_triangles:
        ink = mesh.materials[triangle.material_index].name
        colour = bytes.fromhex(PALETTE[ink])
        for index in triangle.vertices:
            xyz = [round(v * 1000) for v in mesh.vertices[index].co]
            vertex = struct.pack("<hhh3sB", *xyz, colour, int(ink in WELL))
            indices.append(vertices.setdefault(vertex, len(vertices)))
    print(obj.name, len(vertices), "vertices", len(indices)//3, "triangles")
    return (struct.pack("<II", len(vertices), len(indices)) + b"".join(vertices) +
            struct.pack(f"<{len(indices)}H", *indices))


def build():
    if not bpy.app.background:
        raise RuntimeError("Run in background mode to protect the open Blender scene")
    bpy.ops.wm.read_factory_settings(use_empty=True)
    for ink, rgb in PALETTE.items():
        mat = bpy.data.materials.new(ink)
        mat.diffuse_color = [((v/255 + .055)/1.055)**2.4 for v in bytes.fromhex(rgb)] + [1.]
        MATERIALS[ink] = mat
    levels = []
    for lod in range(3):
        collection = bpy.data.collections.new(f"LOD{lod}")
        bpy.context.scene.collection.children.link(collection)
        collection.hide_viewport = collection.hide_render = lod != 0
        levels.append(collection)
    library = bytearray(b"JPF1")
    for species, shape, offset in (("Erman", erman, -17.5), ("Ezo", ezo, 3.5)):
        for variant in range(3):
            for lod in range(3):
                tree = Canopy(lod)
                shape(tree, variant)
                name = f"{species}_{variant+1}_LOD{lod}"
                obj = tree.object(name, levels[lod], offset + variant * 7)
                library.extend(bake(obj))
    root = Path(__file__).resolve().parents[1]
    (root / "Content/Mountain/WinterCanopy.bin").write_bytes(library)
    if "--" in sys.argv and sys.argv.index("--") + 1 < len(sys.argv):
        bpy.ops.wm.save_as_mainfile(filepath=str(Path(sys.argv[sys.argv.index("--")+1]).resolve()),
                                    compress=True)


if __name__ == "__main__":
    build()
