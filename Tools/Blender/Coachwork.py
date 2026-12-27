"""Generate the editable coachwork or rebake it from the open .blend, no addons."""
import csv
import math
import sys
from pathlib import Path

import bpy
from mathutils.geometry import interpolate_bezier

ROOT = Path(__file__).resolve().parents[2]
OUT = ROOT / "Art/Cars"
OUT.mkdir(exist_ok=True, parents=True)
WORK = ROOT / ".local/v70"
CONF = {
    # axial centre & breadth, undercut depth and lift, shoulder and water slide
    'RB20': (1, 33., 10., .029, .014, .019, .017, .65),
    'W15': (44, 29., 13., .018, .009, .011, .014, .58),
    'SF24': (16, 36., 9., .025, .012, .014, .007, .71),
}
STRIPE = {
    # X, lower edge Z, dry-transfer width. Handles are editable in side elevation.
    'RB20': [(-.978,.378,.002),(-.78,.414,.014),(-.50,.463,.028),
             (-.16,.497,.032),(.072,.504,.024),(.28,.507,.008),(.368,.504,.001)],
    'W15': [(-1.037,.369,.006),(-.82,.406,.014),(-.56,.451,.022),
            (-.31,.487,.031),(-.068,.501,.023),(.115,.508,.016),(.362,.504,.006)],
    'SF24': [(-1.09,.389,.016),(-.93,.420,.024),(-.68,.457,.030),
             (-.33,.487,.034),(-.016,.497,.031),(.283,.493,.023),(.495,.489,.016)],
}
# Scene-linear enamel, keyline and flash. First three numbers are RGB,
# followed by the nominal roughness and metallic value for the game.
FINISH = {
    'RB20': [(.008,.019,.063,.41,.15),(1.,.536,.002,.28,.12),(.871,.012,.024,.31,.08)],
    'W15': [(.436,.535,.588,.24,.62),(.002,.633,.482,.28,.12),(.535,.008,.018,.31,.08)],
    'SF24': [(.655,.007,.011,.24,.15),(1.,.625,.028,.28,.12),(.937,.950,.935,.31,.08)],
}
NX, NY = 49, 80
CUTOFF = 10


def bell(x):
    return math.exp(-x*x)


def ramp(t):
    t = max(0., min(1., t))
    return t*t*(3.-2.*t)


def make_shell(name, coords, coll):
    _, centre, length, depth, lift, crest, channel, roll = CONF[name]
    m = bpy.data.meshes.new(name + " | sidepod carrier")
    # Reflect in Blender Y, keeping the driver-right surface nearest the camera.
    faces = []
    for i in range(NX-1):
        for j in range(NY):
            a, b = i*NY+j, i*NY+(j+1)%NY
            faces.append((a,b,b+NY,a+NY))
    m.from_pydata([(x,-y,z) for x,y,z in coords], [], faces)
    m.update()
    uv = m.uv_layers.new(name="Skin")
    # Seam on the unseen inboard surface. One continuous UV island per mould.
    for f in m.polygons:
        f.use_smooth = True
        for k, li in enumerate(f.loop_indices):
            i, j = divmod(m.loops[li].vertex_index, NY)
            t = (j+NY//4)%NY
            if t == 0 and k in (1,2):
                t = NY
            uv.data[li].uv = (i/(NX-1), t/NY)
    ob = bpy.data.objects.new(name + " | mould", m)
    coll.objects.link(ob)
    for label, values in zip(("Enamel","Keyline","Flash"),FINISH[name]):
        r,g,b,rough,metal=values
        mat=bpy.data.materials.new(name+" | "+label)
        mat.diffuse_color=(r,g,b,1.)
        if mat.node_tree is None:
            mat.use_nodes=True
        kernel=mat.node_tree.nodes.get('Principled BSDF')
        kernel.inputs['Base Color'].default_value=mat.diffuse_color
        kernel.inputs['Roughness'].default_value=rough
        kernel.inputs['Metallic'].default_value=metal
        kernel.inputs['Coat Weight'].default_value=.32
        kernel.inputs['Coat Roughness'].default_value=rough*.75
        m.materials.append(mat)
    ob.location.y=list(CONF).index(name)*2.35
    ob.shape_key_add(name="Section loft")
    bank = ob.shape_key_add(name="Outer shoulder")
    crown = ob.shape_key_add(name="Ramp and gully")
    duct = ob.shape_key_add(name="Floor undercut")
    lock = ob.vertex_groups.new(name="Retain flange and tail")
    for i in range(NX):
        fade = ramp((i-CUTOFF)/8.) * ramp((NX-1-i)/7.)
        lock.add(list(range(NY*i,NY*(i+1))), fade, 'REPLACE')
        for j in range(NY):
            k = i*NY+j
            t = j if j<60 else j-NY
            w = fade*bell((i-centre)/length)
            rim = w*bell((t-11.-(centre-i)*.29)/6.)
            bank.data[k].co.y -= crest*rim
            bank.data[k].co.z += crest*rim*.74
            crown.data[k].co.z -= channel*fade*bell((t-1.-.13*(i-28))/5.4)
            crown.data[k].co.y += .004*fade*bell((t-4.)/6.)
            throat = w*bell((t-29.-(i-30.)*.23)/7.1)
            duct.data[k].co.y += depth*throat
            duct.data[k].co.z += lift*throat
    for key in [bank,crown,duct]:
        key.value = 1.
    smooth = ob.modifiers.new("Fair transitions | constrained stations", 'SMOOTH')
    smooth.use_x = False
    smooth.iterations = 2
    smooth.factor = roll
    smooth.vertex_group = lock.name
    # Export only the authored half. Mirror is for inspection.
    mirror = ob.modifiers.new("Other bank | preview", 'MIRROR')
    mirror.use_axis = (False,True,False)
    mirror.use_mirror_merge = False


def make_curve(name, coll):
    profile = STRIPE[name]
    cu = bpy.data.curves.new(name + " | upper stripe", 'CURVE')
    cu.dimensions = '3D'
    cu.bevel_depth = .001
    spline = cu.splines.new('BEZIER')
    spline.bezier_points.add(len(profile)-1)
    for k,(x,z,width) in enumerate(profile):
        point = spline.bezier_points[k]
        point.co = (x,-.92,z)
        point.handle_left_type = point.handle_right_type = 'AUTO'
        point.radius = width*1000.
    ob = bpy.data.objects.new(name + " | transfer", cu)
    coll.objects.link(ob)
    ob.location.y=list(CONF).index(name)*2.35
    ob["radius_unit"] = "millimetres of stripe width, projected onto skin"


def bake(name, coords):
    mesh = bpy.data.objects[name+" | mould"]
    curve = bpy.data.objects[name+" | transfer"]
    ev = mesh.evaluated_get(bpy.context.evaluated_depsgraph_get()).data
    assert len(ev.vertices) == 2*NY*NX, "retain mould topology"
    data = []
    for k, (x,y,z) in enumerate(coords):
        v = ev.vertices[k].co
        if abs(v.x-x)>1e-6:
            raise ValueError("Locked axial station moved")
        dy, dz = round((-v.y-y)*100000), round((v.z-z)*100000)
        if max(abs(dy),abs(dz))>6000:
            raise ValueError("Body point left the 60 mm tooling envelope")
        if k//NY in (*range(CUTOFF+1),NX-1):
            assert (dy,dz)==(0,0), "fixed flange or root changed"
        else:
            data.append('{%d,%d}'%(dy,dz))
    # Evaluate projected transfer using the artist's real Bezier handles.
    b = curve.data.splines[0].bezier_points
    path = []
    for a,c in zip(b,b[1:]):
        for idx,v in enumerate(interpolate_bezier(a.co,a.handle_right,c.handle_left,c.co,7)):
            if idx==0 and path:
                continue
            width = (a.radius + (c.radius-a.radius)*idx/6.)*.001
            assert 0 < width < .06
            if path:
                assert v.x > path[-1][0], "folded transfer"
            path.append((v.x,v.z,width))
    assert len(path) == 37
    return data, path


def main():
    edit = "--rebake" in sys.argv
    if not edit:
        bpy.ops.wm.read_factory_settings(use_empty=True)
        bpy.context.preferences.filepaths.save_version = 0
    with (WORK/"cage.csv").open() as f:
        base = list(csv.reader(f))
    out = ["// Generated from Art/Cars/Coachwork.blend by Tools/Blender/Coachwork.py.",
           "// 10 micrometre outward/up displacements on stations 11..47. Stripe in metres.",
           "#pragma once", "namespace shsim::coachwork::studio {",
           "struct Offset {short y,z;};", "struct Stripe {double x,z,width;};"]
    for name, spec in CONF.items():
        coords = [tuple(map(float,p)) for n,*p in base if int(n)==spec[0]]
        assert len(coords)==NX*NY
        if not edit:
            coll = bpy.data.collections.new(name+" | tooling")
            bpy.context.scene.collection.children.link(coll)
            make_shell(name,coords,coll)
            make_curve(name,coll)
            bpy.context.view_layer.update()
        data,path = bake(name,coords)
        out.append("inline constexpr Offset "+name+"[] = {")
        for i in range(0,len(data),10):
            out.append("    "+",".join(data[i:i+10])+",")
        out.append("};")
        out.append("inline constexpr Stripe "+name+"Tape[] = {")
        out.extend("    {%.7f,%.7f,%.7f},"%p for p in path)
        out.append("};")
    out.append("struct Finish {float r,g,b,rough,metal;};")
    out.append("inline constexpr Finish Palette[][3] = {")
    for name in CONF:
        out.append("    { // "+name)
        slots=bpy.data.objects[name+" | mould"].data.materials
        if len(slots)!=3:
            raise ValueError("Three ordered material slots required")
        for mat in slots:
            bsdf=next(n for n in mat.node_tree.nodes if n.type=="BSDF_PRINCIPLED")
            values = (*bsdf.inputs['Base Color'].default_value[:3],
                      bsdf.inputs['Roughness'].default_value,bsdf.inputs['Metallic'].default_value)
            if any(not 0. <= x <= 1. for x in values):
                raise ValueError("PBR palette channels must be in [0,1]")
            out.append("        {"+",".join("%.6ff"%x for x in values)+"},")
        out.append("    },")
    out.append("};")
    out.append("} // namespace shsim::coachwork::studio")
    target=ROOT/"Source/Shanghai/Sim/StudioSurface.h"
    compiled=("\n".join(out)+"\n").encode()
    if "--check" in sys.argv:
        if target.read_bytes().replace(b"\r\n",b"\n") != compiled:
            raise ValueError("Coachwork.blend and StudioSurface.h are out of sync")
        print("Verified three carriers, transfer curves and PBR palettes",flush=True)
    else:
        target.write_bytes(compiled)
    if not edit:
        bpy.ops.wm.save_as_mainfile(filepath=str(OUT/"Coachwork.blend"),compress=True)


main()
