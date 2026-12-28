"""Bake diffuse visibility and one-bounce tint for Shanghai. Blender 5.2.
Run in background with --factory-startup --disable-autoexec --python-exit-code 1.
Local metres X along the straight, Y left in Blender, Y right in the output.
Estimates from project geometry, not field measurements or a radiometric scan.
"""
from pathlib import Path
from math import sqrt, sin, cos, pi
import sys
import bpy
from mathutils import Vector
from mathutils.bvhtree import BVHTree

root = Path(__file__).resolve().parents[2]
output = root/'Source/Shanghai/Sim/AntingSkyData.inl'
bpy.ops.wm.read_factory_settings(use_empty=True)
vertices, faces, reflect = [], [], []
crowns = []

def add(points, polys, tint):
    base=len(vertices)
    vertices.extend(points)
    faces.extend(tuple(base+i for i in poly) for poly in polys)
    reflect.extend([tint]*len(polys))

def box(x0,x1,y0,y1,z0,z1,colour):
    add([(x,-y,z) for z in (z0,z1) for y in (y0,y1) for x in (x0,x1)],
        [(0,1,3,2),(4,5,7,6),(0,1,5,4),(1,3,7,5),(3,2,6,7),(2,0,4,6)],colour)

def load(folder,scene):
    with bpy.data.libraries.load(str(root/'Art'/folder/(scene+'.blend'))) as (src,dest):
        dest.objects=sorted(src.objects)
    for ob in dest.objects:
        if not ob or ob.type!='MESH': continue
        mesh=ob.data
        transformed=[ob.matrix_world @ v.co for v in mesh.vertices]
        radius=mesh.attributes.get('crown_radius')
        if radius:
            crowns.extend((p,attr.value) for p,attr in zip(transformed,radius.data))
            continue
        if not transformed or not mesh.polygons:continue
        if scene=='StraightArchitecture':
            # This Blender file is a module centred at s=0. Retain local
            # facade and overhang detail. Broad envelopes below span all bays.
            if any(abs(p.x)>55 or abs(p.y)>75 for p in transformed): continue
        add(transformed,[p.vertices[:] for p in mesh.polygons],
            .38 if scene=='StraightArchitecture' else .21)

load('World90','Anting')
load('World100','StraightArchitecture')
# Estimate massing outside the detailed sample. Omit smooth terrain to
# prevent the raw, pre-grading DSM from blocking the trimmed track.
box(-205,195,-49,-44,-1,26,.29)
box(-205,195,-49,-13,26.1,26.6,.43)
box(-205,195,20.1,32.5,.1,8.32,.27)
box(-205,195,17.8,32.2,12.05,12.45,.42)
box(-205,195,21.1,30.3,12.45,15.1,.19)
for row in range(20):
    y=-16.6-row*1.46
    box(-205,195,y-1.46,y,-.4,1.1+row*.68,.25)
# Porous tree crowns. A ray meeting a leafy mass retains some skylight.
for p,r in crowns:
    x,y,z=p
    if abs(x)<260 and -80 < -y < 210:continue
    ring=[(x+r*cos(k*pi/4),y+r*sin(k*pi/4),z+2.04*r) for k in range(8)]
    add(ring+[(x,y,z+3.07*r),(x,y,z+1.08*r)],
        [(k,(k+1)%8,tip) for k in range(8) for tip in (8,9)],-.13)
assert len(crowns)>100
scene=BVHTree.FromPolygons(vertices,faces,all_triangles=False)
def bake(label,x0,y0,step,nx,ny,z,n):
    # Cosine weighted hemisphere. No lights, sun or exposure baked into
    # the data, so a cloudy morning and a bright afternoon share the field.
    dirs=[]
    for i in range(n):
        r=sqrt((i+.5)/n)
        dirs.append(Vector((r*cos(2.39996323*i),r*sin(2.39996323*i),sqrt(1-r*r))))
    rows=[]; covered=0; peak=0
    for j in range(ny):
        row=[]
        for i in range(nx):
            p=Vector((x0+i*step,-(y0+j*step),z))
            shade=bounce=0.
            for v in dirs:
                hit,normal,idx,d=scene.ray_cast(p,v,58.)
                if not hit:continue
                albedo=reflect[idx]
                w=(1.-d/58.)*(.66 if albedo<0. else 1.)
                shade+=w
                bounce+=w*abs(albedo)*(.32+.68*abs(v.dot(normal)))
            a=min(15,round(15*shade/n))
            b=min(15,round(46*bounce/n))
            row.append('%x%x'%(a,b))
            covered+=a>0
            peak=max(peak,a)
        rows.append('    "'+''.join(row)+'",')
    print(label,'grid',nx,ny,'occluded',covered,'peak',peak)
    assert 0<covered and 5<=peak<=15
    return ['inline constexpr const char* '+label+'[]={']+rows+['};']

if not globals().get('RECEIVERS_ONLY',False):
    lines=['// Baked with Tools/Blender/AntingSky.py. CC BY-SA 4.0, see Content/Survey/Attribution.txt.',
           '// Pairs of hex digits encode sky obscurance and reflected energy.']
    lines+=bake('park',-624,-496,4,313,273,2.25,32)
    lines+=bake('stand',-208,-26,1,417,16,3.72,56)
    lines+=bake('pit',-208,14,1,417,10,9.92,56)
    data='\n'.join(lines)+'\n'
    if '--check' in sys.argv:
        assert output.read_text(encoding='ascii')==data
    else:
        output.write_bytes(data.encode('ascii'))
    print('Anting sky',len(faces),'polygons,',len(crowns),'tree centres')
