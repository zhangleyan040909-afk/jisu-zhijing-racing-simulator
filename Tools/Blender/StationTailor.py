"""Create the original clothed pit engineer and bake the detailed station mesh.

Blender 5.2 -b --factory-startup --disable-autoexec --python-exit-code 1
-P Tools/Blender/StationTailor.py. Pass -- --bake for hand-edited source
or -- --check to verify a checkout without changing any files.
The headset, limbs and tools attach to the pose chosen by ShanghaiStationCrew.
"""
import bpy
import math
import pathlib
import sys
from mathutils import Vector

ROOT = pathlib.Path(__file__).resolve().parents[2]
FILE = ROOT/'Art/Habitat45/StationTailor.blend'
DATA = ROOT/'Source/Shanghai/Private/ShanghaiTailorBake.inl'
sin, cos, tau = math.sin, math.cos, math.tau
# Palettes map to the existing pit wall material batches.
INK, PEARL, TEAM, SKIN, LENS = range(5)
COLORS = [('Navy',(.012,.023,.047)),('Braid',(.80,.85,.81)),('Team',(.58,.05,.026)),
          ('Skin',(.45,.22,.12)),('Lens',(.026,.09,.15))]


def build():
    bpy.ops.wm.read_factory_settings(use_empty=True)
    bpy.context.preferences.filepaths.save_version=0
    FILE.parent.mkdir(exist_ok=True)
    mats=[]
    for key,color in COLORS:
        mat=bpy.data.materials.new(key)
        mat.diffuse_color=(*color,1.)
        mat.roughness=.19 if key=='Lens' else .72
        mats.append(mat)

    def grid(name,n,rows,point,colour,head=False,closed=True,reverse=False):
        mesh=bpy.data.meshes.new(name)
        pts=[point(i,k) for k in range(rows) for i in range(n)]
        faces=[]
        shades=[]
        for k in range(rows-1):
            for i in range(n-int(not closed)):
                a=k*n+i
                b=k*n+(i+1)%n
                face=[a,a+n,b+n,b]
                faces.append(face[::-1] if reverse else face)
                shades.append(colour(i,k))
        mesh.from_pydata(pts,[],faces)
        mesh.update()
        for mat in mats:
            mesh.materials.append(mat)
        for p,color in zip(mesh.polygons,shades):
            p.material_index=color
            p.use_smooth=True
        ob=bpy.data.objects.new(name,mesh)
        ob['articulation']=int(head)
        if head:
            ob.location=(0.,.092,1.657)
        bpy.context.scene.collection.objects.link(ob)

    # Front and back sweeps are intentionally different. The pelvis is
    # wider than the cinched waist. Fold offsets die out at the belt.
    cuts=[
        (.835,.144,.101,.002,INK),(.891,.189,.129,.004,INK),(.988,.168,.118,.011,INK),
        (1.009,.174,.126,.012,INK),(1.048,.174,.124,.014,LENS),
        (1.060,.179,.126,.015,TEAM),(1.112,.176,.132,.020,TEAM),
        (1.128,.169,.115,.021,TEAM),(1.232,.183,.132,.03,TEAM),
        (1.322,.193,.142,.034,TEAM),(1.361,.207,.131,.038,INK),
        (1.370,.210,.129,.039,PEARL),(1.420,.221,.121,.041,TEAM),
        (1.457,.208,.107,.048,TEAM),(1.494,.093,.087,.057,TEAM),
        (1.529,.080,.076,.061,INK)]
    def suit(i,k):
        t=tau*i/16
        z,w,d,o,_=cuts[k]
        f=sin(t*4.3+k*.53) if k in (6,7,8) else 0.
        side=.008*abs(sin(t)) if k>11 else 0.
        return w*sin(t), o+(d+.009*f)*cos(t),z+.009*f-side
    grid('01 | protective jacket',16,len(cuts),suit,
         lambda i,k: INK if i in (3,4,11,12) and 5<=k<9 else cuts[k+1][4])
    throat=[(1.479,.068),(1.539,.067),(1.594,.076),(1.613,.078)]
    grid('02 | neck',10,4,lambda i,k:(throat[k][1]*sin(tau*i/10),
         .068+throat[k][1]*cos(tau*i/10),throat[k][0]),lambda i,k: SKIN)
    # Densify the polyline around the eyes and nose, not the hidden nape.
    arcs=[0.,.12,.26,.48,.82,1.23,1.71,2.39,math.pi]
    def arc(i):
        return arcs[i] if i<=8 else -arcs[16-i]
    slices=[
        (-.122,.017,.019,.054,0.),(-.116,.039,.034,.048,0.),
        (-.103,.057,.057,.034,0.),(-.086,.065,.072,.026,0.),
        (-.074,.070,.078,.016,0.),(-.062,.073,.085,.010,.002),
        (-.054,.074,.089,.008,.014),(-.045,.075,.091,.006,.023),
        (-.028,.079,.096,.002,.015),(-.011,.080,.095,.001,.010),
        (.011,.084,.100,-.001,.006),(.043,.084,.101,-.001,0.),
        (.065,.081,.096,-.001,0.)]
    def face(i,k):
        a=arc(i)
        z,w,d,o,r=slices[k]
        cheek=.004 if abs(a)==.48 and k in (6,7) else 0.
        return w*sin(a),o+d*cos(a)+r*max(0.,1.-abs(a)*3.33)+cheek,z
    grid('03 | chin malar and nose',16,len(slices),face,lambda i,k: SKIN,True)
    grid('04 | lip line',7,2,lambda i,k:(
        (i-3)*.007,.0996-.00052*(i-3)**2,-.082+.0027*k+.00023*(i-3)**2),
        lambda i,k: INK,True,False)
    # Close-fitting wraparound safety glasses, separate frame and lenses.
    def glasses(i,k):
        a=(i-7)*.191
        return .091*sin(a),.118*cos(a)+.008,[-.033,-.029,.008,.014][k]+.009*sin(a)**2
    grid('05 | eyewear',15,4,glasses,lambda i,k: LENS if k==1 and i not in (0,6,7,13) else INK,True,False)
    cap=[(.028,.089,.108),(.045,.091,.112),(.076,.088,.111),
         (.113,.068,.086),(.126,.041,.051),(.134,.005,.008)]
    def cover(i,k):
        a=tau*i/12
        z,w,d=cap[k]
        return w*sin(a),d*cos(a),z-.018*(1.-cos(a))*(1.-k/5)
    grid('06 | sewn cap',12,len(cap),cover,
         lambda i,k: TEAM if k>0 and i in (0,11) else INK,True)
    def visor(i,k):
        x=(i-5)*.016
        u=(i-5)/5.
        return x,[.072,.177,.177,.072][k]-.034*u*u,(
            (.042 if k in (0,3) else .033)-.024*u*u-.004*int(k>=2))
    grid('07 | peaked bill',11,4,visor,
         lambda i,k:[TEAM,PEARL,INK][k],True,False,True)
    # Zipper follows each upper chest station, with a narrow sewn frame.
    grid('08 | zipper',4,10,lambda i,k:(
        [-.007,-.003,.003,.007][i],suit(0,k+5)[1]+.003,suit(0,k+5)[2]),
        lambda i,k:INK if i==1 else PEARL,False,False)
    bpy.ops.wm.save_as_mainfile(filepath=str(FILE),compress=True)


def bake():
    bpy.ops.wm.open_mainfile(filepath=str(FILE),load_ui=False)
    points=[]
    faces=[]
    for obj in sorted(bpy.context.scene.objects,key=lambda a:a.name):
        if obj.type!='MESH' or 'articulation' not in obj:
            continue
        group=obj['articulation']
        offset=len(points)
        for v in obj.data.vertices:
            p=[round(x*10000) for x in v.co]
            n=[round(x*127) for x in v.normal]
            assert max(map(abs,p))<32767 and sum(x*x for x in n)>14000
            points.append((*p,*n,group))
        for f in obj.data.polygons:
            assert len(f.vertices)==4
            a,b,c,d=[Vector(points[j+offset][:3]) for j in f.vertices]
            assert (b-a).cross(c-a).dot((c-a).cross(d-a))>0., (obj.name,f.index)
            faces.append((*[j+offset for j in f.vertices],f.material_index))
    assert 500<len(faces)<=660 and len(points)<800
    out=['// Blender station source in Art/Habitat45. Vertices in tenths of mm.',
         'static constexpr FStitch Seams[]={']
    for p in points:
        out.append('    {'+','.join(map(str,p))+'},')
    out+=['};','static constexpr FPanel Facets[]={']
    for f in faces:
        out.append('    {'+','.join(map(str,f))+'},')
    out.append('};')
    print('PASS station tailoring',len(points),'source vertices and',len(faces),'quads')
    return '\n'.join(out)+'\n'

if '--check' not in sys.argv and '--bake' not in sys.argv:
    build()
stream=bake()
if '--check' in sys.argv:
    assert DATA.read_text(encoding='utf-8')==stream
else:
    DATA.write_text(stream,encoding='utf-8',newline='\n')
