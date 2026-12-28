"""Blender 5.2, run from the repo root with -b -P Tools/Blender/CanopyStudy.py.
Rebuilds the study and reopens its mesh guides to bake the engine templates.
Pass -- --check for readback only or -- --bake to export edited guide points.
World units are metres. Ring radii are visual aids, not additional UE geometry.
"""
import bpy
import math
import pathlib
import sys
from mathutils import Vector

ROOT = pathlib.Path(__file__).resolve().parents[2]
FILE = ROOT/'Art/Habitat45/CanopyStudy.blend'
DATA = ROOT/'Source/Shanghai/Sim/CanopyFrames.inl'
SIN, COS = math.sin, math.cos
NAMES = ['Spire', 'Fork', 'Fan']
ANGLES = [-7, -4, 1, 5, 8, 3, -4, -7, -2, 1, -3]
# Scaffold azimuth, elbow splay and terminal envelope, bottom to top.
# The same number of forks covers different age, light and pruning habits.
HABIT = [
    [(.54,.55),(.58,.58),(.66,.60),(.68,.64),(.59,.69),(.52,.72),(.50,.73),(.46,.76),(.37,.79),(.28,.80),(.24,.81)],
    [(.54,.44),(.61,.47),(.66,.54),(.73,.56),(.72,.58),(.74,.63),(.68,.64),(.67,.71),(.58,.72),(.44,.77),(.39,.78)],
    [(.68,.45),(.73,.48),(.72,.47),(.76,.50),(.74,.53),(.71,.57),(.68,.59),(.64,.63),(.54,.65),(.48,.70),(.36,.73)]
]


def create():
    bpy.ops.wm.read_factory_settings(use_empty=True)
    bpy.context.preferences.filepaths.save_version = 0
    FILE.parent.mkdir(exist_ok=True)
    bark = bpy.data.materials.new("Sheltered bole")
    bark.diffuse_color = (.12,.073,.038,1.)
    for family,name in enumerate(NAMES):
        for variant in range(2):
            label = f'{name}_{variant}'
            col = bpy.data.collections.new(label)
            bpy.context.scene.collection.children.link(col)
            off = (family*9., variant*10., 0.)
            pts, edges = [], []
            def line(coords, radii):
                curve = bpy.data.curves.new(label,'CURVE')
                curve.dimensions = '3D'
                curve.bevel_depth = .2
                curve.bevel_resolution = 1
                stem = curve.splines.new('POLY')
                stem.points.add(len(coords)-1)
                for p,v,r in zip(stem.points,coords,radii):
                    p.co = (*v,1.)
                    p.radius = r
                curve.materials.append(bark)
                obj = bpy.data.objects.new(label+' | wood',curve)
                col.objects.link(obj)
                obj.location = off
                obj.hide_select = True
            line([(0.,0.,z) for z in (0.,.71,2.79,4.94,7.44)],[1.4,1.,.74,.52,.23])
            count=10+variant
            for i in range(count):
                t=(i+.61)/count
                s=(.251+.312*t)*10
                az=i*2.399963+math.radians(ANGLES[(i+variant*3)%11])
                r,z=HABIT[family][i if variant or i<9 else i+1]
                sign=1 if (variant+i)%2 else -1
                def branch(angle,reach,h):
                    return Vector((3.*reach*COS(az+angle),3.*reach*SIN(az+angle),10.*h))
                p = Vector((0.,0.,s))
                a = branch(sign*(.19+.07*SIN(i)),r*(.38+.085*COS(i+family)),s*.1+(z-.1*s)*(.53+.064*family))
                b = branch(-sign*.135,r,z)
                c = branch(sign*(.48+.155*family),r*(.77+.057*SIN(az)),min(.824,z+.04+.023*COS(i)))
                j=len(pts)
                pts.extend([p,a,b,c])
                edges.extend([(j,j+1),(j+1,j+2),(j+1,j+3)])
                line([p,a,b],[.49,.30,.084])
                line([a,c],[.24,.076])
            mesh=bpy.data.meshes.new(label)
            mesh.from_pydata(pts,edges,[])
            guide=bpy.data.objects.new(label+' | guide',mesh)
            col.objects.link(guide)
            guide.location=off
            guide.show_in_front=True
    bpy.ops.wm.save_as_mainfile(filepath=str(FILE),compress=True)


def export():
    bpy.ops.wm.open_mainfile(filepath=str(FILE),load_ui=False)
    out=['// Blender guide vertices, 10 m tall, 3 m radius. See Tools/Blender/CanopyStudy.py.',
         'inline constexpr TreeJoint scaffold[6][33]={']
    for family in NAMES:
        for variant in range(2):
            name=f'{family}_{variant}'
            mesh=bpy.data.objects[name+' | guide'].data
            assert len(mesh.vertices)==(10+variant)*4
            out.append('    { // '+name)
            for i in range(10+variant):
                root,*tips=[mesh.vertices[i*4+k].co for k in range(4)]
                assert all(.001 < v.z-root.z and v.z<8.3 and v.xy.length < 2.31 for v in tips)
                row=['{%.6f,%.6f,%.6f}'%(v.x/3,v.y/3,v.z/10) for v in tips]
                out.append('        '+','.join(row)+',')
            out.append('    },')
    out.append('};')
    return '\n'.join(out)+'\n'

if '--bake' not in sys.argv and '--check' not in sys.argv:
    create()
result = export()
if '--check' in sys.argv:
    assert result==DATA.read_text(encoding='utf-8')
else:
    DATA.write_text(result,encoding='utf-8',newline='\n')
print('PASS 6 crown scaffolds, 63 forks and 126 branch tips')
