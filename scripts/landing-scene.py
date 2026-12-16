# SPDX-FileCopyrightText: 2026 The OpenLumiere Authors
# SPDX-License-Identifier: GPL-3.0-or-later
#
# Usage: blender -b --factory-startup --python scripts/landing-scene.py -- <out dir>
# then copy <out dir>/reference.json to scripts/landing-reference.json.
# Real-scale reference for the landing still: a headland with a lighthouse at
# dusk, seen from the shore with a 135 mm lens. Renders a preview and writes
# the projected outlines (land, lighthouse, house) as JSON for the 2D drawing.
import bpy, bmesh, math, json, random, sys
from mathutils import Vector, noise
from bpy_extras.object_utils import world_to_camera_view

out_dir = sys.argv[sys.argv.index("--") + 1]
W, H = 1280, 720
LENS = 135.0
CAM_Z = 8.0
PITCH = math.radians(1.1)          # horizon a little below the centre
LH = Vector((-84.0, 960.0, 0.0))   # lighthouse position (z found from terrain)
SUN_EL, SUN_AZ = math.radians(0.75), math.radians(2.1)  # azimuth: right of +Y

bpy.ops.wm.read_factory_settings(use_empty=True)
scene = bpy.context.scene
scene.render.resolution_x, scene.render.resolution_y = W, H
scene.render.engine = "CYCLES"
scene.cycles.samples = 48
scene.cycles.use_denoising = True
scene.view_settings.view_transform = "AgX"
scene.view_settings.look = "AgX - Medium High Contrast" if "AgX - Medium High Contrast" in [
    i.identifier for i in scene.view_settings.bl_rna.properties["look"].enum_items] else "None"


def smoothstep(a, b, x):
    t = max(0.0, min(1.0, (x - a) / (b - a)))
    return t * t * (3 - 2 * t)


def shore(y):
    """x of the waterline: the coast runs from beside the camera out to the headland."""
    if y < 40:
        return -4.0
    base = -4.0 - (y - 40) * 0.045 + 6 * math.sin(y / 90.0)
    tip = 1 - smoothstep(1000, 1060, y)          # the headland ends past the lighthouse
    return base * tip + (-400) * (1 - tip) if tip < 1 else base


def height(x, y):
    # metres from the waterline; the coast is ragged, not a ruled line
    inland = shore(y) + 4 * noise.noise(Vector((y / 25, x / 25, 5.1))) + 1.5 * noise.noise(Vector((y / 6, 2.3, x / 6))) - x
    if inland <= 0:
        return -2.0
    top = 2.0 + 15.0 * smoothstep(80, 900, y)       # land rises toward the headland
    top += 1.2 * noise.noise(Vector((x / 60, y / 60, 0.3)))
    top += 0.3 * noise.noise(Vector((x / 12, y / 12, 1.7)))
    wall = smoothstep(0, 4 + 10 * smoothstep(80, 900, y), inland)   # cliff face
    return top * wall


# Terrain
bm = bmesh.new()
nx, ny = 140, 260
xs = [-420 + i * (420 / (nx - 1)) for i in range(nx)]
ys = [30 + j * (1120 / (ny - 1)) ** 1 for j in range(ny)]
verts = [[bm.verts.new((x, y, height(x, y))) for x in xs] for y in ys]
for j in range(ny - 1):
    for i in range(nx - 1):
        bm.faces.new((verts[j][i], verts[j][i + 1], verts[j + 1][i + 1], verts[j + 1][i]))
mesh = bpy.data.meshes.new("land")
bm.to_mesh(mesh)
land = bpy.data.objects.new("land", mesh)
scene.collection.objects.link(land)
for p in mesh.polygons:
    p.use_smooth = True


def material(name, colour, rough=0.8, emit=None, strength=0.0):
    m = bpy.data.materials.new(name)
    m.use_nodes = True
    b = m.node_tree.nodes["Principled BSDF"]
    b.inputs["Base Color"].default_value = (*colour, 1)
    b.inputs["Roughness"].default_value = rough
    if emit:
        b.inputs["Emission Color"].default_value = (*emit, 1)
        b.inputs["Emission Strength"].default_value = strength
    return m


land.data.materials.append(material("rock", (0.05, 0.05, 0.045), 0.9))

# Sea
bpy.ops.mesh.primitive_plane_add(size=60000, location=(0, 20000, 0))
sea = bpy.context.object
water = material("water", (0.01, 0.02, 0.03), 0.06)
sea.data.materials.append(water)
nt = water.node_tree
bump = nt.nodes.new("ShaderNodeBump")
wave = nt.nodes.new("ShaderNodeTexWave")
wave.inputs["Scale"].default_value = 0.002
wave.inputs["Distortion"].default_value = 8
mapping = nt.nodes.new("ShaderNodeMapping")
coord = nt.nodes.new("ShaderNodeTexCoord")
mapping.inputs["Scale"].default_value = (1, 18, 1)
nt.links.new(coord.outputs["Object"], mapping.inputs["Vector"])
nt.links.new(mapping.outputs["Vector"], wave.inputs["Vector"])
nt.links.new(wave.outputs["Fac"], bump.inputs["Height"])
bump.inputs["Strength"].default_value = 0.25
nt.links.new(bump.outputs["Normal"], nt.nodes["Principled BSDF"].inputs["Normal"])

# Distant mountains, 9-14 km away
bm = bmesh.new()
mx = [-9000 + i * 60 for i in range(301)]
rows = []
random.seed(7)
for k, (dist, low, high) in enumerate([(9000, 15, 75), (13500, 40, 210)]):
    waves = [(random.uniform(0, 6.3), 1 / random.uniform(60, 500)) for _ in range(5)]
    def ridge_h(x):
        t = sum(0.5 + 0.5 * math.sin(x * f + ph) for ph, f in waves) / len(waves)
        return low + (high - low) * t ** 1.5
    row_top = [bm.verts.new((x, dist, ridge_h(x))) for x in mx]
    row_bot = [bm.verts.new((x, dist, -5)) for x in mx]
    for i in range(len(mx) - 1):
        bm.faces.new((row_bot[i], row_bot[i + 1], row_top[i + 1], row_top[i]))
mesh = bpy.data.meshes.new("mountains")
bm.to_mesh(mesh)
hills = bpy.data.objects.new("mountains", mesh)
scene.collection.objects.link(hills)
hills.data.materials.append(material("hills", (0.08, 0.08, 0.1), 1.0))

# Lighthouse, real proportions: 26 m tower, 6 m wide at the base, 4 m at the top.
LH.z = height(LH.x, LH.y)
white = material("white", (0.8, 0.78, 0.72), 0.6)
dark = material("dark", (0.03, 0.03, 0.03), 0.5)
lamp = material("lamp", (1, 0.9, 0.7), 0.3, (1.0, 0.82, 0.55), 60.0)
parts = {}


def add(kind, name, mat, **kw):
    getattr(bpy.ops.mesh, kind)(**kw)
    o = bpy.context.object
    o.name = name
    o.data.materials.append(mat)
    parts[name] = o
    return o


TOWER = 26.0
add("primitive_cone_add", "tower", white, vertices=32, radius1=3.0, radius2=2.0, depth=TOWER,
    location=(LH.x, LH.y, LH.z + TOWER / 2 - 1))
add("primitive_cylinder_add", "gallery", dark, vertices=32, radius=2.9, depth=0.5,
    location=(LH.x, LH.y, LH.z + TOWER - 1 + 0.25))
add("primitive_cylinder_add", "lantern", lamp, vertices=16, radius=1.5, depth=3.0,
    location=(LH.x, LH.y, LH.z + TOWER - 1 + 0.5 + 1.5))
add("primitive_uv_sphere_add", "dome", dark, radius=1.7,
    location=(LH.x, LH.y, LH.z + TOWER - 1 + 3.5))
parts["dome"].scale.z = 0.7
add("primitive_cube_add", "house", white, size=1, location=(LH.x + 12, LH.y + 3, LH.z + 1.5))
parts["house"].scale = (9, 6, 5)
bpy.ops.object.light_add(type="POINT", location=(LH.x, LH.y, LH.z + TOWER + 2))
bpy.context.object.data.energy = 4e5
bpy.context.object.data.color = (1, 0.85, 0.6)

# Sky and sun
world = bpy.data.worlds.new("sky")
scene.world = world
world.use_nodes = True
sky = world.node_tree.nodes.new("ShaderNodeTexSky")
for t in ("MULTIPLE_SCATTERING", "NISHITA", "SINGLE_SCATTERING"):
    try:
        sky.sky_type = t
        break
    except TypeError:
        pass
sky.sun_elevation = SUN_EL
# Blender's sky: rotation 0 puts the sun toward -Y... measured, see notes; +Y is pi.
sky.sun_rotation = SUN_AZ
sky.altitude = 10
for prop, val in (("air_density", 1.3), ("dust_density", 4.0), ("aerosol_density", 4.0)):
    if hasattr(sky, prop):
        setattr(sky, prop, val)
bg = world.node_tree.nodes["Background"]
bg.inputs["Strength"].default_value = 0.06
world.node_tree.links.new(sky.outputs["Color"], bg.inputs["Color"])

bpy.ops.object.light_add(type="SUN")
sun = bpy.context.object
sun.data.energy = 0.6
sun.data.angle = math.radians(0.53)
sun.data.color = (1, 0.6, 0.35)
direction = Vector((math.sin(SUN_AZ), math.cos(SUN_AZ), math.sin(SUN_EL)))
sun.rotation_euler = direction.to_track_quat("Z", "Y").to_euler()

# Camera
bpy.ops.object.camera_add(location=(0, 0, CAM_Z), rotation=(math.pi / 2 + PITCH, 0, 0))
cam = bpy.context.object
cam.data.lens = LENS
cam.data.sensor_width = 36
cam.data.sensor_fit = "HORIZONTAL"
cam.data.clip_end = 100000
scene.camera = cam
bpy.context.view_layer.update()


def project(co):
    v = world_to_camera_view(scene, cam, Vector(co))
    return (v.x * W, (1 - v.y) * H, v.z)


# Land silhouette: cast a ray through every pixel of each 4-px column and
# keep the first and last rows that hit the land.
deps = bpy.context.evaluated_depsgraph_get()
frame = [cam.matrix_world @ c for c in cam.data.view_frame(scene=scene)]   # tr, br, bl, tl
tr, br, bl, tl = frame
origin = cam.matrix_world.translation
land_cols = []
for px in range(0, W + 4, 4):
    u = px / W
    rows = []
    for py in range(0, H + 1):
        v = py / H
        top = tl.lerp(tr, u)
        bottom = bl.lerp(br, u)
        target = top.lerp(bottom, v)
        hit, loc, nrm, idx, obj, mtx = scene.ray_cast(deps, origin, (target - origin).normalized())
        if hit and obj.name == "land" and loc.z > 0.02:
            rows.append(py)
    if rows:
        land_cols.append([px, rows[0], rows[-1] if rows[-1] < H else H + 20])

base = project((LH.x, LH.y, LH.z))
info = {
    "lens": LENS, "camera_height": CAM_Z, "lighthouse_distance": LH.y, "lighthouse_ground": round(LH.z, 2),
    "horizon_y": round(project((0, 1e6, 0))[1], 1),
    "sun": [round(c, 1) for c in project((math.sin(SUN_AZ) * 1e6, math.cos(SUN_AZ) * 1e6, math.sin(SUN_EL) * 1e6))[:2]],
    "px_per_metre": round(abs(project((LH.x, LH.y, LH.z + 1))[1] - base[1]), 3),
    "lighthouse": {
        "x": round(base[0], 1), "base_y": round(base[1], 1),
        "gallery_y": round(project((LH.x, LH.y, LH.z + TOWER - 1))[1], 1),
        "lamp_y": round(project((LH.x, LH.y, LH.z + TOWER + 2))[1], 1),
        "top_y": round(project((LH.x, LH.y, LH.z + TOWER + 4.7))[1], 1),
    },
    "house": {"x": round(project((LH.x + 12, LH.y + 3, 0))[0], 1)},
    "land": land_cols,
}
json.dump(info, open(f"{out_dir}/reference.json", "w"), indent=1)
print("REFERENCE", {k: v for k, v in info.items() if k != "land"})

scene.render.filepath = f"{out_dir}/reference.png"
bpy.ops.render.render(write_still=True)
bpy.ops.wm.save_as_mainfile(filepath=f"{out_dir}/lighthouse-scene.blend")
