"""Create portable, material-separated Blender assemblies from the game mesh."""
from pathlib import Path
import math
import sys

import bpy
import numpy as np
from mathutils import Vector

ROOT = Path(__file__).resolve().parents[2]
WORK, OUT = ROOT / ".local/v70", ROOT / "Art/Cars"
SLOTS = {
    "Body": ["Enamel","Twill","Stripe","Alloy","Aperture","Helmet","Visor","Halo",
             "Mirror","Flash","Plate","Lamp","Print","Helmet print","Beading",
             "Pad","Belt","Release","Halo stripe","Halo print"],
    "Wheel": ["Slick","Forging","Hub","Compound","Crown","Pickup","Gravel"],
    "Caliper": ["Backing","Casting","Retainer"],
    "Rotor": ["Brake disc","Bell","Drilling"],
    "DRS": ["Enamel","Twill","Stripe","Print"],
    "Blade": ["Carbon","Stripe"],
    "Linkage": ["Carbon"],
    "Actuator": ["Hydraulics"],
}


PANEL_UV = "Panel metres"


def surface(label, rgb, layer, rough, metal, tyre, panel=False):
    mat = bpy.data.materials.new(label)
    mat.diffuse_color = (*rgb,1.)
    if mat.node_tree is None:
        mat.use_nodes = True
    graph = mat.node_tree
    nodes, link = graph.nodes, graph.links.new
    p = nodes.get('Principled BSDF')
    p.inputs['Base Color'].default_value = (*rgb,1.)
    p.inputs['Metallic'].default_value = metal
    p.inputs['Roughness'].default_value = rough
    enamel = label in {"Enamel","Flash","Stripe","Helmet","Print","Visor","Plate","Halo stripe","Halo print"}
    carbon = label in {"Twill", "Halo", "Carbon"}
    if enamel or carbon:
        p.inputs['Coat Weight'].default_value = .32 if enamel else .18
        p.inputs['Coat Roughness'].default_value = rough*.75
        p.inputs['Coat IOR'].default_value = 1.49
    if label == "Lamp":
        p.inputs['Emission Color'].default_value = (*rgb,1)
        p.inputs['Emission Strength'].default_value = 2.
    if metal>.4 or carbon:
        p.inputs['Anisotropic'].default_value = .27
    if tyre:
        p.inputs['Specular IOR Level'].default_value = .20
    if not (tyre or carbon or enamel or metal>.4):
        return mat
    def node(kind, x, y):
        t = nodes.new("ShaderNode"+kind)
        t.location = x,y
        return t
    if panel:
        tex = node("UVMap",-1120,0)
        tex.uv_map = PANEL_UV
        coordinates = tex.outputs["UV"]
    else:
        coordinates = node("TexCoord",-1120,0).outputs["Object"]
    noise = node("TexNoise",-730,210)
    noise.inputs['Scale'].default_value = 355 if tyre else 970
    noise.inputs['Detail'].default_value = 2.
    link(coordinates,noise.inputs["Vector"])
    remap = node("MapRange",-440,215)
    amp = .165 if tyre else .055
    remap.inputs['To Min'].default_value = max(.1,rough-amp)
    remap.inputs['To Max'].default_value = min(.95,rough+amp)
    link(noise.outputs['Fac'],remap.inputs[0])
    link(remap.outputs['Result'],p.inputs['Roughness'])
    bump = node("Bump",-220,-110)
    bump.inputs['Strength'].default_value = .32 if tyre else .13
    bump.inputs['Distance'].default_value = .00027 if tyre else .00007
    if carbon:
        # Crossed tow relief oriented to the casting. Both axes use metres.
        mat["weave_pitch_mm"] = 2.7
        uv = node("VectorRotate",-930,-180)
        uv.inputs["Angle"].default_value = math.pi*.25
        link(coordinates,uv.inputs["Vector"])
        weave = node("TexChecker",-700,-180)
        weave.inputs['Scale'].default_value = 1/.0027
        link(uv.outputs["Vector"],weave.inputs["Vector"])
        link(weave.outputs["Fac"],bump.inputs["Height"])
    else:
        link(noise.outputs["Fac"],bump.inputs["Height"])
    link(bump.outputs["Normal"],p.inputs["Normal"])
    return mat


def read_charts(name):
    path = WORK / (name + ".paneluv")
    if not path.is_file():
        return {}  # v14 recordings contain only the inspection UV.
    charts = {}
    dtype = np.dtype([("first","<i4"),("uv","<f4",(4,2))])
    with path.open("rb") as f:
        if f.readline().decode().split() != ["ShanghaiPanel1",name]:
            raise ValueError("Wrong panel map for " + name)
        while line := f.readline():
            part, slot, vertices, indices, count = line.decode().split()
            key = (part,int(slot))
            n,ni,k = int(vertices),int(indices),int(count)
            if key in charts or not 0<k<=n//4:
                raise ValueError("Invalid panel section " + line.decode())
            data = np.frombuffer(f.read(k*dtype.itemsize),dtype)
            first = data["first"]
            if (len(data)!=k or first.min()<0 or first.max()>n-4
                    or (np.diff(first)<4).any() or not np.isfinite(data["uv"]).all()):
                raise ValueError("Invalid panel corners on " + name)
            charts[key] = (n,ni,data)
    return charts


def assemble(name):
    coll = bpy.data.collections.new(name + " | game assembly")
    bpy.context.scene.collection.children.link(coll)
    finish = {}
    charts = read_charts(name)
    total = 0
    with (WORK/(name+".mesh")).open("rb") as f:
        while line := f.readline():
            part, slot, *attrib = line.split()
            part, i = part.decode(),int(slot)
            kind = part.rstrip('0123456789')
            label = SLOTS[kind][i] if i<len(SLOTS[kind]) else "Mirror"
            r,g,b,layer,rough,metal,tyre,n,nix = map(float,attrib)
            n,nix = int(n),int(nix)
            chart = charts.pop((part,i), None)
            key = (label,r,g,b,layer,rough,metal,tyre,chart is not None)
            if key not in finish:
                finish[key] = surface(label,(r,g,b),layer,rough,metal,tyre,chart is not None)
            def read(dt,k):
                return np.frombuffer(f.read(k*12),dt).reshape(k,3)
            pos = read("<f4",n)
            norm = read("<f4",n)
            tris = read("<i4",nix//3)
            assert tris.max()<n and tris.min()>=0
            assert np.isfinite(pos).all() and np.isfinite(norm).all()
            if chart is not None:
                if chart[:2] != (n,nix):
                    raise ValueError("Mismatched panel topology on " + part)
                # Unmapped details share UE's fallback projection. Revert
                # Blender's Y reflection for this calculation only.
                metres = np.column_stack((pos[:,0]+.57*pos[:,2],-pos[:,1]+.71*pos[:,2]))
                data = chart[2]
                metres[data["first"][:,None]+np.arange(4)] = data["uv"]
                corner_uv = np.ascontiguousarray(metres[tris.ravel()],dtype=np.float32)
            # Keep coincident hard edges split. Avoid Blender's importer
            # retriangulating the clipped ink differently from the game.
            vertices, idx, inverse = np.unique(np.column_stack((pos,norm)),axis=0,
                                               return_index=True,return_inverse=True)
            tris = inverse.ravel()[tris]
            m = bpy.data.meshes.new(part+" | "+label)
            m.from_pydata(vertices[:,:3].tolist(),[],tris.tolist())
            m.update()
            m.polygons.foreach_set("use_smooth",np.ones(len(m.polygons),np.bool_))
            m.normals_split_custom_set_from_vertices(norm[idx].tolist())
            # Planar inspection UV in vehicle metres. The artist's
            # continuous mould island lives in Coachwork.blend.
            proj = m.uv_layers.new(name="Side elevation")
            xy = vertices[tris.ravel()][:,[0,2]]
            xy[:,0] = .5+xy[:,0]/6.
            xy[:,1] = .38+xy[:,1]/6.
            proj.data.foreach_set("uv",np.ascontiguousarray(xy).ravel())
            if chart is not None:
                panel = m.uv_layers.new(name=PANEL_UV)
                panel.data.foreach_set("uv",corner_uv.ravel())
                m["mapped_quads"] = len(data)
            m.materials.append(finish[key])
            obj = bpy.data.objects.new(m.name,m)
            coll.objects.link(obj)
            total += len(tris)
    if charts:
        raise ValueError("Panel data without matching vehicle sections")
    print(name,"triangles",total,flush=True)


def point(ob, p):
    ob.rotation_euler=(Vector(p)-ob.location).to_track_quat('-Z','Y').to_euler()


def stage(name, quick):
    scene = bpy.context.scene
    scene.render.engine = 'CYCLES'
    scene.render.threads_mode = 'FIXED'
    scene.render.threads = 3
    scene.cycles.samples = 2 if quick else 8
    scene.cycles.use_denoising = True
    scene.cycles.max_bounces = 3
    scene.cycles.diffuse_bounces = 1
    scene.cycles.glossy_bounces = 2
    scene.render.resolution_x = 960 if quick else 1600
    scene.render.resolution_y = 528 if quick else 880
    scene.render.resolution_percentage = 100
    scene.render.image_settings.file_format = 'PNG'
    scene.render.image_settings.color_mode = 'RGB'
    scene.world = bpy.data.worlds.new("Softbox")
    scene.world.color = (.22,.24,.28)
    scene.view_settings.view_transform = 'AgX'
    scene.view_settings.look = 'AgX - Medium High Contrast'
    bpy.ops.mesh.primitive_plane_add(size=200,location=(0,0,0))
    plate = bpy.context.object
    plate.name = "Cyclorama"
    plate.data.materials.append(surface("Basalt",(.052,.059,.071),0,.41,.08,False))
    def box(label,location,target,watts,w,h,tint):
        bpy.ops.object.light_add(type='AREA',location=location)
        ob = bpy.context.object
        ob.name = label
        l = ob.data
        l.energy, l.color, l.shape, l.size, l.size_y = watts,tint,'RECTANGLE',w,h
        point(ob,target)
    box("Ceiling",(-.6,-1.,5.),(0,0,0),510,6,.91,(1.,.98,.95))
    box("Long kicker",(-1,3.,2.45),(0,0,.4),580,5,.43,(.70,.84,1.))
    box("Door",(.25,-3.9,1.9),(0,0,.36),320,5.,1.3,(.88,.94,1.))
    box("Nose",(4,.28,3.),(1.,0,.15),360,2.,2.,(1.,.86,.73))
    bpy.ops.object.camera_add(location=(5.1,-8.6,3.05))
    camera = bpy.context.object
    scene.camera = camera
    camera.data.lens = 59
    camera.name = "Front three-quarter"
    point(camera,(.16,0,.38))
    if "--cockpit" in sys.argv:
        camera.location = (.40,-2.5,1.53)
        point(camera,(-.44,0,.767))
        camera.data.lens = 85
    if "--flank" in sys.argv:
        camera.location = (-.21,-3.20,1.19)
        point(camera,(-.40,0,.467))
        camera.data.lens = 50
    if "--wing" in sys.argv:
        camera.location = (4.76,-3.82,1.64)
        point(camera,(1.64,0,.34))
        camera.data.lens = 56
    scene.render.filepath = "//"+name+".png"
    if not quick and not any(x in sys.argv for x in ("--cockpit","--flank","--wing")):
        bpy.ops.wm.save_as_mainfile(filepath=str(OUT/(name+".blend")),compress=True)
    suffix = next(("-"+view for view in ("Cockpit","Flank","Wing") if "--"+view.lower() in sys.argv),"")
    scene.render.filepath = str((WORK if quick else OUT)/(name+suffix+".png"))
    bpy.ops.render.render(write_still=True)


for model in sys.argv[sys.argv.index("--")+1:]:
    if model.startswith("-"):
        continue
    bpy.ops.wm.read_factory_settings(use_empty=True)
    bpy.context.preferences.filepaths.save_version = 0
    assemble(model)
    stage(model, "--quick" in sys.argv)
