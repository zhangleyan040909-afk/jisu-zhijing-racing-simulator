"""Authoring and export of the Anting site in Blender. Metres, Z up.
Plan and derived mesh © Planet Labs, Inc. and project contributors, CC BY-SA 4.0.
Source and attribution in AntingPlan.py. All elevations and fixtures are estimates.
"""
import bpy, math, sys, struct
from pathlib import Path
from mathutils import Vector
from math import sin, cos, pi
from collections import defaultdict
HERE=Path(__file__).resolve().parent
ROOT=HERE.parents[1]
sys.path.insert(0,str(HERE))
import AntingPlan as P
bpy.ops.wm.read_factory_settings(use_empty=True)
scene=bpy.context.scene
scene.unit_settings.system='METRIC'
scene.render.engine='CYCLES'
scene.cycles.samples=12
WORK=ROOT/'.local/world90'
WORK.mkdir(exist_ok=True,parents=True)
palette=[('Reed bank',0x627845),('Pavement',0x4b4e51),('Stripe',0xe8e3cf),
         ('Vermilion',0xb83026),('Roof alloy',0x919599),('Dark frame',0x202c38),
         ('Curtain glass',0x315461),('Water',0x29494a),('Plaza granite',0xaca59b),
         ('Promenade',0x777678),('Sand',0xb49160),('Hedge',0x344d23)]
materials=[]
for i,(name,rgb) in enumerate(palette):
    m=bpy.data.materials.new(name)
    col=tuple(((rgb>>s&255)/255.)**2.2 for s in (16,8,0))+(1.,)
    m.diffuse_color=col
    if not m.use_nodes:m.use_nodes=True
    node=m.node_tree.nodes.get('Principled BSDF')
    node.inputs['Base Color'].default_value=col
    node.inputs['Roughness'].default_value=.16 if i in (6,7) else .36 if i in (4,5) else .77
    node.inputs['Metallic'].default_value=.52 if i in (4,5,6) else .04
    materials.append(m)
sections=defaultdict(list)
zones=[]
carriageways=[]
parking=[]
group='Ground'
Z=1.38
def disk(c,r):
    zones.append((c.real,c.imag,1,0,r,-1))
def zone(c,x,a,b):
    zones.append((c.real,c.imag,x.real,x.imag,a,b))
def V(p,z):
    # Work from satellite coordinates in engine XY, flip Y in the Blender file.
    return (round(p.real,3),round(-p.imag,3),round(z,3))
def face(mat,ps):
    sections[group].append((mat,ps))
def flat(mat,pts,z):
    p=[V(a,z) for a in pts]
    if sum(a[0]*b[1]-a[1]*b[0] for a,b in zip(p,p[1:]+p[:1]))<0:p.reverse()
    face(mat,p)
def wall(mat,a,b,lo,hi):
    face(mat,[V(a,lo),V(b,lo),V(b,hi),V(a,hi)])
def block(mat,c,x,l,w,z,h=0):
    X=x*l*.5;Y=x*1j*w*.5
    path=[c-X-Y,c+X-Y,c+X+Y,c-X+Y]
    flat(mat,path,z)
    if h>0:
        for a,b in zip(path,path[1:]+path[:1]):wall(mat,b,a,z-h,z)
        if z-h>1.65:face(mat,[V(a,z-h) for a in path])
def arc(a):return complex(cos(a),sin(a))
def annulus(c,r0,r1,z0,z1,mat,n=128,lo=0,hi=2*pi):
    for i in range(n):
        a=arc(lo+(hi-lo)*i/n);b=arc(lo+(hi-lo)*(i+1)/n)
        if r0<.001:
            flat(mat,[c,c+a*r1,c+b*r1],z1)
        elif r0==r1:
            wall(mat,c+r0*a,c+r0*b,z0,z1)
        else:
            ps=[V(c+a*r0,z0),V(c+b*r0,z0),V(c+b*r1,z1),V(c+a*r1,z1)]
            face(mat,ps if r0<r1 else ps[::-1])
def smooth(pts,times=2,loop=False):
    points=list(pts)
    for _ in range(times):
        out=[] if loop else [points[0]]
        for a,b in zip(points,points[1:]+(points[:1] if loop else [])):
            out.extend((.75*a+.25*b,.25*a+.75*b))
        points=out if loop else out+[points[-1]]
    return points
def unit(c):return c/abs(c)
def path(points,w,z=1.26,skin=1,loops=False,lines=False,berm=True):
    # Miter joins and a continuous verge. Shorten sharp inside joints.
    n=len(points); sides=[]
    for k,p in enumerate(points):
        a=unit(p-points[k-1]) if loops or k else unit(points[1]-p)
        b=unit(points[(k+1)%n]-p) if loops or k<n-1 else a
        norm=(a+b)*.5
        sides.append(1j*norm/max(.44,abs(norm)**2))
    for k in range(n if loops else n-1):
        j=(k+1)%n
        a=points[k];b=points[j];L=abs(b-a);x=unit(b-a)
        def band(mat,u,v,h,g):
            ps=[V(a+sides[k]*u,h),V(a+sides[k]*v,g),V(b+sides[j]*v,g),V(b+sides[j]*u,h)]
            face(mat,ps if u<v else ps[::-1])
        band(skin,-w,w,z,z)
        if berm:
            zone((a+b)*.5,x,L*.5+1,w+1.4)
            carriageways.append(((a+b)*.5,x,L*.5,w))
            for sign in (-1,1):
                band(9,w*sign,(w+.54)*sign,z-.005,z-.084)
                band(0,(w+.54)*sign,(w+5.3)*sign,z-.084,-1.8)
                band(0,(w+5.3)*sign,(w+6.7)*sign,-1.8,-7.4)
        if lines:
            for sign in (-1,1):band(2,(w-.52)*sign,(w-.36)*sign,z+.016,z+.016)
            for t in range(2,int(L)-2,10):block(2,a+x*t,x,3.05,.172,z+.017)
def route(pixels,w,z=1.26,skin=1,loop=False,stripe=True,times=2):
    path(smooth([P.place(i) for i in pixels],times,loop),w,z,skin,loop,stripe)
def post(c,h,x=1+0j):
    block(5,c,x,.146,.146,Z+h,h+.42)
    block(4,c+x*.68,x,1.6,.18,Z+h,.112)
    block(5,c+x*1.41,x,.73,.47,Z+h-.04,.154)
    block(2,c+x*1.41,x,.56,.364,Z+h-.191,.033)

group='01 | Retention ponds and reed margins'
for no,poly in enumerate(P.BASINS):
    pts=[P.place(v) for v in poly]
    if no in (5,6,7,8,13,15):pts=smooth(pts,2,True)
    centre=sum(pts)/len(pts)
    if sum((b-a).imag*(a+b).real for a,b in zip(pts,pts[1:]+pts[:1]))<0:pts.reverse()
    flat(7,pts,.69)
    # Cap offset at sharp turns, including the inside of the long inlet.
    # A centroid ray can point back into the water on a concave shore.
    offsets={}
    for j,p in enumerate(pts):
        inward=unit(p-pts[j-1]);outward=unit(pts[(j+1)%len(pts)]-p)
        bisector=-1j*(inward+outward)*.5
        offsets[p]=bisector/max(abs(bisector)**2,abs(bisector)/1.18)
    zone(centre,1.,max(abs(v.real-centre.real) for v in pts)+1,max(abs(v.imag-centre.imag) for v in pts)+1)
    for a,b in zip(pts,pts[1:]+pts[:1]):
        y=-unit(b-a)*1j
        # Include the actual irregular shoreline and concrete edging.
        wall(9,a,b,-.69,.958)
        for pitch,h,t,s,mat in [(0,.958,.53,.966,8),(.53,.966,4.2,1.224,0),(4.2,1.224,9.1,-.85,0),(9.1,-.85,10.,-7.35,0)]:
            def along(p,d):return p+offsets[p]*d
            shore=[V(along(a,pitch),h),V(along(b,pitch),h),V(along(b,t),s),V(along(a,t),s)]
            for e,f,g in zip(shore,shore[1:]+shore[:1],shore[2:]+shore[:2]):
                if (f[0]-e[0])*(g[1]-e[1])<=(f[1]-e[1])*(g[0]-e[0]):
                    raise ValueError(("Inverted bank at basin",no))
            face(mat,shore)
        if abs(b-a)>8 and no<13:
            for j in range(2,int(abs(b-a)),5):
                x=unit(b-a)
                block(5,a+x*j+y*.12,x,.18,.23,1.252,.61)

group='02 | Circuit ring and service routes'
route(P.RING,4.15,1.385);route(P.OUTER,6.22,1.241);route(P.SOUTH,5.7,1.21)
route(P.TRANSIT,9.57,1.23);route(P.INNER,3.74,1.21)
route([(1421,148),(1457,291),(1505,361)],4.5,1.267)
route([(1869,268),(1984,462),(2037,573),(2195,812),(2427,1193),(2678,1609),(2795,1934)],5.21,1.20)
route([(2109,782),(2174,764),(2220,776),(2302,893),(2485,1212),(2661,1461),(2810,1701)],5.,1.292)
route([(860,755),(701,535),(610,567),(520,662),(439,806),(459,917),(550,1095)],4.84,1.266)
route([(947,1468),(900,1507),(846,1506),(730,1302),(600,1102)],3.96,1.20)
route([(1318,1166),(1246,1050),(1210,978),(1340,914),(1520,839),(1608,824)],3.45,1.377)
route([(2221,1980),(1972,1890),(1905,1879),(1839,1831),(1687,1838),(1584,1883),(1498,1942),(1411,2003),(1373,2115),(1377,2254)],4.67,1.26)
group='03 | Training courses'
route(P.KART,3.86,1.312,1,True,False,2)
route(P.OVAL,7.03,1.27,10,True,False,2)
for i in range(8):
    c=P.place((1321+i*31,998-i*15))
    x=unit(1-.23j)
    block(5,c,x,19,14,1.312,9)
    block(8,c,x,16.,11.,6.15,4.86)
    block(4,c,x,17.,12.,6.37,.25)
    for s in (-1,1):block(6,c+s*x*5.507j,x,14.8,.041,5.3,2.56)
    zone(c,x,10,8)
group='04 | Forecourt granite and long stair'
O=P.place(P.PLAZA)
# Radial paving, a lower service ring and raised outer promenades.
disk(O,220.)
annulus(O,.0,76.,Z,Z,9)
for r,t,m,h,j in [(76,78,5,0,.02),(78,116,8,.02,.02),(116,117,9,.02,.01),
        (117,137,8,.01,.01),(137,148,9,.01,.01),(148,150,5,.01,.02),(150,185,8,.02,.02),
        (185,186,5,.02,.03),(186,216,8,.03,.03),(216,217,4,.03,.04),(217,226,0,.04,.02),
        (226,232,0,.02,-2.9),(232,238,0,-2.9,-8.7)]:
    annulus(O,r,t,Z+h,Z+j,m,192)
for j in range(96):
    d=arc(pi*j/48.)
    block(9,O+d*151,d,125,.13 if j%4 else .92,Z+.066)
    if j%6==0:post(O+184*d,8.76,-d)
    if j%4:
        for r in (113,151):
            block(9,O+d*r,d,1.31,5.12,Z+.48,.46)
            block(8,O+d*r,d,1.44,5.19,Z+.59,.115)
for i in range(24):
    a=pi*i/12.
    if i%6 not in (0,1):
        for r,h in [(166,1.16),(207,1.02)]:
            annulus(O,r-3.45,r+3.45,Z+.24,Z+.24,0,6,a+.012,a+.242)
            annulus(O,r,r+1.42,Z+h,Z+h,11,6,a+.02,a+.229)
            annulus(O,r,r,Z+.24,Z+h,11,6,a+.02,a+.229)
            annulus(O,r+1.42,r+1.42,Z+h,Z+.24,11,6,a+.02,a+.229)
    if 12<i<17: # clustered temporary shade roofs in the west apron
        for r in (120,141):
            x=arc(a+.11);c=O+x*r
            block(8,c,x,13,23,Z+4.08,.21)
            for s in (-1,1):
                for t in (-1,1):
                    block(4,c+x*(5.8*s+10.6j*t),x,.163,.163,Z+4.,4.)
                block(5,c+x*(5.87*s),x,.26,21.3,Z+3.86,.27)
group='05 | Circular entrance and covered crossing'
# Raised ring above a staircase. Radial bays form an open-sided canopy.
for i in range(8):
    annulus(O,71.-i*.58,71.-(i+1)*.58,Z+.135*i,Z+.135*i,8)
    annulus(O,71.-(i+1)*.58,71.-(i+1)*.58,Z+.135*(i+1),Z+.135*i,9)
annulus(O,0,66.36,Z+1.08,Z+1.08,8)
for r0,r1,z,m in [(61.3,67.,7.2,4),(61.3,67.,7.05,5),(65.6,69.8,8.52,4),
                   (51.,53.,1.19,9),(35.,36.,1.155,9),(11.,11.6,1.155,9)]:
    annulus(O,r0,r1,Z+z,Z+z,m,128)
for i in range(80):
    a=i*2*pi/80
    x=arc(a);y=arc(a+2*pi/80)
    if abs(sin(a+.42))<.21:continue
    base=O+x*62.4
    block(4,base,x,.43,.45,Z+8.07,7.01)
    block(5,O+x*66.25,x,.194,.21,Z+8.1,7.04)
    wall(6,O+y*64.5,O+x*64.5,Z+1.07,Z+6.87)
    wall(6,O+x*64.46,O+y*64.46,Z+1.07,Z+6.87)
    wall(5,O+y*64.56,O+x*64.56,Z+1.12,Z+2.46)
    wall(4,O+y*67.,O+x*67.,Z+6.96,Z+7.25)
    # Louvred upper band, pitched roof, underside, rain lip
    for r,t in [(48.,54.),(54.,60.),(60.,67.)]:
        h=Z+9.34-(r-48.)*.059; g=Z+9.34-(t-48.)*.059
        face(4 if i%3 else 8,[V(O+x*r,h),V(O+y*r,h),V(O+y*t,g),V(O+x*t,g)])
        face(5,[V(O+x*t,g-.21),V(O+y*t,g-.21),V(O+y*r,h-.21),V(O+x*r,h-.21)])
    wall(2,O+x*48,O+y*48,Z+8.82,Z+9.4)
    block(4,O+x*55.43,x,15.4,.139,Z+8.37,.38)
    block(3 if i%4==0 else 5,O+x*60,x,.27,4.61,Z+5.88,1.2)
    if i%10==3:
        block(5,O+x*57.1,x,4.7,7.64,Z+4.38,3.30)
        block(6,O+x*54.65,x,.264,6.34,Z+3.91,1.7)
        block(2,O+x*56.52,x,6.4,8.1,Z+4.61,.24)
X=unit(P.place((1854,2107))-P.place((1668,2093)))
block(5,O,X,143.5,11.26,Z+6.4,.97)
block(8,O,X,144.,11.94,Z+6.59,.19)
block(4,O,X,142.,10.25,Z+11.36,.22)
for sign in (-1.,1.):
    block(6,O+X*4.44j*sign,X,142.,.141,Z+10.96,4.42)
    for t in range(-67,68,4):block(5,O+X*(t+sign*4.54j),X,.136,.29,Z+11.25,4.86)
    for h in (6.77,8.13,10.91):block(8,O+X*4.59j*sign,X,142.2,.21,Z+h,.225)
    for t in (-42.,-18.,18.,42.):
        block(4,O+X*(t+sign*3.5j),X,.91,.91,Z+5.57,4.58)
    if sign>0:
        for t in range(-66,67,6):
            block(4,O+X*t,X,.21,11.06,Z+11.57,.2)
    block(3,O+X*5.63j*sign,X,143.9,.214,Z+6.4,.58)
# A continuous promenade behind the grandstand, with shallow ramps
# extending from the ends of the radial bridges to the gate line.
path([complex(j,-84.) for j in range(-231,230,23)],7.,1.31,9)
for j in range(-219,224,24):
    post(complex(j,-90.),7.72,1j)
    if j%5==0:
        c=complex(j,-89.)
        block(8,c,1.,9.,4.7,4.62,3.35)
        block(6,c-2.39j,1.,7.65,.097,4.26,1.83)
        block(3,c,1.,10.,6.,4.97,.4)
def approach(p,q,lo,hi):
    x=unit(q-p);w=x*4.9j
    zone((p+q)*.5,x,abs(p-q)*.5+1.,6.)
    face(8,[V(p-w,lo),V(p+w,lo),V(q+w,hi),V(q-w,hi)])
    for sign in (-1,1):
        s=p+sign*w;t=q+sign*w
        loop=[V(s,lo),V(s,-7.38),V(t,-7.38),V(t,hi)]
        face(9,loop if sign>0 else loop[::-1])
        for k in range(9,int(abs(q-p)),18):post(s+x*k,6.2,-1j*sign*x)
for a,b in [((1687,1924),(1682,1771)),((1496,1918),(1402,1816)),((1323,1957),(1378,1820)),((1833,1898),(1903,1745)),
            ((1934,1935),(2063,1806)),((2017,1987),(2150,1841)),((1749,2325),(1783,2481))]:
    p=P.place(a);q=P.place(b);x=unit(q-p)
    if abs(p-O)>216:approach(O+unit(p-O)*209,p,1.48,1.82)
    if b[1]<1900:
        dest=complex(q.real,-84) if abs(q.real)<240 else complex(220.,-84.)
        approach(q,dest,1.82,1.36)
    zone((p+q)*.5,x,abs(q-p)*.5+2,6.3)
    block(8,(p+q)*.5,x,abs(q-p),10.66,1.82,.79)
    for sign in (-1,1):
        Y=x*sign*1j*5.15
        block(4,(p+q)*.5+Y,x,abs(q-p),.082,2.91,.085)
        for t in range(1,int(abs(q-p)),5):
            block(5,p+x*t+Y,x,.107,.11,2.9,1.11)
        for t in range(12,int(abs(q-p)),22):
            block(9,p+x*t+Y*.69,x,1.28,1.06,1.35,8.9)
group='06 | Parking courts, vehicles and fixtures'
def auto(c,x,seed,z):
    paint=(2,9,5,2,4,5,2,3,8,4)[seed%10]
    block(5,c,x,4.28,1.715,z+.351,.343)
    block(paint,c,x,4.54,1.797,z+.881,.56)
    block(6,c-.14*x,x,2.853,1.739,z+1.383,.506)
    block(paint,c-.22*x,x,2.176,1.66,z+1.466,.093)
    block(3,c-2.28*x,x,.049,1.62,z+.709,.136)
def court(c,x,l,w,number):
    parking.append((c,x,l*.5,w*.5))
    zone(c,x,l*.5+2,w*.5+2)
    z=1.44
    block(9,c,x,l,w,z,8.87)
    for sign in (-1.,1.):
        block(8,c+x*sign*1j*(w/2-.58),x,l,.91,z+.137,.144)
        for t in range(-int(l*.45),int(l*.45),34):
            post(c+x*(t+sign*1j*(w/2-.66)),8.7,-x*1j*sign)
    for j in range(int(w/16.2)):
        y=8.1+j*16.2-w*.5
        block(2,c+x*y*1j,x,l-11,.128,z+.013)
        for k in range(int((l-12)/2.81)):
            t=k*2.81-l*.5+6
            block(2,c+x*(t+1j*y),x,.093,9.98,z+.016)
            seed=k*97+number*487+193*j
            if (seed*73)%101<9 and k%2==0 and k<int((l-12)/2.81)-1:
                s=1 if seed%3 else -1
                auto(c+x*(t+1.396+1j*(y+2.547*s)),s*x*1j,seed,z+.024)
for n,(uv,l,w,a) in enumerate(P.PARKS):
    court(P.place(uv),unit(arc(a)/P.SCALE),l,w,n)
for k in range(10):
    a=-2.016 if k==0 else -1.78+.094*(k-1)
    # Fan of parking aisles above the long sweeping right turn.
    x=unit(arc(a)/P.SCALE)
    r=311 if k==0 else 317+1.84*k-(2 if k==9 else 0)
    court(P.place((1560,608))+x*r,x,88.,24.,k+11)
# Check the paved carriageways rather than the larger tree exclusions.
def overlap(left,right):
    a,x,l,w=left;b,y,k,h=right
    def dot(t,u):return (t.conjugate()*u).real
    def extent(u,x,l,w):
        return abs(dot(u,x))*l+abs(dot(u,x*1j))*w
    return min(extent(u,x,l,w)+extent(u,y,k,h)-abs(dot(u,a-b)) for u in (x,x*1j,y,y*1j))
def check_courts():
    conflicts=[]
    for i,q in enumerate(parking):
        for name,rects in [('road',carriageways),('adjacent court',parking[:i])]:
            worst=max([0.]+[overlap(q,other) for other in rects])
            if worst>.05:conflicts.append((i,name,round(worst,2)))
    if conflicts:raise ValueError(("Overlapping parking",conflicts))
    else:print("PASS: %d parking courts clear of %d road spans"%(len(parking),len(carriageways)))
check_courts()
# Planting centres are also circular reservations. Keep engine woodland,
# service roads, bridge decks and lamp rows clear of each other.
plantings=[]
def plant(p,r,on_plaza=False):
    if abs(p-199+257j)<10 or abs(p-168+102j)<11:return
    for u,v,dx,dy,l,w in zones:
        if w<0 and on_plaza:continue
        t=(p-complex(u,v))*complex(dx,-dy)
        if w<0:
            if abs(t)<l+r:return
        elif abs(t.real)<l+r and abs(t.imag)<w+r:return
    if any(abs(p-q)<r+a+1.85 for q,a in plantings):return
    plantings.append((p,r))
for i in range(24):
    if i%6 not in (0,1):
        for r in (165,206):
            for j in range(4):
                plant(O+arc(pi*i/12.+.04+.057*j)*r,3.28+.42*sin(7*i+j),True)
def avenue(c,x,l,w,phase):
    for j in range(3,int(l*2),16):
        for s in (-1,1):
            a=sin(phase*3.+j*37.+s)
            if a<-.93:continue
            plant(c+x*(j-l+1j*s*(w+6.2+.92*a)),3.17+.77*a)
for i,rect in enumerate(parking):avenue(*rect,i)
for i,rect in enumerate(carriageways):
    if rect[3]>=3.7 and i%2==0:avenue(*rect,i)
print('Avenue markers:',len(plantings))
zones.extend((c.real,c.imag,1.,0.,r,-2.) for c,r in plantings)
# Build editable welded meshes per feature group. Bake only after Blender
# tessellation and validation, so the engine consumes the same topology.
tris=bytearray()
for label,faces in sections.items():
    verts={}
    indices=[];slots=[]
    for m,f in faces:
        loop=[verts.setdefault(x,len(verts)) for x in f]
        if len(set(loop))<3:raise ValueError(label)
        indices.append(loop);slots.append(m)
    mesh=bpy.data.meshes.new(label)
    mesh.from_pydata(list(verts),[],indices)
    for m in materials:mesh.materials.append(m)
    mesh.polygons.foreach_set("material_index",slots)
    if mesh.validate(verbose=True):raise ValueError("Invalid mesh "+label)
    mesh.update()
    ob=bpy.data.objects.new(label,mesh)
    scene.collection.objects.link(ob)
    mesh.calc_loop_triangles()
    for t in mesh.loop_triangles:
        if t.area<.000001:raise ValueError((label,"small triangle",t.area))
        tris.append(t.material_index)
        for i in t.vertices:
            x,y,z=mesh.vertices[i].co
            tris.extend(struct.pack('<iih',round(x*1000),round(-y*1000),round(z*500)))
    print('BLENDER SITE',label,len(mesh.vertices),len(mesh.loop_triangles))
markers=bpy.data.meshes.new('Avenue planting centres')
markers.from_pydata([V(c,1.62 if abs(c-O)<220. else .26) for c,_ in plantings],[],[])
markers.attributes.new('crown_radius','FLOAT','POINT').data.foreach_set('value',[r for _,r in plantings])
scene.collection.objects.link(bpy.data.objects.new('07 | Avenue planting centres',markers))
folder=ROOT/'Content/Survey'
folder.mkdir(exist_ok=True,parents=True)
with (folder/'Anting.sic').open('wb') as f:
    f.write(struct.pack('<4sII',b'SIC9',len(tris)//31,len(zones)))
    for z in zones:f.write(struct.pack('<6f',*z))
    f.write(tris)
print('SIC9 triangles',len(tris)//31,'setbacks',len(zones))
bpy.ops.object.light_add(type='SUN',location=(0.,0.,570.))
sun=bpy.context.object
sun.rotation_euler=(.57,-.42,-.36)
sun.data.energy=3.6
scene.world=bpy.data.worlds.new('Daylight')
scene.world.color=(.43,.54,.73)
for name,c,eye in [('Plaza',O,Vector((0.,-408.,311.))),('Anting',complex(60,290),Vector((-350.,-1230.,1490.)))]:
    target=Vector((c.real,-c.imag,1.3))
    bpy.ops.object.camera_add(location=target+eye)
    camera=bpy.context.object
    camera.name=name
    camera.data.lens=35.
    camera.data.clip_end=8000.
    camera.rotation_euler=(-eye).to_track_quat('-Z','Y').to_euler()
    scene.camera=camera
for area in bpy.context.screen.areas:
    if area.type=='VIEW_3D':
        view=area.spaces.active
        view.clip_end=8000.;view.region_3d.view_distance=1380.
        view.region_3d.view_location=(42.,-275.,0.)
        view.shading.color_type='MATERIAL'
scene['Attribution']=(folder/'Attribution.txt').read_text(encoding='utf8')
bpy.context.preferences.filepaths.save_version=0
bpy.ops.wm.save_as_mainfile(filepath=str(WORK/'Anting.blend'),compress=True)
