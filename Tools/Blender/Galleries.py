"""Build Shanghai's elliptical gallery module and extract UE loft profiles.

blender -b --factory-startup --disable-autoexec --python-exit-code 1 -P Tools/Blender/Galleries.py
Append -- --check to verify the committed table without writing files.
Dimensions in metres inferred from the existing track, not a survey.
Visual reference https://tilke.de/projects/shanghai-international-circuit/
"""
import math
import sys
from pathlib import Path

import bpy
from mathutils import Vector

ROOT = Path(__file__).resolve().parents[2]
BAKE = ROOT / "Source/Shanghai/Private/ShanghaiGalleryBake.inl"
STUDIO = ROOT / ".local/v90/SkyGalleries.blend"
CHECK = "--check" in sys.argv
bpy.ops.wm.read_factory_settings(use_empty=True)
scene = bpy.context.scene
scene.unit_settings.system = "METRIC"
scene.unit_settings.scale_length = 1.0
scene["module"] = "Positive station. Mirror sweep in UE for the west gallery."
scene["datum"] = "X track axis, Y across pit lane, Z above road crown in metres"
mats = []
for name, rgb, rough, metal in [
    ("Satin aluminium", (.508, .558, .617), .38, .31),
    ("Deep reveal", (.013, .022, .046), .56, .1),
    ("Solar glass", (.053, .119, .157), .21, .47),
    ("Lantern red", (.67, .021, .019), .46, .13),
    ("Brass", (.85, .47, .06), .33, .35),
]:
    m = bpy.data.materials.new(name)
    m.diffuse_color = (*rgb, 1.)
    m.roughness = rough
    m.metallic = metal
    if bpy.app.version < (5, 0, 0):
        m.use_nodes = True
    p = m.node_tree.nodes.get("Principled BSDF")
    for key, value in [("Base Color", m.diffuse_color), ("Roughness", rough), ("Metallic", metal)]:
        p.inputs[key].default_value = value
    mats.append(m)


def mesh(name, points, faces, slots):
    data = bpy.data.meshes.new(name)
    data.from_pydata(points, [], faces)
    for material in mats:
        data.materials.append(material)
    assert not data.validate(verbose=True)
    for face, slot in zip(data.polygons, slots, strict=True):
        face.material_index = slot
        assert face.area > .000001
    obj = bpy.data.objects.new(name, data)
    scene.collection.objects.link(obj)
    return obj


# Half section. Material at each row lines the strip up to the following row.
# Keel, two folded drip edges, set-back ribbon windows and a rolled crown.
section = [
    (0, 26.40, 0), (3.74, 26.49, 0), (7.24, 26.77, 0), (10.44, 27.26, 0),
    (13.06, 27.95, 0), (14.95, 28.73, 0), (16.18, 29.45, 0),
    (16.84, 30.04, 1), (16.93, 30.22, 0), (17.46, 30.36, 0),
    (17.47, 30.54, 1), (16.97, 30.59, 2), (17.19, 32.63, 1),
    (17.66, 32.69, 0), (17.69, 32.82, 1), (17.24, 32.88, 2),
    (17.57, 35.30, 1), (18.63, 35.42, 0), (18.82, 35.57, 0),
    (18.79, 35.77, 0), (18.40, 36.09, 0), (17.18, 36.56, 0),
    (14.28, 37.13, 0), (10.19, 37.62, 0), (5.37, 37.91, 0), (0, 38.03, 0),
]
# The last canopy course ends inside the screened lift enclosure.
drum = [
    (10.60, -7., 2), (10.60, 20.20, 0), (13.40, 22.40, 2), (14.20, 27.40, 0),
    (15., 28.20, 1), (15., 28.58, 2), (15.28, 31.48, 1),
    (15.81, 31.48, 0), (15.81, 31.66, 1), (15.24, 31.74, 2),
    (15.58, 34.74, 1), (16.14, 34.74, 0), (16.14, 34.95, 1),
    (15.55, 35.06, 2), (15.98, 38.35, 1), (16.18, 38.47, 1),
    (17.33, 38.64, 0), (17.78, 38.83, 0), (17.90, 39.01, 0),
    (17.81, 39.21, 0), (17.42, 39.42, 0), (15.86, 39.66, 0),
    (10.1, 39.87, 0), (7.25, 39.89, 0),
]
lift = [
    (8.4, -7., 3), (8.4, 38.36, 4), (8.64, 38.60, 3),
    (8.87, 39.08, 3), (8.84, 39.47, 4), (8.54, 39.85, 0),
    (7.92, 40.11, 0), (5.15, 40.37, 0), (.015, 40.42, 0),
]

N = len(section) - 1
BAYS = 64
pts, faces, slots = [], [], []
for i in range(BAYS + 1):
    a = math.pi * (i / BAYS - .5)
    t = math.sin(a)
    breadth = .056 + .944 * math.cos(a)
    height = .18 + .82 * math.cos(a)**3
    for k in range(2*N):
        x, z, _ = section[min(k, 2*N-k)]
        pts.append((3.6 - 6.4*t*t + (1 if k <= N else -1)*x*breadth,
                    69*t, 32 + 1.73*t*t + (z-32)*height))
        if i:
            p = 2*N*(i-1)
            u, v = p+k, p+(k+1)%(2*N)
            faces.append((u, u+2*N, v+2*N, v))
            slots.append(section[min(k, 2*N-1-k)][2])
# Join every pair of half-rings across the ends, including keel and crown.
for i in (0, BAYS):
    base = i*2*N
    for k in range(N):
        # Partition each end horizontally to preserve the folded reveals.
        # The very first and last strips taper to a single point.
        cap = [base+j for j in (k, k+1, 2*N-k-1, (2*N-k)%(2*N))]
        if k == 0:
            cap.pop()
        elif k == N-1:
            cap.pop(2)
        faces.append(cap if i == 0 else cap[::-1])
        slots.append(0)
wing = mesh("01 | Double curvature span", pts, faces, slots)


def lathe(name, data, y):
    points, faces, slots = [], [], []
    for k in range(48):
        angle = math.pi*k/24
        for j, (r, h, slot) in enumerate(data):
            points.append((r*math.sin(angle), r*math.cos(angle), h))
            if j+1 < len(data):
                a, b = k*len(data)+j, ((k+1)%48)*len(data)+j
                faces.append((a, a+1, b+1, b))
                slots.append(slot)
    obj = mesh(name, points, faces, slots)
    obj.location = (-.38, y, 0)
    return obj


control = lathe("02 | Race control tower", drum, 54)
lantern = lathe("03 | Lantern tower", lift, -54)

# Recover the exact station transform from the evaluated surface. The game
# instantiates two mirrored shells from this one module, in the track frame.
lines = ["// Generated by Tools/Blender/Galleries.py. Metres, local track frame.",
         "namespace GalleryBake", "{",
         "    struct FSection { double Radius, Z; int32 Finish; };",
         "    struct FStation { double Y, Sweep, Rise, Width, Height; };"]
verts = wing.data.vertices
for name, obj, count in [("Wing", wing, N+1), ("Tower", control, len(drum)), ("Lantern", lantern, len(lift))]:
    lines.append(f"    constexpr FSection {name}[]={{")
    for j in range(count):
        v = obj.data.vertices[j+BAYS*N if obj == wing else j].co
        r = v.x-verts[BAYS*N].co.x if obj == wing else v.y
        slot = obj.data.polygons[j].material_index if j+1 < count else 0
        lines.append(f"        {{{r:.4f}, {v.z:.4f}, {slot}}},")
    lines.append("    };")
lines.append("    constexpr FStation Rings[]={")
for i in range(BAYS+1):
    ring = [v.co for v in verts[i*2*N:(i+1)*2*N]]
    sweep, y, keel = ring[0]
    height = (ring[N].z-keel)/(section[N][1]-section[0][1])
    rise = keel-section[0][1]*height
    width = (ring[18].x-sweep)/section[18][0]
    for j, vertex in enumerate(ring):
        x, z, _ = section[min(j, 2*N-j)]
        assert abs(vertex.x-(sweep+(1 if j <= N else -1)*width*x)) < .00001
        assert abs(vertex.z-(rise+height*z)) < .00001
        assert abs(y) > 19 or vertex.z > 26.39
    lines.append(f"        {{{y:.5f}, {sweep:.5f}, {rise:.6f}, {width:.7f}, {height:.7f}}},")
lines += ["    };", "}", ""]
out = "\n".join(lines)
if CHECK:
    assert BAKE.read_text(encoding="utf-8") == out, "Stale UE gallery profiles"
else:
    BAKE.write_text(out, encoding="utf-8", newline="\n")
    STUDIO.parent.mkdir(exist_ok=True, parents=True)
    # The floor bands and observation terrace give scale to the structural
    # model. UE's handrails and doors are generated separately at road level.
    lathe("04 | Observation deck", [(13.09, 22., 0), (15.24, 22.08, 1),
                                   (15.24, 22.43, 0), (13.42, 22.39, 0)], 54)
    lathe("05 | Screened plant", [(7.41, 39.58, 1), (7.41, 40.49, 0),
                                   (6.83, 40.71, 0), (.07, 40.71, 0)], 54)
    for h in (5, 11, 17, 23):
        lathe(f"Lantern band {h}", [(8.48, h, 4), (8.48, h+.34, 4)], -54)
    for h in (4, 8, 12, 16, 20):
        lathe(f"Control band {h}", [(10.66, h, 0), (10.66, h+.19, 0)], 54)
    scene.world = bpy.data.worlds.new("Skylight")
    scene.world.color = (.30, .42, .59)
    bpy.ops.object.light_add(type="SUN", rotation=(.3, -.84, -.45))
    bpy.context.object.data.energy = 3.0
    bpy.ops.object.camera_add(location=(-139., 16., 6.))
    scene.camera = bpy.context.object
    scene.camera.rotation_euler = (Vector((0., 0., 19.))-scene.camera.location).to_track_quat("-Z", "Y").to_euler()
    scene.camera.data.lens = 32
    for area in bpy.context.screen.areas:
        if area.type == "VIEW_3D":
            area.spaces.active.region_3d.view_perspective = "CAMERA"
            area.spaces.active.shading.color_type = "MATERIAL"
            area.spaces.active.overlay.show_overlays = False
    bpy.ops.wm.save_as_mainfile(filepath=str(STUDIO), compress=True)
print("PASS: gallery, tower and lantern profiles", len(wing.data.polygons), "span quads")
