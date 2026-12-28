"""Blender 5.2: edit and bake three dry front wing sets in car-local metres.

In background run this file with -- --generate to build the editable scene.
The default reads the saved file and exports it; -- --check compares the bake.
Only the positive vehicle-Y half is stored. Use edit mode on a blade (keep
its leading and trailing vertex loops, order and materials). The display
mirror and lateral separation between the cars are not baked.
"""
from pathlib import Path
import sys
from math import exp, sin, pi, sqrt
import re

import bpy
from mathutils import Vector

ROOT = Path(__file__).resolve().parents[2]
STUDIO = ROOT / 'Art/Cars/FrontWing.blend'
SIM = ROOT / 'Source/Shanghai/Sim'
OUTPUT = SIM / 'WingSkinData.inl'
ARGS = sys.argv[sys.argv.index('--') + 1:] if '--' in sys.argv else []
CARS = ('RB20', 'W15', 'SF24')
SPAN = 40
# Strong clustering at the rounded stagnation edge. The narrow cut at the
# back is capped separately at runtime for a hard normal break on both skins.
T = (0., .0025, .009, .022, .042, .075, .132, .21, .312, .442, .58, .715, .84, .938, 1.)
LAST = len(T)-1
COUNT = 2*LAST+1
ROLES = ('Carbon', 'Body', 'Key', 'Flash')
MATERIALS = (
    ((.008, .019, .063), (1., .536, .002), (.871, .012, .024)),
    ((.436, .535, .588), (.002, .633, .482), (.535, .008, .018)),
    ((.655, .007, .011), (1., .625, .028), (.937, .95, .935)))
# The existing endplates, tyre envelope and nose pickups are hard points.
PROFILES = [tuple(map(float, m.split(','))) for m in re.findall(
    r'\{4,([.0-9,]+)\}, \{\.', (SIM/'BodyProfiles.h').read_text('utf-8'))]
assert len(PROFILES) == 3


def smooth(u):
    u = min(1., max(0., u))
    return u*u*(3.-2.*u)


def ends(team, blade, u):
    sweep, rise, spacing, step, chord, sag = PROFILES[team]
    # Ease to zero slope at the central joint. The tip profile remains
    # seated in the chassis builder's original narrow flange.
    wave = sin(pi*u)*smooth(u/.125)
    fair = u*u
    x = 2.748-sweep*fair-blade*spacing-.016*wave+.010*blade*fair*fair
    z = .076+blade*step+rise*(1.5*fair-.5*fair*fair)-sag*wave+blade*(.019*wave-.007*fair*fair)
    # A pair of spanwise valleys: inboard spoon and outer unloading. Move
    # the complete cascade at the same time to keep the slot throats open.
    def bell(c,w):
        return exp(-((u-c)/w)**2)
    gate = smooth(u/.22)*smooth((1.-u)/.17)
    z += gate*((.019,.011,.014)[team]*bell(.39,.16)
               -(.016,.010,.013)[team]*bell(.835,.105)+.002*blade*bell(.32,.13))
    x += gate*((.038,.015,.026)[team]*bell(.35,.22)
               -(.026,.014,.011)[team]*bell(.82,.19))
    cut = 1.
    if blade == 3:
        cut -= (.11,.78,.19)[team]*(1.-smooth((u-.10)/.20))
        cut -= (.53,.31,.16)[team]*wave*bell(.76,.13)
    return x,z,chord*cut,.84*step*cut


def surface(team,blade,i,j):
    u = i/SPAN
    upper = j <= LAST
    t = T[j if upper else COUNT-j]
    x,z,chord,climb = ends(team,blade,u)
    x -= t*chord
    # Inverted camber line and continuously rounded leading edge. Sections
    # are deepest inboard and progressively flatter ahead of each wheel.
    depth = (.106,.086,.080,.071)[blade]*(1.+(.10,.04,.08)[team]*sin(pi*u))
    half = 5.*depth*chord*(.2969*sqrt(t)-.126*t-.3516*t*t+.2843*t**3-.1036*t**4)
    camber = (.098,.086,.088,.065)[blade]*(1.-.29*u*u)
    camber *= (1.+.14*sin(pi*u)**2)*(1.16-.32*t)
    z += t*climb-camber*chord*4.*t*(1.-t)
    z += (1 if upper else -1)*(half+.00053*t*t)
    y = .972*u
    if i == SPAN:
        root = ends(team,3,1.)[0]-PROFILES[team][4]+.035
        tip = ends(team,0,1.)[0]
        if x < 2.418:
            y = .969+.003*max(0.,(x-root)/(2.418-root))
        elif x < 2.548:
            y = .972-.005*(x-2.418)/.130
        else:
            y = .967-.013*(x-2.548)/(tip-2.548)
        y -= .001
    return x,-y,z


def finish(team,blade,i,j):
    if j >= LAST:
        return 0
    if blade == 0 and j <= 5:
        return 3 if team == 0 else 2
    if blade == 3:
        if j <= 4:
            return 3 if team == 0 else 2
        if j == 5 and team == 0:
            return 2
        return 1
    if blade == 2 and j >= LAST-1 and 11 <= i < 30:
        return 2
    return 0


def create():
    bpy.ops.wm.read_factory_settings(use_empty=True)
    bpy.context.preferences.filepaths.save_version = 0
    scene = bpy.context.scene
    scene.unit_settings.system = 'METRIC'
    for team,name in enumerate(CARS):
        collection = bpy.data.collections.new(name)
        scene.collection.children.link(collection)
        paints = []
        for k,colour in enumerate(((.018,.021,.025),*MATERIALS[team])):
            mat = bpy.data.materials.new(name+' '+ROLES[k])
            mat.use_nodes = True
            shader = mat.node_tree.nodes.get('Principled BSDF')
            mat.diffuse_color = (*colour,1.)
            shader.inputs['Base Color'].default_value = (*colour,1.)
            shader.inputs['Roughness'].default_value = (.38,.35,.27,.30)[k]
            shader.inputs['Coat Weight'].default_value = (.38,.45,.65,.58)[k]
            shader.inputs['Coat Roughness'].default_value = (.26,.298,.212,.222)[k]
            paints.append(mat)
        for b in range(4):
            verts = [surface(team,b,i,j) for i in range(SPAN+1) for j in range(COUNT)]
            faces,slots = [],[]
            for i in range(SPAN):
                for j in range(COUNT):
                    if j==LAST:
                        continue
                    p=i*COUNT+j
                    q=i*COUNT+(j+1)%COUNT
                    faces.append((p,q,q+COUNT,p+COUNT))
                    slots.append(finish(team,b,i,j))
            mesh=bpy.data.meshes.new(name+' pressure skin '+str(b))
            mesh.from_pydata(verts,[],faces)
            for m in paints:
                mesh.materials.append(m)
            for f,s in zip(mesh.polygons,slots):
                f.use_smooth=True
                f.material_index=s
            uv = mesh.uv_layers.new(name='Wing metres')
            for l in mesh.loops:
                i,j = divmod(l.vertex_index,COUNT)
                end = j if j<=LAST else COUNT-j
                sign = 1 if j<=LAST else -1
                a = i*COUNT
                def at(k):
                    return Vector(verts[a+(sign*k)%COUNT])
                d = sum((at(k)-at(k-1)).length for k in range(1,end+1))
                uv.data[l.index].uv = (.972*i/SPAN,sign*d)
            mesh.update()
            obj = bpy.data.objects.new(name+'.wing.'+str(b),mesh)
            collection.objects.link(obj)
            obj.location.y = 2.25*(1-team)
            mirror=obj.modifiers.new('Opposite blade','MIRROR')
            mirror.use_axis=(False,True,False)
            mirror.merge_threshold=.00001
    bpy.ops.wm.save_as_mainfile(filepath=str(STUDIO), compress=True)


def bake():
    bpy.ops.wm.open_mainfile(filepath=str(STUDIO),load_ui=False,use_scripts=False)
    data=['// Generated by Tools/Blender/FrontWing.py from Art/Cars/FrontWing.blend.',
          '// Local shell vertices, signed unit normals and material per leading quad.',
          'inline constexpr Node skins[3][4][rows][around] = {']
    for team,name in enumerate(CARS):
        data.append('    { // '+name)
        for b in range(4):
            mesh=bpy.data.objects[name+'.wing.'+str(b)].data
            assert len(mesh.vertices)==COUNT*(SPAN+1)
            assert len(mesh.polygons)==SPAN*(COUNT-1)
            table={}
            for face in mesh.polygons:
                p=face.vertices[0]
                i,j=divmod(p,COUNT)
                q=i*COUNT+(j+1)%COUNT
                assert list(face.vertices)==[p,q,q+COUNT,p+COUNT] and j!=LAST
                assert 0<=face.material_index<len(ROLES)
                table[p]=face.material_index
            data.append('        {')
            for i in range(SPAN+1):
                data.append('            {')
                for j in range(COUNT):
                    p=i*COUNT+j
                    vertex=mesh.vertices[p]
                    x,y,z=vertex.co
                    normal=vertex.normal.copy()
                    if i==0:
                        normal.y=0
                        normal.normalize()
                    assert .999 < normal.length < 1.001
                    coords=(round((x-2.5)*50000),round((-y-.5)*50000),round(z*50000))
                    assert max(map(abs,coords)) < 32767
                    vector=(round(normal.x*32767),round(-normal.y*32767),round(normal.z*32767))
                    data.append('                {'+','.join(map(str,(*coords,*vector,table.get(p,0))))+'},')
                data.append('            },')
            data.append('        },')
        data.append('    },')
        print('WING',name,'vertices',4*(SPAN+1)*COUNT,'panels',4*SPAN*(COUNT-1))
    data.append('};')
    text='\n'.join(data)+'\n'
    if '--check' in ARGS:
        assert OUTPUT.read_text('utf-8') == text, 'Rebake front wing header'
    else:
        OUTPUT.write_text(text,encoding='utf-8',newline='\n')
    print('PASS three front wings, smooth normals and material slots')


if '--generate' in ARGS:
    create()
bake()
