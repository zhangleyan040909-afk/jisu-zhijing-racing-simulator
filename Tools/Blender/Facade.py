"""Bake folded cladding and its indirect lighting for the Shanghai start straight.

blender -b -t 2 --factory-startup --disable-autoexec --python-exit-code 1 \
    -P Tools/Blender/Facade.py [-- --check]

The 13 m module and steelwork use the same datums as StraightArchitecture.
Secondary profiles and finish reflectances are visual approximations. The
art source is editable and local, no external textures or scene links.
"""
from math import pi, sin, cos, sqrt
from pathlib import Path
import sys

import bpy
from mathutils import Vector
from mathutils.bvhtree import BVHTree

ROOT = Path(__file__).resolve().parents[2]
SOURCE = ROOT/'Art/World100/StraightArchitecture.blend'
TARGET = ROOT/'Art/World100/Facade.blend'
DATA = ROOT/'Source/Shanghai/Private/ShanghaiFacadeBake.inl'
VERIFY = '--check' in sys.argv
bpy.ops.wm.open_mainfile(filepath=str(SOURCE))
scene = bpy.context.scene
al, dark, white, glass, paint, amber = range(6)
palette = list(scene.objects['PitTerrace'].data.materials)
assert len(palette) == 6
X,Y,Z = [Vector(v) for v in ((1,0,0),(0,1,0),(0,0,1))]

# Build in track metres, reflecting the lateral axis once on export to Blender.
def point(u,d,h):
    return Vector((u,d,h))


verts, faces, slots = {}, [], []


def panel(material, a,b,c,d, n):
    if (d-a).cross(b-a).dot(n)<0:
        b,d=d,b
    def index(v):
        k = (round(v.x,3), round(-v.y,3), round(v.z,3))
        return verts.setdefault(k,len(verts))
    ids = tuple(index(v) for v in (a,b,c,d))
    assert len(set(ids)) == 4
    faces.append(ids)
    slots.append(material)


def plate(material, c, h, w, n):
    panel(material,c-h-w,c+h-w,c+h+w,c-h+w,n)


def strip(profile, x0=-6.486, x1=6.486):
    for (y,z,m),(d,h,_) in zip(profile,profile[1:]):
        panel(m,point(x0,y,z),point(x1,y,z),point(x1,d,h),point(x0,d,h),Y*(h-z)+Z*(y-d))


def member(m, foot, head, u, v):
    for side in (-1.,1.):
        for a,b in ((u,v),(v,u)):
            plate(m,(foot+head)*.5+a*side,(head-foot)*.5,b,a*side)


def finish(name):
    data=bpy.data.meshes.new(name)
    data.from_pydata(list(verts),[],faces)
    for mat in palette:
        data.materials.append(mat)
    data.polygons.foreach_set('material_index',slots)
    assert not data.validate()
    data.update()
    ob=bpy.data.objects.new(name,data)
    scene.collection.objects.link(ob)
    ob['Section']='Independent replacement profile in metres, not a field survey'
    for face in data.polygons:
        a,b,c,d=(data.vertices[i].co for i in face.vertices)
        assert (b-a).cross(c-a).dot((c-a).cross(d-a))>1.e-12
    print(name,len(verts),'indexed nodes,',len(faces),'quads')
    faces.clear()
    verts.clear()
    slots.clear()
    return ob


# A roll-formed fairing wraps the inclined timing-room sill. Open dark
# drain below the rain bead, inverted twin channels under the projection.
strip([(19.53,6.529,al),(18.167,6.532,white),(17.975,6.552,al),
       (17.847,6.538,al),(17.788,6.511,al),(17.754,6.473,dark),
       (17.753,6.413,al),(17.775,6.378,al),(17.848,6.347,dark),
       (17.963,6.335,dark),(17.985,6.397,white),(18.137,6.397,al),
       (18.181,6.357,al),(18.659,6.362,dark),(18.714,6.411,dark),
       (19.179,6.411,al),(19.194,6.354,al),(19.598,6.36,None)])
# Pointed ribs pick up the existing five dark diagonal stays below the sill.
for k in range(-4,5):
    u=1.398*k
    a,b=point(u,18.058,6.305),point(u,19.524,6.261)
    half=X*(.069 if k%2==0 else .043)
    top=Z*.153+Y*.056
    panel(white,a-half,a+half,b+half,b-half,-Z)
    for s in (-1.,1.):
        panel(al,a+half*s,b+half*s,b+half*s+top,a+half*s+top,X*s)
    if k<4:
        plate(white,point(u+.699,18.953,6.405),X*.584,Y*.136,-Z)
# Tubular guard rail on tapered stanchions. The midrail and skirt catch a
# separate sky lobe. All posts terminate at the structural balcony datum.
for u in (-5.7,-2.85,0.,2.85,5.7):
    base=point(u,18.823,8.388)
    tip=point(u,18.689,9.318)
    member(al,base,tip,X*.032,Y*.041)
    plate(dark,base-Y*.067+Z*.053,X*.092,Z*.055,-Y)
for z,r,n in ((9.348,.056,8),(8.856,.034,5)):
    pts=[(18.656+r*cos(2*pi*i/n),z+r*sin(2*pi*i/n),al) for i in range(n+1)]
    strip(pts)
strip([(18.865,8.521,al),(18.548,8.509,al),(18.488,8.465,dark),
       (18.49,8.419,None)])
# Return folds on the team accent band under commentary level. Paint is
# assigned per bay by the game. Both bands replace generic beam boxes.
strip([(17.984,12.508,al),(17.702,12.509,paint),(17.624,12.464,paint),
       (17.624,12.334,paint),(17.662,12.301,dark),(17.758,12.301,dark),
       (17.758,12.255,al),(17.668,12.203,al),(17.678,12.162,dark),
       (17.731,12.113,None)])
# Slender drip lip below the lower timing window.
strip([(18.125,7.178,white),(17.968,7.178,al),(17.939,7.133,al),
       (17.963,7.105,dark),(18.125,7.105,None)])
visor=finish('PitVisor')

# Recessed projectors on the suspended lower chord of the grandstand.
# Primary optics are eight-sided, with a shadow gap, satin bezel, and a
# decentered porcelain core behind the inclined bezel. No emissive cheat.
c=point(0,-14.522,23.767)
n=(Y-Z*.52).normalized()
v=(Z+Y*.52).normalized()
plate(dark,c-n*.302,X*1.28,v*.32,-n)
for s in (-1,1):
    plate(dark,c+X*(1.28*s),n*.302,v*.32,X*s)
    plate(al,c+v*(.32*s),n*.302,X*1.28,v*s)
    plate(dark,c+v*(.32*s)+n*.383,X*1.28,n*.081,v*s)
    plate(white,c+v*(.313*s)+n*.466,X*1.278,v*.018,n)
plate(dark,c+n*.302,X*1.28,v*.32,n)
for k in range(-1,2):
    centre=c+X*(k*.774)+n*.307
    def rim(i):
        angle=(i+.5)*pi/4
        return X*cos(angle)+v*sin(angle)
    for j in range(8):
        a,b=rim(j),rim(j+1)
        panel(al,centre+a*.319+n*.094,centre+b*.319+n*.094,
              centre+b*.217,centre+a*.217,n)
    plate(glass,centre,X*.178,v*.178,n)
    plate(white,centre+n*.005-v*.036,X*.10,v*.067,n)
light=finish('StandProjector')
# Commentary plant vents. Ten visible faces per cartridge instead of
# full-width baffles hidden behind the opaque canted clerestory. Keep
# the lower vision band unbroken and the profile within one panel.
def sash(z):
    return point(0,19.048+(15.087-z)*(.255/.802)-.025,z)


a,b=sash(14.332),sash(14.856)
panel(dark,a-X*.726,a+X*.726,b+X*.726,b-X*.726,-Y)
for side in (-1,1):
    foot=a+X*(.724*side)
    head=b+X*(.724*side)
    panel(al,foot,head,head-Y*.142,foot-Y*.142,X*side)
for h in (14.457,14.63,14.803):
    centre=sash(h)
    lip=centre-Y*.149-Z*.063
    half=X*.723
    panel(al,centre-half,centre+half,lip+half,lip-half,-Z+Y*.42)
    panel(white,lip-half,lip+half,lip+half-Z*.026,lip-half-Z*.026,-Y)
plate(al,sash(14.348)-Y*.079,X*.724,Y*.079,Z)
vent=finish('ClerestoryVent')
# Editable assembly of three bays, leaving the remaining original meshes
# linked to their original local data. Do not bake the two ends as neighbours.
for dx in (-13.,13.):
    other=visor.copy()
    other.location.x=dx
    scene.collection.objects.link(other)
for dx in (-2.46,2.46):
    other=light.copy()
    other.location.x=dx
    scene.collection.objects.link(other)
light.hide_render=True
light.hide_set(True)
# Keep the source panel at the origin. Exclude display-only duplicates
# from the BVH because not every louvre bay is occupied.
vent.location.x=-.8075
for dx in (-4.0375,.8075,4.0375):
    other=vent.copy()
    other.location.x=dx
    scene.collection.objects.link(other)
scene.unit_settings.system='METRIC'
bpy.context.view_layer.update()

# Local hemisphere visibility and first-return reflectance. The angle used
# for the bounce is evaluated at the blocker, not the receiving surface.
# Narrow zenith cone visibility controls only rain response, never sunlight.
points=[]
polygons=[]
reflectance=[]
materials={mat.name:coef for mat,coef in zip(palette,(.44,.052,.69,.16,.21,.43))}
for ob in scene.objects:
    if ob.type!='MESH' or ob.hide_render or ob.name.startswith(('EndFrame','ClerestoryVent')):
        continue
    base=len(points)
    points.extend(ob.matrix_world @ v.co for v in ob.data.vertices)
    for f in ob.data.polygons:
        polygons.append(tuple(base+i for i in f.vertices))
        reflectance.append(materials.get(ob.data.materials[f.material_index].name,.31))
tree=BVHTree.FromPolygons(points,polygons)
extra=[vent.matrix_world @ v.co for v in vent.data.vertices]
offset=len(points)
indices=[tuple(offset+i for i in f.vertices) for f in vent.data.polygons]
reflectance.extend(materials[palette[f.material_index].name] for f in vent.data.polygons)
vent_tree=BVHTree.FromPolygons(points+extra,polygons+indices)
count=0
golden=2.39996323

def visibility(p,normal,bvh):
    global count
    u=normal.orthogonal().normalized()
    v=normal.cross(u)
    shade=bounce=0.
    # Cosine-weighted quadrature in a fixed basis at every sample. Ignore
    # shadows beyond the three-bay cell and apply a continuous distance falloff.
    samples=64
    for i in range(samples):
        r=sqrt((i+.5)/samples)
        a=golden*i
        direction=u*(r*cos(a))+v*(r*sin(a))+normal*sqrt(1-r*r)
        hit,n,idx,d=bvh.ray_cast(p,direction,6.)
        if hit is not None:
            w=(1.-d/6.)**2
            shade+=w
            bounce+=w*abs(n.dot(direction))*reflectance[idx]
    cover=0.
    for i in range(8):
        a=golden*i
        direction=Vector((cos(a)*.219,sin(a)*.219,1.)).normalized()
        hit=bvh.ray_cast(p,direction,7.)[0]
        if hit is not None or direction.dot(normal)<-.024:
            cover+=1.
    count+=samples+8
    access=max(.35,1.-.72*shade/samples)
    inverse=1.-min(.74,1.66*bounce/samples)
    rain=1.-cover/8.
    return tuple(round(c*255) for c in (access,inverse,rain))


def linepack(lines,elements,n):
    for i in range(0,len(elements),n):
        lines.append('    '+''.join(elements[i:i+n]))


lines=['// Generated by Tools/Blender/Facade.py. Millimetres in the road frame.',
       'namespace ShanghaiFacadeData','{',
       '    struct FSample { unsigned char Open, InverseBounce, Rain; };']
for ob in (visor,light,vent,scene.objects['GrandEave'],scene.objects['PitTerrace']):
    name=ob.name
    if ob in (visor,light,vent):
        lines.append('    constexpr StraightBake::FNode '+name+'Nodes[]={')
        linepack(lines,['{%d,%d,%d},'%(round(v.co.x*1000),round(-v.co.y*1000),round(v.co.z*1000))
                         for v in ob.data.vertices],4)
        lines.extend(['    };','    constexpr StraightBake::FFace '+name+'Faces[]={'])
        linepack(lines,['{%d,%d,%d,%d,%d},'%(*p.vertices,p.material_index) for p in ob.data.polygons],5)
        lines.append('    };')
    if ob==light:
        continue
    values=[]
    for f in ob.data.polygons:
        if f.material_index not in (al,white,glass):
            continue
        n=f.normal.normalized()
        for i in f.vertices:
            vtx=ob.data.vertices[i].co
            # Offset inward from sheets and away from edges to avoid
            # grazing a coincident seam or self-intersecting a thin fold.
            delta=f.center-vtx
            source=vtx+delta*min(.13,.086/max(.001,delta.length))+n*.007
            values.append(visibility(ob.matrix_world @ source,n,vent_tree if ob==vent else tree))
    assert min(r for r,g,b in values)<165 and max(r for r,g,b in values)>193
    print(name,len(values),'shaded corners')
    lines.append('    constexpr FSample '+name+'Tint[]={')
    linepack(lines,['{%d,%d,%d},'%rgb for rgb in values],7)
    lines.append('    };')
text='\n'.join(lines+['}',''])
print('BVH',len(polygons),'blockers,',count,'rays')
if VERIFY:
    assert DATA.read_text(encoding='ascii')==text, 'Rebake facade'
    bpy.ops.wm.open_mainfile(filepath=str(TARGET))
    for key in ('PitVisor','StandProjector','ClerestoryVent'):
        assert key in bpy.context.scene.objects
else:
    DATA.write_bytes(text.encode('ascii'))
    bpy.context.preferences.filepaths.save_version=0
    bpy.ops.wm.save_as_mainfile(filepath=str(TARGET),compress=True)
print('PASS: folded cladding, material exposure, and reflector geometry')
