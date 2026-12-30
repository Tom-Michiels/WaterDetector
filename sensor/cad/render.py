"""Renders van de WaterDetector met de TL-136, in millimeter.

Getest met Blender 4.1. Voer uit vanuit de projectmap.
blender -b --factory-startup --python-exit-code 1 --python sensor/cad/render.py -- 2050 36 Rol Compleet Kop Plano Detail
Geometrie van de geprinte delen komt rechtstreeks uit de STL- en 3MF-bestanden.
De overige onderdelen zijn visuele modellen voor het montageoverzicht.
"""

import math
import os
import sys
import xml.etree.ElementTree as ET
import zipfile
from itertools import pairwise
from math import cos, pi, radians, sin
from pathlib import Path

import bpy
from mathutils import Vector

args = sys.argv[sys.argv.index("--") + 1 :]
W = int(args[0])
samples = int(args[1])
views = args[2:]
base = Path(__file__).resolve().parents[1]
out = Path(os.environ.get("RENDER_DIR", base / "renders"))
out.mkdir(exist_ok=True, parents=True)
files = {
    "Rol": "dicht",
    "Compleet": "open",
    "Plano": "sonde_bovenaanzicht",
    "Kop": "sonde",
    "Detail": "bovenaanzicht",
}
if not views or set(views) - set(files):
    raise ValueError("Kies Rol, Compleet, Plano, Kop of Detail")

bpy.ops.wm.read_factory_settings(use_empty=True)
sc = bpy.context.scene
sc.render.engine = "CYCLES"
sc.cycles.samples = samples
sc.cycles.use_denoising = True
sc.cycles.max_bounces = 6
sc.cycles.diffuse_bounces = 3
sc.cycles.glossy_bounces = 3
sc.cycles.use_adaptive_sampling = True
sc.cycles.adaptive_threshold = 0.035
if os.getenv("GPU", "0") == "1":
    try:
        pref = bpy.context.preferences.addons["cycles"].preferences
        pref.compute_device_type = "METAL"
        pref.refresh_devices()
        for d in pref.devices:
            d.use = d.type == "METAL"
        if any(d.use for d in pref.devices):
            sc.cycles.device = "GPU"
    except (AttributeError, TypeError):
        pass
sc.render.image_settings.file_format = "PNG"
sc.render.resolution_percentage = 100
sc.view_settings.view_transform = "AgX"
sc.view_settings.look = "AgX - Medium High Contrast"
sc.world = bpy.data.worlds.new("Studio")
sc.world.use_nodes = True
sc.world.node_tree.nodes["Background"].inputs[0].default_value = (0.86, 0.93, 1, 1)
sc.world.node_tree.nodes["Background"].inputs[1].default_value = 0.44


def srgb(h):
    c = [int(h[i : i + 2], 16) / 255 for i in [0, 2, 4]]
    return tuple(((v + 0.055) / 1.055) ** 2.4 if v > 0.04045 else v / 12.92 for v in c) + (1,)


def mat(name, h, metal=0, r=0.4, tex=0):
    a = bpy.data.materials.new(name)
    a.use_nodes = True
    nt = a.node_tree
    nd = nt.nodes
    li = nt.links
    b = nd["Principled BSDF"]
    b.inputs["Base Color"].default_value = srgb(h)
    b.inputs["Metallic"].default_value = metal
    b.inputs["Roughness"].default_value = r
    if tex:
        tc = nd.new("ShaderNodeTexCoord")
        n = nd.new("ShaderNodeTexNoise")
        n.inputs["Scale"].default_value = 9
        n.inputs["Detail"].default_value = 2
        bump = nd.new("ShaderNodeBump")
        bump.inputs["Strength"].default_value = tex
        bump.inputs["Distance"].default_value = 0.038
        li.new(tc.outputs["Object"], n.inputs[0])
        li.new(n.outputs["Fac"], bump.inputs["Height"])
        li.new(bump.outputs[0], b.inputs["Normal"])
    return a


shell = mat("Lichtgrijs", "DCE3E1", 0, 0.39, 0.25)
petrol = mat("Blauwe kabelklem", "0E52C5", 0, 0.35, 0.22)
brass = mat("Messing", "DB9930", 0.77, 0.28)
silver = mat("Rvs", "C1C8CD", 0.86, 0.26)
gun = mat("Donker staal", "53606B", 0.72, 0.3)
pitch = mat("Zwart", "06090D", 0.07, 0.52)
pvc = mat("Kabelmantel", "202731", 0.0, 0.4, 0.14)
strap = mat("Nylon", "242A2D", 0, 0.34)
esp = mat("C3", "142027", 0.1, 0.38)
blue = mat("Omvormer", "184790", 0.13, 0.37)
cer = mat("Keramiek", "913629", 0.05, 0.32)
pot = mat("Trimmer", "167DC5", 0.13, 0.44)
board = mat("Meetprint", "136257", 0.15, 0.42)
danger = mat("Plus", "DA382B")
orange = mat("24V", "EF6731")
signal = mat("Signaal", "F1C244")
dark = mat("Min", "20232A")
returnwire = mat("Retour", "5186AF")
chip = mat("IC", "303236")
ivory = mat("Wit", "F9F3E4", 0, 0.48)
ocean = mat("Weerstanden", "7EB7D0", 0, 0.3)
brown = mat("Bruin", "672920")
floor = mat("Achtergrond", "BAC6CF", 0, 0.6)
gold = mat("Goud", "E4B04A", 0.67, 0.24)
groups = {}
group = "vast"


def reg(o, material, bevel=0, smooth=False):
    groups.setdefault(group, []).append(o)
    o.data.materials.append(material)
    if bevel:
        mod = o.modifiers.new("Rand", "BEVEL")
        mod.width = bevel
        mod.segments = 3
        mod.limit_method = "ANGLE"
        mod.angle_limit = 0.5
        mod.harden_normals = True
        mod = o.modifiers.new("Normaal", "WEIGHTED_NORMAL")
        mod.keep_sharp = True
    if smooth:
        for p in o.data.polygons:
            p.use_smooth = True
    return o


def cube(loc, dims, m, bev=0, rot=(0, 0, 0)):
    bpy.ops.mesh.primitive_cube_add(size=1, location=loc)
    o = bpy.context.object
    for v in o.data.vertices:
        for j in range(3):
            v.co[j] *= dims[j]
    o.rotation_euler = rot
    return reg(o, m, bev)


def cyl(loc, r, h, m, bev=0, rot=(0, 0, 0), n=48):
    bpy.ops.mesh.primitive_cylinder_add(vertices=n, radius=r, depth=h, location=loc, rotation=rot)
    return reg(bpy.context.object, m, bev)


def torus(loc, r, b, m, rot=(0, 0, 0)):
    bpy.ops.mesh.primitive_torus_add(
        major_segments=40, minor_segments=8, major_radius=r, minor_radius=b, location=loc, rotation=rot
    )
    return reg(bpy.context.object, m, 0, True)


def mesh(file, m, loc=(0, 0, 0), a=0, bev=0.15):
    if file in ("blauw", "wit"):
        with zipfile.ZipFile(base / "print/deksel_blauw_wit.3mf") as archive:
            model = ET.fromstring(archive.read("3D/3dmodel.model"))
        part = next(obj for obj in model.findall(".//{*}object") if obj.get("name", "").endswith(file))
        verts = [
            (float(v.get("x")) + 58, float(v.get("y")), float(v.get("z"))) for v in part.findall(".//{*}vertex")
        ]
        faces = [tuple(int(t.get(k)) for k in ("v1", "v2", "v3")) for t in part.findall(".//{*}triangle")]
        data = bpy.data.meshes.new(file)
        data.from_pydata(verts, [], faces)
        data.update()
        o = bpy.data.objects.new(file, data)
        sc.collection.objects.link(o)
    else:
        bpy.ops.wm.stl_import(filepath=str(base / "print" / (file + ".stl")))
        o = bpy.context.object
    o.location = loc
    o.rotation_euler.x = a
    # Avoid faceted normals on circular and cylindrical walls
    import bmesh

    bm = bmesh.new()
    bm.from_mesh(o.data)
    for e in bm.edges:
        if e.is_manifold:
            e.smooth = e.calc_face_angle(0) < 0.42
    for f in bm.faces:
        f.smooth = True
    bm.to_mesh(o.data)
    bm.free()
    o.data.set_sharp_from_angle(angle=0.42)
    return reg(o, m, bev)


def txt(s, loc, size, m, ang=0):
    t = bpy.data.curves.new("T", "FONT")
    t.body = s
    t.align_x = "CENTER"
    t.align_y = "CENTER"
    t.size = size
    t.extrude = 0.01
    t.resolution_u = 4
    ob = bpy.data.objects.new("Opdruk", t)
    sc.collection.objects.link(ob)
    ob.location = loc
    ob.rotation_euler.z = ang
    return reg(ob, m)


def wire(coords, r, m):
    c = bpy.data.curves.new("Draad", "CURVE")
    c.dimensions = "3D"
    c.resolution_u = 16
    c.bevel_depth = r
    c.bevel_resolution = 5
    c.use_fill_caps = True
    sp = c.splines.new("BEZIER")
    sp.bezier_points.add(len(coords) - 1)
    for bp, co in zip(sp.bezier_points, coords):
        bp.co = co
        bp.handle_left_type = "AUTO"
        bp.handle_right_type = "AUTO"
    o = bpy.data.objects.new("Kabel", c)
    sc.collection.objects.link(o)
    return reg(o, m)


def bolt(x, y, z, shaft=0):
    if shaft:
        cyl((x, y, z - shaft / 2), 1.32, shaft, silver, 0.08)
        for i in range(15):
            torus((x, y, z - 0.32 - i * 0.5), 1.34, 0.14, silver)
    cyl((x, y, z + 0.84), 2.82, 1.68, silver, 0.66)
    cyl((x, y, z + 1.68), 1.18, 0.03, gun, 0, n=6)
    cyl((x, y, z + 1.7), 1.04, 0.02, pitch, 0, n=6)


def tie(x, y, w, b, t, head=1):
    # Rounded rectangular cross-section of a cable tie bent around a PCB and through the pedestal
    half = 1.25
    th = 0.73
    outer = []
    inner = []
    for loop, off in [(outer, th), (inner, 0)]:
        r = 1.55
        for cy, cz, angle in [
            (y + w / 2 - r, b + r, -90),
            (y + w / 2 - r, t - r, 0),
            (y - w / 2 + r, t - r, 90),
            (y - w / 2 + r, b + r, 180),
        ]:
            for j in range(9):
                loop.append(
                    (
                        cy + (r + off) * cos(radians(angle + 90 * j / 8)),
                        cz + (r + off) * sin(radians(angle + 90 * j / 8)),
                    )
                )
    v = [(xx, yy, zz) for xx in [x - half, x + half] for loop in [outer, inner] for yy, zz in loop]
    n = len(outer)
    f = []
    for i in range(n):
        j = (i + 1) % n
        for a, d in [(0, 2), (2, 3), (3, 1), (1, 0)]:
            f.append([a * n + i, a * n + j, d * n + j, d * n + i])
    me = bpy.data.meshes.new("Nylon")
    me.from_pydata(v, [], f)
    me.update()
    import bmesh

    bm = bmesh.new()
    bm.from_mesh(me)
    bmesh.ops.recalc_face_normals(bm, faces=list(bm.faces))
    bm.to_mesh(me)
    bm.free()
    o = bpy.data.objects.new("Kabelbinder", me)
    sc.collection.objects.link(o)
    reg(o, strap, 0.095)
    cube((x, y + head * (w / 2 + 0.92), t - 1.0), (4.1, 3.8, 3.7), strap, 0.45)
    cube((x, y + head * (w / 2 + 0.92), t + 0.88), (2.6, 0.9, 0.09), chip, 0.04)
    for i in range(-10, 11):
        cube((x, y + i * 0.59, t + th), (1.72, 0.13, 0.055), chip, 0.018)


def pad(x, y):
    cyl((x, y, 10.104), 0.91, 0.033, gold)
    cyl((x, y, 10.133), 0.49, 0.033, pitch)


def part(x, y, l, w, h, m):
    cube((x, y, 10.1 + h / 2), (l, w, h), m, 0.11)
    for s in [-1, 1]:
        cube((x + s * (l / 2 - 0.17), y, 10.14 + h / 2), (0.35, w + 0.04, h + 0.02), silver, 0.06)


def axisx(p, r, l, m, bev=0.03):
    return cyl(p, r, l, m, bev, (0, pi / 2, 0))


mesh("bak", shell)
group = "montage"
mesh("klem", petrol, (102, 0, 19.5), pi)
for y in [-10.5, 10.5]:
    bolt(102, y, 19.5)
for x in [6.5, 109.5]:
    for y in [-32.5, 32.5]:
        cyl((x, y, 25.86), 2.15, 0.32, brass, 0.05)
        torus((x, y, 26), 1.62, 0.16, gold)
        cyl((x, y, 26.03), 1.36, 0.018, brown)
        cyl((x, y, 26.05), 1.18, 0.02, pitch)
        for i in range(22):
            a = 2 * pi * i / 22
            cube((x + 1.97 * cos(a), y + 1.97 * sin(a), 26.02), (0.26, 0.12, 0.08), brass, 0.03, (0, 0, a))
# Black SuperMini
esp0 = len(groups[group])
cube((14.5, 0, 9.3), (22.8, 18.2, 1.6), esp, 0.25)
for i in range(8):
    for s, lab in [
        (-1, ["5V", "G", "3V", "4", "3", "2", "1", "0"]),
        (1, ["5", "6", "7", "8", "9", "10", "20", "21"]),
    ]:
        x = 5.61 + 2.54 * i
        pad(x, s * 7.62)
        txt(lab[i], (x, s * 6.14, 10.15), 0.92, ivory)
cube((4.25, 0, 11.95), (7.05, 9.05, 3.26), silver, 0.82)
cube((0.69, 0, 11.95), (0.27, 8.52, 2.77), pitch, 0.13)
cube((0.48, 0, 11.95), (0.47, 6.6, 0.68), chip, 0.17)
for y in [-5.64, 5.64]:
    cube((6.3, y, 10.88), (3.36, 2.56, 1.54), silver, 0.18)
    cyl((6.3, y, 11.89), 0.81, 0.66, chip, 0.1)
cube((16.23, -0.27, 10.7), (5.4, 5.4, 1.14), chip, 0.15)
txt("ESP32", (16.23, 0.1, 11.3), 1.06, silver)
txt("C3", (16.23, -1.13, 11.3), 1.04, silver)
for y in [-4.3, 4.0]:
    for i in range(4):
        part(13.45 + 2.36 * i, y, 1.58, 0.85, 0.66, chip if i % 2 else brass)
part(22, 0.6, 2.92, 2.22, 1.05, silver)
part(24.4, -3.3, 1.52, 3.21, 1.26, cer)
part(9.42, -3.52, 1.04, 1.44, 0.68, ivory)
tie(10.73, 0, 19, 4.27, 11.13)
for ob in groups[group][esp0:]:
    ob.location.x -= 0.5
# Adjustable step-up module
startBoost = len(groups[group])
cube((52, 14, 9.3), (37.5, 18, 1.6), blue, 0.32)
for x in [36.2, 67.8]:
    for s in [-1, 1]:
        y = 14 + s * 4.85
        pad(x, y)
        txt(("IN" if x < 50 else "OUT") + ("+" if s == 1 else "-"), (x, 14 + s * 2.15, 10.13), 1.21, ivory)
cyl((43.96, 15.1, 12.81), 4.47, 5.46, chip, 0.32)
cyl((43.96, 15.1, 15.56), 3.49, 0.15, strap, 0.055)
txt("220", (43.96, 15.1, 15.66), 2.87, ivory)
part(43.2, 8.02, 4.3, 2.13, 1.8, pitch)
part(47.94, 8, 2.47, 1.25, 1.04, brass)
for y in [10, 14, 17]:
    part(55.57, y, 2.03, 1.33, 0.75, chip)
cube((61.5, 15, 14.7), (5.4, 9.5, 9.2), pot, 0.32)
cyl((61.5, 17.92, 19.58), 1.64, 0.8, brass, 0.16)
cube((61.5, 17.92, 20.01), (2.84, 0.49, 0.06), brown, 0.025, (0, 0, 0.62))
txt("103", (61.5, 13.07, 19.33), 1.7, ivory)
txt("DC-DC", (60.4, 7.36, 10.13), 1.72, ivory)
# The locations and lengths of the trimmer leads are illustrative.
for v in [-2.54, 0, 2.54]:
    x = 61.5 + (0.5 if not v else -0.5)
    cyl((x, 15 + v, 8.35), 0.97, 0.38, silver, 0.16)
    cube((x, 15 + v, 6.75), (0.57, 0.53, 3.5), silver, 0.07)

tie(52, 14, 20.9, 4.54, 10.45, 1)
for ob in groups[group][startBoost:]:
    ob.location.x += 8
    ob.location.y += 7.5
# uPesy V1 Mini. First row on the right, A-J from the back to the front.
black = mat("Printplaat", "181B20", 0.08, 0.46)
cube((60, -12.5, 10.8), (51.054, 38.354, 1.6), black, 0.76)


def X(row):
    return 60 + (9 - row) * 2.54


def Y(letter):
    i = "ABCDEFGHIJ".index(letter)
    return -12.5 + (5.5 - i - (2 if i > 4 else 0)) * 2.54


for row in range(1, 18):
    for yp in [3.71, -28.71]:
        txt(str(row), (X(row), yp, 11.63), 1.2, ivory, -pi / 2)
    for bank in ["ABCDE", "FGHIJ"]:
        cube((X(row), (Y(bank[0]) + Y(bank[4])) / 2, 11.612), (0.91, 10.16, 0.024), gun)
        for letter in bank:
            x = X(row)
            y = Y(letter)
            if row == 1:
                for s in [-1, 1]:
                    txt(letter, (60 + s * 22.87, y, 11.64), 1.54, ivory, -pi / 2)
            cyl((x, y, 11.65), 0.9, 0.065, silver, n=24)
            cyl((x, y, 11.695), 0.51, 0.036, pitch, n=22)
for x in [37.14, 82.86]:
    for y in [4.01, -29.01]:
        cyl((x, y, 11.63), 1.025, 0.05, pitch)
for x in [44.76, 75.24]:
    bolt(x, -12.5, 11.6)
txt("uPesy", (60, -12.5, 11.63), 3.05, ivory)


def resistor(xa, xb, y, mats, big=False):
    z = 13.8 if big else 13.35
    x = (xa + xb) / 2
    f = 1.36 if big else 1
    for x0, x1 in [(xa, x + 3.1 * f), (xb, x - 3.1 * f)]:
        wire([(x0, y, 11.6), (x0, y, z - 0.41), ((x0 + x1) / 2, y, z), (x1, y, z)], 0.24, silver)
        cyl((x0, y, 11.73), 0.69, 0.29, silver, 0.1, n=24)
    axisx((x, y, z), 1.16 * f, 6.9 * f, ocean, 0.42)
    for s in [-1, 1]:
        axisx((x + s * 2.41 * f, y, z), 1.29 * f, 1.63 * f, ocean, 0.39)
    for i, m in enumerate(mats):
        axisx(
            (x + [-2.25, -1.22, -0.19, 0.84, 2.28][i] * f, y, z),
            (1.298 if i in (0, 4) else 1.174) * f,
            0.44 * f,
            m,
            0.033,
        )


resistor(X(5), X(13), Y("F"), [signal, mat("Violet", "75367D"), pitch, pitch, brown], True)
resistor(X(5), X(9), Y("H"), [brown, pitch, pitch, danger, brown])
resistor(X(9), X(13), Y("I"), [brown, pitch, pitch, brown, brown])
wire([(7.65, -7.62, 10.36), (10.1, -10.65, 10.8), (12.3, -10.68, 10.93)], 0.21, silver)
wire([(15.27, -7.62, 10.24), (15.1, -10.5, 11.35), (14.3, -10.6, 11.46)], 0.21, silver)
cube((13.26, -10.6, 11.6), (3.4, 1.44, 2.56), orange, 0.63)
# Cable and sensor loop
wire(
    [
        (5.11, -7.62, 10.1),
        (5, -9.6, 13),
        (9, -14, 13),
        (24, -14, 9),
        (29.45, -8, 8),
        (30, 14, 10),
        (33, 23, 11),
        (42, 26.35, 13.4),
        (44.2, 26.35, 10.2),
    ],
    0.67,
    danger,
)
wire(
    [
        (7.65, -7.62, 10.13),
        (8, -11.6, 11.7),
        (15.1, -16.5, 9.3),
        (26, -15, 6),
        (31.6, -8.1, 8.4),
        (32, 9, 10.6),
        (36, 15, 12),
        (43.4, 16.35, 12.7),
        (44.2, 16.65, 10.1),
    ],
    0.67,
    dark,
)
wire(
    [
        (15.27, -7.62, 10.1),
        (15.93, -10.5, 12.56),
        (20, -21, 10),
        (31, -30, 10.9),
        (52, -30.9, 14.4),
        (60, -28.2, 14.2),
        (60, Y("J"), 11.64),
    ],
    0.55,
    signal,
)
wire(
    [
        (X(13), Y("J"), 11.65),
        (47.2, -26.4, 14.7),
        (39, -24.4, 15.2),
        (29, -22, 13.6),
        (12, -18.7, 12.15),
        (7.65, -7.62, 10.13),
    ],
    0.59,
    dark,
)
wire(
    [
        (92, 1.45, 12.5),
        (89.5, 2.3, 12.75),
        (88, 14, 12.94),
        (85.5, 23, 12.78),
        (78, 26.5, 14.22),
        (75.8, 26.35, 10.12),
    ],
    0.82,
    orange,
)
wire(
    [
        (92, -1.47, 12.5),
        (89, -3.56, 12.38),
        (87.74, -11, 11.67),
        (82.9, -24.8, 13.67),
        (72, -26.8, 14.22),
        (X(5), Y("J"), 11.65),
    ],
    0.81,
    returnwire,
)
for x, y in [(15.27, -7.62), (7.65, -7.62), (5.11, -7.62), (44.2, 26.35), (44.2, 16.65), (75.8, 26.35)]:
    cyl((x, y, 10.35), 0.99, 0.53, silver, 0.24)
for i in [5, 9, 13]:
    cyl((X(i), Y("J"), 11.9), 0.91, 0.54, silver, 0.24)
axisx((105, 0, 12.5), 3.6, 28, pvc, 0.04)
# Rotational profiles along X in mm, measured from the front of the sensing cap.
group = "TL-136"
inox = mat("Geborsteld rvs 304", "DAE0E4", 0.965, 0.217)
endsteel = mat("Draaiwerk", "D3D7DA", 0.97, 0.245)
rubber = mat("Trekontlasting", "151B20", 0.015, 0.435, 0.16)
cord = mat("Mantel", "131923", 0.04, 0.283, 0.042)
gasket = mat("Naad", "202429", 0.42, 0.37)
# Circumferential machining marks, in the local coordinates of the probe.
for m in [inox, endsteel]:
    nt = m.node_tree
    nd = nt.nodes
    li = nt.links
    b = nd["Principled BSDF"]
    tc = nd.new("ShaderNodeTexCoord")
    v = nd.new("ShaderNodeVectorMath")
    v.operation = "MULTIPLY"
    v.inputs[1].default_value = (10, 0.023, 0.023)
    n = nd.new("ShaderNodeTexNoise")
    n.inputs["Scale"].default_value = 1
    n.inputs["Detail"].default_value = 2
    li.new(tc.outputs["Object"], v.inputs[0])
    li.new(v.outputs["Vector"], n.inputs[0])
    bump = nd.new("ShaderNodeBump")
    bump.inputs["Strength"].default_value = 0.12
    bump.inputs["Distance"].default_value = 0.014
    li.new(n.outputs["Fac"], bump.inputs["Height"])
    li.new(bump.outputs[0], b.inputs["Normal"])


def turned(name, profile, material, n=160):
    # Closed body with smooth turned sides and planar end faces.
    verts = [(x, r * cos(j * 2 * pi / n), r * sin(j * 2 * pi / n)) for x, r in profile for j in range(n)]
    last = (len(profile) - 1) * n
    faces = [(i + j, i + (j + 1) % n, i + n + (j + 1) % n, i + n + j) for i in range(0, last, n) for j in range(n)]
    faces.extend([tuple(reversed(range(n))), tuple(range(last, last + n))])
    data = bpy.data.meshes.new(name)
    data.from_pydata(verts, [], faces)
    data.update()
    ob = bpy.data.objects.new(name, data)
    sc.collection.objects.link(ob)
    reg(ob, material, 0, True)
    data.set_sharp_from_angle(angle=0.55)
    return ob


cap = turned(
    "Inlaatkap",
    [
        (0, 9.3),
        (0.06, 9.54),
        (0.16, 9.7),
        (4.32, 13.86),
        (4.52, 13.97),
        (4.77, 14),
        (16.65, 14),
        (16.84, 13.97),
        (16.93, 13.87),
    ],
    endsteel,
)


def bore(point, direction, r):
    pt = Vector(point)
    dr = Vector(direction).normalized()
    bpy.ops.mesh.primitive_cylinder_add(vertices=64, radius=r, depth=12, location=pt + dr * 2.35)
    tool = bpy.context.object
    tool.rotation_euler = dr.to_track_quat("Z", "Y").to_euler()
    mod = cap.modifiers.new("Boring", "BOOLEAN")
    mod.operation = "DIFFERENCE"
    mod.object = tool
    bpy.context.view_layer.objects.active = cap
    bpy.ops.object.modifier_apply(modifier=mod.name)
    bpy.data.objects.remove(tool, do_unlink=True)


bore((0, 0, 0), (1, 0, 0), 1.48)
for j in range(4):
    a = radians(7 + 90 * j)
    bore((2.26, 11.8 * cos(a), 11.8 * sin(a)), (1, -cos(a), -sin(a)), 1.78)
for f in cap.data.polygons:
    f.use_smooth = True
cap.data.set_sharp_from_angle(angle=0.42)
mod = cap.modifiers.new("Ontbramen", "BEVEL")
mod.width = 0.12
mod.segments = 3
mod.limit_method = "ANGLE"
mod.angle_limit = 0.49
mod.harden_normals = True
turned("Voeg", [(16.92, 13.86), (17.12, 13.86)], gasket)
turned(
    "Meetbuis", [(17.1, 13.86), (17.24, 14), (107.43, 14), (107.67, 13.94), (107.91, 13.72), (108, 13.44)], inox
)
turned(
    "Kabeltule",
    [
        (107.9, 10.64),
        (108.16, 10.88),
        (108.68, 11.08),
        (116, 11.08),
        (119, 10.76),
        (124, 9.68),
        (139, 6.69),
        (143.4, 6.12),
        (144.3, 5.86),
        (144.72, 5.41),
        (144.9, 5.03),
    ],
    rubber,
)
turned("Afdichting", [(144.8, 4.27), (145.16, 4.08), (145.49, 3.8)], strap)
# 5 m cable: 28 mm behind/inside the side wall, two tails and a four-layer winding.
group = "rol"
cx, cy = 239, -41
spacing = 7.65


def lead(a, b, c, d):
    return [
        tuple(
            (1 - t) ** 3 * q + 3 * (1 - t) ** 2 * t * r + 3 * (1 - t) * t * t * s + t**3 * u
            for q, r, s, u in zip(a, b, c, d)
        )
        for t in (j / 40 for j in range(40))
    ]


def coil(rad):
    outer = rad + spacing
    start = (cx, cy + outer, 4.7)
    end = (cx, cy - outer - spacing, 4.7 + spacing * 3)
    pts = lead((118.8, 0, 12.5), (156, 0, 12.5), (145, cy + outer, 4.7), start)
    layers = [
        (1, 0),
        (0, 0),
        (-1, 0),
        (-1, 1),
        (0, 1),
        (1, 1),
        (1, 2),
        (0, 2),
        (-1, 2),
        (-1, 3),
        (0, 3),
        (1, 3),
        (2, 3),
    ]
    ramps = [0.84, 0.84, 0.72, 0.60, 0.60, 0.48, 0.36, 0.36, 0.24, 0.12, 0.12, 0.12]
    for j in range(1840):
        t = j / 160
        k = int(t)
        u = min(1, max(0, (t - k - ramps[k]) / 0.20 + 0.5))
        u = u * u * (3 - 2 * u)
        a, z = layers[k]
        b, h = layers[k + 1]
        r = rad + spacing * (a + u * (b - a))
        # A slight variation in the winding around its common centre.
        r += 0.74 * sin(2 * pi * t * 2) + 0.32 * sin(2 * pi * t * 3)
        pts.append((cx + r * sin(2 * pi * t), cy + r * cos(2 * pi * t), 4.7 + spacing * (z + u * (h - z))))
    pts += lead(end, (186, cy - outer - spacing, end[2]), (182, -87, 14), (137, -87, 14)) + [(137, -87, 14)]
    length = 27.8 + sum(math.dist(a, b) for a, b in pairwise(pts))
    return length, pts


rad = 65
for it in range(6):
    length, pts = coil(rad)
    rad += (5000 - length) / (11.5 * 2 * pi)
assert abs(length - 5000) < 0.1
print(f"Kabel {length:.1f} mm, gemiddelde straal {rad:.1f} mm")
curve = bpy.data.curves.new("Kabel 5 m", "CURVE")
curve.dimensions = "3D"
curve.resolution_u = 2
curve.bevel_depth = 3.6
curve.bevel_resolution = 5
curve.use_fill_caps = True
sp = curve.splines.new("POLY")
sp.points.add(len(pts) - 1)
for p, pos in zip(sp.points, pts):
    p.co = (*pos, 1)
ob = bpy.data.objects.new("Opgerolde kabel", curve)
sc.collection.objects.link(ob)
reg(ob, cord)
nylon = mat("Bundelband", "E4E6DD", 0, 0.39, 0.025)


def bundel(t):
    a = 2 * pi * t
    dist = rad + 0.74 * sin(2 * a) + 0.32 * sin(3 * a)

    def pos(tangent, r, z):
        return (cx + (r + dist) * sin(a) + tangent * cos(a), cy + (r + dist) * cos(a) - tangent * sin(a), z)

    path = []
    for x, z, angle in [
        (spacing, 4.7, -90),
        (spacing, 4.7 + 3 * spacing, 0),
        (-spacing, 4.7 + 3 * spacing, 90),
        (-spacing, 4.7, 180),
    ]:
        for i in range(13):
            b = radians(angle + 90 * i / 12)
            path.append((x + 3.99 * cos(b), z + 3.99 * sin(b)))
    verts = [pos(u, r, z) for u in (-1.52, 1.52) for r, z in path]
    n = len(path)
    faces = [(i, (i + 1) % n, n + (i + 1) % n, n + i) for i in range(n)]
    me = bpy.data.meshes.new("Band")
    me.from_pydata(verts, [], faces)
    me.update()
    o = bpy.data.objects.new("Bundelband", me)
    sc.collection.objects.link(o)
    reg(o, nylon, 0, True)
    m = o.modifiers.new("Dikte", "SOLIDIFY")
    m.thickness = 0.62
    m.offset = 0
    m = o.modifiers.new("Hoekjes", "BEVEL")
    m.width = 0.10
    m.segments = 2
    cube(pos(0, spacing, 32.2), (4.5, 4.1, 2.4), nylon, 0.55, (0, 0, -a))
    cube(pos(0, spacing + 0.04, 33.42), (3.1, 0.65, 0.1), shell, 0.04, (0, 0, -a))


bundel(0.085)
bundel(0.603)
group = "deksel"
lid = mesh("blauw", mat("Blauw", "0E52C5", 0, 0.47, 0.18), (0, 0, 30), pi, 0)
badge = mesh("wit", mat("Symbool", "FFFFFF", 0, 0.47, 0.18), (0, 0, 30), pi, 0)
group = "dicht"
for x in [6.5, 109.5]:
    for y in [-32.5, 32.5]:
        bolt(x, y, 28.2)
group = "schroeven"
for i in range(4):
    bolt(-13, 15 - 11 * i, 8, 8)
group = "studio"
cube((0, 0, -1.01), (1600, 1600, 2), floor)


def lamp(pos, power, size, col, target=(38, 8, 6)):
    la = bpy.data.lights.new("Softbox", "AREA")
    la.energy = power
    la.size = size
    la.shape = "DISK"
    la.color = col
    ob = bpy.data.objects.new("Softbox", la)
    sc.collection.objects.link(ob)
    ob.location = pos
    ob.rotation_euler = (Vector(target) - ob.location).to_track_quat("-Z", "Y").to_euler()


lamp((-62, -78, 212), 480000, 136, (1, 0.92, 0.81))
lamp((110, 122, 148), 365000, 112, (0.87, 0.95, 1))
lamp((-85, 96, 65), 135000, 105, (0.84, 0.95, 1))
cam = bpy.data.objects.new("Camera", bpy.data.cameras.new("Camera"))
sc.collection.objects.link(cam)
sc.camera = cam
cam.data.type = "ORTHO"
cam.data.clip_end = 1600


# The long softboxes also provide reflections in the brushed stainless steel.
def strip(pos, target, w, h, power, col):
    la = bpy.data.lights.new("Strip", "AREA")
    la.energy = power
    la.size = w
    la.size_y = h
    la.shape = "RECTANGLE"
    la.color = col
    ob = bpy.data.objects.new("Strip", la)
    sc.collection.objects.link(ob)
    ob.location = pos
    ob.rotation_euler = (Vector(target) - ob.location).to_track_quat("-Z", "Y").to_euler()


strip((83, -230, 90), (63, -80, 14), 270, 30, 123000, (0.94, 0.97, 1))
strip((69, -44, 183), (53, -80, 14), 280, 34, 75000, (1, 0.99, 0.96))
lamp((336, 54, 234), 290000, 175, (0.93, 0.96, 1), (255, -24, 0))
strip((248, -30, 105), (120, -50, 0), 162, 73, 112000, (0.82, 0.93, 1))
sc.world.node_tree.nodes["Background"].inputs[1].default_value = 0.29
sc.view_settings.exposure = -0.08


def view(name, at, direction, scale, ratio, omit, probe=(-8, -87, 14), cover=(4, 103, 5.8)):
    for g, go in groups.items():
        for o in go:
            o.hide_render = g in omit
    for ob in groups["TL-136"]:
        ob.location = probe
    lid.location = (0, 0, 30) if name in ["Rol", "Kop"] else cover
    badge.location = lid.location.copy()
    cam.location = Vector(at) + Vector(direction).normalized() * 490
    cam.rotation_euler = (-Vector(direction)).to_track_quat("-Z", "Y").to_euler()
    if name in ["Plano", "Detail"]:
        cam.rotation_euler = (0, 0, 0)
    cam.data.ortho_scale = scale
    sc.render.resolution_x = W
    sc.render.resolution_y = round(W / ratio)
    sc.render.filepath = str(out / (files[name] + ".png"))
    bpy.ops.render.render(write_still=True)


for nm in views:
    if nm == "Rol":
        view(nm, (152, -35, 12), (-0.425, -1, 1.58), 380, 1.54, ["schroeven"], (-8, -87, 14))
    if nm == "Compleet":
        view(nm, (145, -1, 10), (-0.26, -1, 2.45), 418, 1.46, ["dicht"], (-8, -87, 14), (4, 103, 5.8))
    if nm == "Plano":
        view(nm, (154, -33, 10), (0, -0.00001, 1), 369, 1.74, ["schroeven", "dicht", "deksel"], (-8, -87, 14))

    if nm == "Kop":
        view(nm, (51, -82, 14), (-0.83, -1, 0.71), 177, 2.12, ["schroeven"], (-8, -87, 14))
    if nm == "Detail":
        view(nm, (58, 0, 8), (0, 0, 1), 150, 1.25, ["schroeven", "dicht", "deksel"], (-8, -87, 14))
