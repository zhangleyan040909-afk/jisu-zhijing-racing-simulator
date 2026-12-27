"""Shanghai grandstand and pit building, six editable Blender bay modules.

blender -b --factory-startup --disable-autoexec --python-exit-code 1 -P Tools/Blender/StraightArchitecture.py
Append -- --check to compare the regenerated profiles. The author's coordinate
system is X along the track, Y across to the pit wall, Z above the datum in m.
References https://esales.baosteel.com/portal/download/manual/Architecture.pdf#page=32
and https://tilke.de/projects/shanghai-international-circuit/
13 m bays follow the game survey. Secondary measurements are estimates.
"""
import math
import sys
from pathlib import Path

import bpy
from mathutils import Vector

ROOT = Path(__file__).resolve().parents[2]
TARGET = ROOT / "Source/Shanghai/Private/ShanghaiStraightBake.inl"
STUDIO = ROOT / ".local/world100/StraightArchitecture.blend"
bpy.ops.wm.read_factory_settings(use_empty=True)
scene = bpy.context.scene
scene.unit_settings.system = 'METRIC'
scene["Module spacing (m)"] = 13.
scene["Placement"] = "Blender -Y corresponds to the pit side. UE conforms the roof to the road grade."
palette = []
AL, DARK, PAINT, GLASS, RED, GOLD = range(6)
for name, rgb, rough, metal in [
    ("Satin aluminium", (.508, .558, .617), .38, .31),
    ("Anthracite", (.013, .022, .046), .56, .08),
    ("Porcelain white", (.808, .824, .842), .61, .03),
    ("Blue solar glass", (.053, .119, .157), .21, .47),
    ("Lantern red", (.67, .021, .019), .46, .13),
    ("Amber", (.85, .47, .06), .33, .35),
]:
    mat = bpy.data.materials.new(name)
    mat.diffuse_color = (*rgb, 1.)
    mat.roughness = rough
    mat.metallic = metal
    if bpy.app.version < (5,0,0):
        mat.use_nodes = True
    p = mat.node_tree.nodes.get("Principled BSDF")
    for key, value in [("Base Color", mat.diffuse_color), ("Roughness", rough), ("Metallic", metal)]:
        p.inputs[key].default_value = value
    palette.append(mat)

X, Y, Z = (Vector(v) for v in ((1, 0, 0), (0, 1, 0), (0, 0, 1)))
modules = {}
verts, polys, slots = {}, [], []


def v(x, y, z):
    return Vector((x, y, z))


def quad(material, a, b, c, d, normal):
    if (d-a).cross(b-a).dot(normal) < 0:
        b, d = d, b
    ids = []
    for pt in (a, b, c, d):
        key = tuple(round(value, 3) for value in (pt.x, -pt.y, pt.z))
        ids.append(verts.setdefault(key, len(verts)))
    assert len(set(ids)) == 4
    slots.append(material)
    polys.append(ids)


def panel(mat, c, u, w, normal):
    quad(mat, c-u-w, c+u-w, c+u+w, c-u+w, normal)


def beam(mat, a, b, u, w, close=False):
    for sign in (-1, 1):
        p = a + u*sign
        q = b + u*sign
        quad(mat, p-w, p+w, q+w, q-w, u*sign)
        p = a + w*sign
        q = b + w*sign
        quad(mat, p-u, p+u, q+u, q-u, w*sign)
    if close:
        panel(mat, a, u, w, a-b)
        panel(mat, b, u, w, b-a)


def sweep(section, start=-6.5, end=6.5):
    for (y, z, m), (r, h, _) in zip(section, section[1:]):
        quad(m, v(start, y, z), v(end, y, z), v(end, r, h), v(start, r, h), Y*(h-z)+Z*(y-r))


def finish(name, location=(0, 0, 0)):
    data = bpy.data.meshes.new(name)
    data.from_pydata(list(verts), [], polys)
    for m in palette:
        data.materials.append(m)
    data.polygons.foreach_set("material_index", slots)
    assert not data.validate(verbose=True), name
    data.update()
    for f in data.polygons:
        a, b, c, d = [data.vertices[i].co for i in f.vertices]
        assert (b-a).cross(c-a).dot((c-a).cross(d-a)) > 1.e-13, (name, f.index)
    o = bpy.data.objects.new(name, data)
    scene.collection.objects.link(o)
    o.location = location
    modules[name] = o
    print(f"{name}: {len(verts)} indexed nodes, {len(polys)} quads")
    verts.clear()
    polys.clear()
    slots.clear()


# Grandstand. Draw the visor soffit out of the original aluminium rake,
# then roll it through a black shadow slot into the top standing seam.
sweep([
    (-13.47,26.252,DARK), (-13.02,26.181,AL), (-12.38,26.173,AL),
    (-11.71,26.237,AL), (-11.18,26.361,AL), (-10.983,26.436,DARK),
    (-11.106,26.511,DARK), (-11.114,26.623,PAINT), (-10.887,26.692,PAINT),
    (-10.812,26.756,AL), (-10.788,26.847,AL), (-10.827,26.933,AL),
    (-10.976,27.012,AL), (-11.312,27.104,AL), (-12.217,27.279,AL),
    (-13.455,27.568,None)])
# Slotted gutter with recessed red reflection and exposed U-bearers.
sweep([(-11.186,26.516,DARK), (-11.018,26.518,RED), (-11.047,26.577,None)])
for u in (-5.85,-4.55,-3.25,-1.95,-.65,.65,1.95,3.25,4.55,5.85):
    a, b = v(u,-11.955,26.17), v(u,-13.40,26.13)
    panel(DARK, (a+b)*.5, X*.555, (a-b)*.5, -Z)
    for j in range(4):
        p = a.lerp(b,.145+j*.228)
        panel(AL, p-Z*.018, X*.539, Y*.083+Z*.027, -Z)
for u in (-6.46,-3.25,0.,3.25):
    beam(AL,v(u,-13.67,26.082),v(u,-11.45,26.201),X*.047,Z*.077)
    beam(DARK,v(u,-13.54,25.58),v(u,-11.67,26.109),X*.041,Z*.076)
    panel(PAINT,v(u,-13.525,25.781),X*.105,Z*.301,Y)
# Floodlight cradles aimed along the rake. Recessed round reflectors.
for u in (-4.42,4.42):
    centre = v(u,-14.072,25.836)
    tilt = (Y*.68+Z*.734).normalized()
    n = (Y*.734-Z*.68).normalized()
    beam(DARK,centre-n*.256,centre,X*1.382,tilt*.378,True)
    for side in (-1,1):
        p=centre+X*(side*1.273)-n*.13
        beam(AL,p,p+Z*.71,X*.046,Y*.072)
    for j in range(4):
        centre_lens = centre+X*((j-1.5)*.666)+n*.019
        def radial(k):
            return X*math.cos(k*math.pi/4)+tilt*math.sin(k*math.pi/4)
        for k in range(8):
            a,b = radial(k),radial(k+1)
            p,q=centre_lens+a*.294,centre_lens+b*.294
            h=centre_lens+n*.071
            quad(AL,p,q,h+b*.236,h+a*.236,n)
            quad(PAINT,h+a*.236,h+b*.236,centre_lens+b*.037,centre_lens+a*.037,n)
# Shielded service runs between the lanterns and along the rear chord.
# Keep the centre of every 13 m well entirely clear.
for depth in (12.965,25.966,32.20,36.72):
    h=26.33+11.07*depth/40.6
    p=v(0,-13.4-depth,h-.19)
    beam(DARK,p-X*6.498,p+X*6.498,Y*.163,Z*.236)
    for sign in (-1,1):
        q=p+Z*(sign*.191)
        beam(AL,q-X*6.498,q+X*6.498,Y*.267,Z*.042)
    for j in range(6):
        q=p+X*(-5.41+j*2.164)
        beam(AL,q-Y*.218,q+Y*.218,X*.047,Z*.219)
# Folded ribs under the transverse girder and dark acoustic slots down
# both sides. A modular 3.12 m pitch follows the existing space frame.
for j in range(12):
    d=.27+j*3.12
    def soffit(t):
        return v(-6.45,-13.4-t,26.33+11.07*t/40.6)
    a,b=soffit(d),soffit(d+3.12)
    aa,bb=a-Z*(.312+.047*d),b-Z*(.312+.047*(d+3.12))
    beam(AL,a-Z*.162,b-Z*.162,X*.212,Z*.065)
    for side in (-1,1):
        u=X*(side*.268)
        quad(DARK,a+u,b+u,b+u*1.64-Z*.093,a+u*1.64-Z*.093,-Z)
        q=aa.lerp(bb,.50)+X*(side*(.156+.031*j))
        p=(a if j%2==0 else b)-Z*.105
        beam(PAINT,p,q,X*.046,Y*.034+Z*.059)
    panel(AL,aa,X*.285,Z*.17,Y)
    for sign in (-1,1):
        panel(DARK,aa+X*(sign*.186)+Y*.023,X*.031,Z*.039,Y)
finish("GrandEave")

# Unit bell. The runtime scales only its radial coordinates to the precise
# size of each well. Its local height is in multiples of the roof thickness.
bell=[(.025,-.035,DARK),(.054,-.093,RED),(.067,-.392,RED),(.121,-.618,RED),
      (.12,-.723,AL),(.085,-.768,RED),(.045,-.778,RED),(.028,-.734,AL),(.023,-.666,None)]
for j in range(32):
    a,b=[v(math.cos(t*math.pi/16),math.sin(t*math.pi/16),0) for t in (j,j+1)]
    for (r,h,m),(s,k,_) in zip(bell,bell[1:]):
        quad(m,a*(1+r)+Z*h,b*(1+r)+Z*h,b*(1+s)+Z*k,a*(1+s)+Z*k,
             (a+b)*(h-k)+Z*(s-r))
finish("Lantern", (0.,19.9,28.094))
modules["Lantern"].scale = (4.34,4.34,1.38)

# Pit building. The cantilever is swept from the TOP towards the apron
# then back under the canted glass, so the narrow blade is lit on both sides.
sweep([(22.117,15.127,AL),(21.446,15.466,AL),(20.837,15.654,AL),
       (20.024,15.792,AL),(19.125,15.827,AL),(18.382,15.762,AL),
       (17.947,15.661,PAINT),(17.749,15.532,PAINT),(17.713,15.452,DARK),
       (17.757,15.357,DARK),(17.963,15.279,AL),(18.678,15.231,AL),
       (19.331,15.265,None)])
# Canted blue window ribbon, undercut seal and maintenance lip.
sweep([(19.028,15.287,DARK),(19.048,15.087,GLASS),(19.303,14.285,DARK),
       (19.213,14.249,AL),(19.25,14.159,DARK),(19.36,14.142,GLASS),
       (19.771,12.922,DARK),(19.694,12.836,AL),(19.028,12.761,PAINT),
       (19.028,12.624,DARK),(20.138,12.53,None)])
for j in range(9):
    u=-6.46+j*1.615
    foot=v(u,19.72,12.876)
    head=v(u,18.956,15.142)
    n=(-Y-Z*.337).normalized()
    beam(DARK,foot,head,X*.058,n*.052)
    beam(AL if j%2==0 else PAINT,foot+n*.084,head+n*.084,X*.032,n*.033)
    if j==8:
        continue
    # Panel bead, blind in the clerestory shadow and boxed projecting head.
    c=head+X*.8075
    panel(DARK,c-n*.027-Z*.11,X*.755,(Z-Y*.333)*.115,n)
    panel(AL,c-n*.021-Z*.233,X*.755,Y*.112,Z)
    panel(DARK,foot+X*.8075+Z*.114,X*.751,(Z-Y*.334)*.094,n)
    panel(DARK,v(u,18.889,15.196),X*.027,Y*.848,-Z)
    panel(AL,v(u,18.819,15.182),X*.036,Y*.811,-Z)
for u in (-5.93,-2.99,0.,2.99,5.93):
    beam(AL,v(u,19.51,14.393),v(u,17.932,15.286),X*.068,Z*.081)
    beam(DARK,v(u,19.19,15.18),v(u,17.954,15.22),X*.087,Z*.082)
    panel(PAINT,v(u,17.946,15.23),X*.128,Z*.098,-Y)
# The open loggia has a deep rolled sill and raking steel gussets at
# column pairs. Narrow dark seals let the glass meet the parapet.
sweep([(18.05,12.127,AL),(17.747,12.109,DARK),(17.656,12.017,AL),
       (17.729,11.905,AL),(18.346,11.825,AL),(19.587,11.84,None)])
sweep([(18.966,8.416,AL),(18.387,8.406,AL),(18.182,8.354,DARK),
       (18.157,8.278,AL),(18.504,8.208,None)])
for sign in (-1,1):
    root=v(sign*6.12,19.644,8.428)
    tip=v(sign*5.354,17.969,11.865)
    edge=v(sign*6.383,17.969,11.865)
    brace=v(sign*6.167,18.636,10.471)
    beam(AL,root,tip,X*.108,Y*.087)
    beam(AL,root,edge,X*.088,Y*.099)
    beam(DARK,brace,tip,X*.061,Y*.092)
    panel(PAINT,root+Z*.14-Y*.18,X*.235,Z*.182,-Y)
    for side in (-1,1):
        panel(DARK,root+Z*.136-Y*.19+X*(.116*side),X*.04,Z*.04,-Y)
    for u in (sign*5.753,sign*6.182):
        # Deep aluminium cheek at the balcony return.
        beam(AL,v(u,19.76,8.435),v(u,19.76,11.815),X*.064,Y*.244)
        beam(DARK,v(u,19.492,8.44),v(u,19.492,11.817),X*.048,Y*.022)
    for j in range(6):
        h=10.73+j*.182
        p=v(sign*4.862,19.844,h)
        panel(PAINT,p,X*.608,Y*.078+Z*.051,-Y+Z)
# A continuous row of inclined timing panes, each with a double reveal
# under the floor slab and a metal shoe at the bottom.
for j in range(8):
    c=v(-5.04+1.44*j,17.804,7.598)
    panel(GLASS,c,X*.689,Z*.198-Y*.045,-Y-Z*.23)
    panel(DARK,c-Z*.182+Y*.016,X*.685,Z*.068,-Y)
    for s in (-1,1):
        beam(AL,c+X*(s*.677)-Z*.244+Y*.04,c+X*(s*.677)+Z*.228-Y*.069,
             X*.026,Y*.061)
for u in (-5.2,-2.6,0.,2.6,5.2):
    # Raised folded sheets on the curved parapet, visible from pit rooftop.
    a=v(u,18.48,15.815)
    b=v(u,20.19,15.848)
    c=v(u,21.87,15.334)
    beam(AL,a,b,X*.034,Z*.046)
    beam(AL,b,c,X*.034,Z*.046)
finish("PitTerrace")

# Workshop pair. A tapered guide post, recessed number-board hood, amber
# signal and flexible air feed on each door. The opening stays accessible.
for side in (-1,1):
    jamb=side*2.61
    beam(AL,v(jamb,19.393,.208),v(jamb,19.393,3.89),X*.068,Y*.162,True)
    beam(DARK,v(jamb,19.207,.288),v(jamb,19.207,3.597),X*.05,Y*.026)
    for i in range(3):
        panel(PAINT,v(jamb,19.171,.398+.767*i),X*.053,Z*.038,-Y)
    beam(RED,v(jamb,19.298,.214),v(jamb,19.298,.718),X*.088,Y*.167,True)
    beam(AL,v(side*2.322,19.755,4.882),v(side*2.322,19.206,5.427),X*.052,Z*.074)
sweep([(19.816,5.613,AL),(19.237,5.661,AL),(19.074,5.617,PAINT),
       (19.065,5.524,DARK),(19.127,5.437,AL),(19.44,5.366,None)],-2.805,2.805)
sweep([(19.784,4.028,DARK),(19.435,4.006,AL),(19.325,3.951,AL),
       (19.328,3.88,DARK),(19.492,3.831,AL),(19.78,3.813,None)],-2.497,2.497)
for u in (-1.913,1.913):
    a=v(u,19.593,3.805)
    panel(PAINT,a,X*.427,Y*.088,-Z)
    panel(AL,a-Y*.094,X*.45,Z*.029,-Y)
finish("Garage",(-3.,0,0))

# Aligned roller shutter edges, preserving the existing vision ports.
for j in range(12):
    z=.437+j*.277
    if 1.55<z<2.27:
        continue
    sweep([(20.427,z+.112,AL),(20.393,z+.072,DARK),(20.389,z+.044,AL),
           (20.438,z+.007,None)],-2.108,2.108)
for sign in (-1,1):
    u=sign*2.305
    beam(AL,v(u,20.318,.282),v(u,20.318,3.762),X*.062,Y*.116,True)
    for j in range(4):
        panel(DARK,v(u,20.187,.47+j*.924),X*.05,Z*.037,-Y)
finish("Shutter",(-3.,0.,0.))

# The two gables face the arriving driver and the exit of the pit lane.
# Wrap the stepped spectator end with sloping coping and an external
# steel frame. The matching control-building return leaves the sign clear.
for k in range(10):
    y=-16.90-3.*k
    h=1.9+k*2.65 if k<3 else 11.36+(k-3)*2.29
    rise = 2.65 if k<2 else 4.16 if k==2 else 2.29
    left=v(7.364,y+1.5,h+.191)
    right=v(7.364,y-1.5,h+rise+.191)
    beam(AL,left,right,X*.271,Z*.119)
    if k in (0,9):
        panel(AL,left if k==0 else right,X*.271,Z*.119,Y*(1 if k==0 else -1))
    # Close the sawtooth behind the diagonal beam. The outer corner of
    # each wedge coincides with the next panel's leading shoe.
    a=v(7.071,y+1.5,h-.416)
    b=v(7.071,y-1.5,h-.416)
    quad(GLASS,a,b,b+Z*(rise+.377),a+Z*.377,X)
    beam(RED,left-Z*.237,right-Z*.237,X*.273,Z*.085)
    beam(PAINT,v(7.128,y+1.4,.06),left,X*.155,Y*.074)
    panel(DARK,v(7.028,y,1.207),Y*1.344,Z*.939,X)
    if k<2:
        continue
    # Deep jambs and louvred spandrels on alternating stair landings.
    for r in range(1,8):
        z=r*3.52-.21
        if z>h-.54:
            break
        p=v(7.047,y,z)
        panel(DARK,p,Y*1.366,Z*.43,X)
        beam(AL,p+Z*.43-Y*1.44,p+Z*.43+Y*1.44,Z*.054,X*.318)
        for j in range(4):
            panel(AL,p+X*.119+Z*(.26-j*.165),Y*1.308,X*.093-Z*.063,X+Z)
        if (k+r)%4==0:
            beam(PAINT,p+Y*1.23,p-Y*1.23+Z*2.991,X*.118,Y*.061)
for j in range(9):
    y=20.15+j*1.423
    for lo,hi in ((.197,3.87),(5.94,11.977),(12.60,15.034)):
        a,b=v(7.082,y,lo),v(7.082,y,hi)
        beam(AL,a,b,X*.234,Y*.05,True)
        panel(PAINT,(a+b)*.5+X*.247,Y*.045,Z*((hi-lo)*.5),X)
    for h in (6.293,7.921,11.724,14.994):
        p=v(7.214,y,h)
        panel(DARK,p,Y*.692,Z*.108,X)
        panel(AL,p+Z*.115,Y*.702,X*.367,Z)
for y in (20.955,23.84,26.654,29.477):
    p=v(7.043,y,2.026)
    panel(GLASS,p,Y*1.247,Z*1.591,X)
    panel(AL,p+X*.061,Y*1.217,Z*.081,X)
    for side in (-1,1):
        beam(PAINT,p+X*.102+Y*(side*.142)-Z*.87,p+X*.102+Y*(side*.142)+Z*.281,
             X*.026,Y*.037)
finish("EndFrame", (13.,0.,0.))

# Geometry comes back out of Blender, including shared topology and
# material assignments. All points are quantised to whole millimetres.
def packed(lines, rows, n):
    for i in range(0,len(rows),n):
        lines.append("        " + "".join(rows[i:i+n]))


lines = ["// Generated by Tools/Blender/StraightArchitecture.py. Millimetres.",
         "namespace StraightBake", "{",
         "    struct FNode { int32 X,Y,Z; };",
         "    struct FFace { unsigned short A,B,C,D,Finish; };"]
for name, obj in modules.items():
    data = obj.data
    assert len(data.vertices) < 2048
    lines.append(f"    constexpr FNode {name}Nodes[]={{")
    packed(lines,["{%d,%d,%d},"%(round(p.co.x*1000),round(-p.co.y*1000),round(p.co.z*1000))
                  for p in data.vertices],4)
    lines.append("    };")
    lines.append(f"    constexpr FFace {name}Faces[]={{")
    packed(lines,["{%d,%d,%d,%d,%d},"%(*p.vertices,p.material_index) for p in data.polygons],5)
    lines.append("    };")
lines.extend(["}", ""])
text = "\n".join(lines)
if "--check" in sys.argv:
    assert TARGET.read_text(encoding="utf-8") == text, "Rebake straight modules"
else:
    TARGET.write_text(text,encoding="utf-8",newline="\n")
    STUDIO.parent.mkdir(exist_ok=True,parents=True)
    # A linked display of three typical bays. End frames can be isolated
    # together with the relevant cap. Aperture sizes are set by the track.
    for key in ("Garage","Shutter"):
        twin=modules[key].copy()
        twin.location.x=3
        scene.collection.objects.link(twin)
    for obj in list(scene.objects):
        if obj.name=="EndFrame":
            continue
        for offset in (-13.,13.):
            other=obj.copy()
            other.location.x+=offset
            scene.collection.objects.link(other)
    # Context for the editable modules. The existing supports and slabs
    # live in the C++ scene and remain outside the exported arrays.
    context=bpy.data.collections.new("Context | existing slabs and backing")
    scene.collection.children.link(context)
    def datum(name,centre,half,finish):
        bpy.ops.mesh.primitive_cube_add(size=2.,location=centre)
        block=bpy.context.object
        block.name=name
        block.scale=half
        block.data.materials.append(palette[finish])
        for collection in list(block.users_collection):
            collection.objects.unlink(block)
        context.objects.link(block)
    datum("Slab over garage",(0,-25.08,7.3),(19.49,6.72,1.1),AL)
    datum("Loggia enclosure",(0,-26,10.25),(19.46,5.85,1.85),GLASS)
    datum("Commentary storey",(0,-25.31,13.84),(19.46,4.04,1.15),GLASS)
    datum("Deck",(0,-25.1,12.2),(19.49,7.4,.19),AL)
    datum("Pit roof",(0,-24.4,15.06),(19.49,5.88,.108),AL)
    for u in (-13.,0.,13.):
        datum("Workshop back",(u,-27.9,3.3),(6.45,4.1,3.3),DARK)
        datum("Door head",(u,-20.13,5.105),(6.45,.26,1.16),DARK)
        for shift in (-6.,0.,6.):
            datum("Jamb",(u+shift,-19.9,2.82),(.27,.235,2.84),AL)
        for shift in (-3.,3.):
            datum("Insulated shutter",(u+shift,-20.54,2.1),(2.51,.09,1.86),GLASS)
        # Match the rake of the first 13 m panel around an open lantern.
        for k in range(32):
            def rim(j,inner,top):
                ang=j*math.pi/16
                x,y=math.cos(ang),math.sin(ang)
                r=4.34 if inner else 6.5/max(abs(x),abs(y))
                d=6.5+r*y
                h=(27.4+13.02*d/40.6) if top else (26.33+11.07*d/40.6)
                return v(u+r*x,-13.4-d,h)
            for top in (False,True):
                quad(AL,rim(k,0,top),rim(k+1,0,top),rim(k+1,1,top),rim(k,1,top),Z if top else -Z)
            quad(RED,rim(k,1,0),rim(k+1,1,0),rim(k+1,1,1),rim(k,1,1),
                 v(u,-19.9,28.)-rim(k,1,0))
        for d,e in ((13,26),(26,40.6)):
            a=v(u,-13.4-d,26.33+11.07*d/40.6)
            b=v(u,-13.4-e,26.33+11.07*e/40.6)
            quad(AL,a-X*6.5,a+X*6.5,b+X*6.5,b-X*6.5,-Z)
            top_a=v(u,-13.4-d,27.4+13.02*d/40.6)
            top_b=v(u,-13.4-e,27.4+13.02*e/40.6)
            quad(AL,top_a-X*6.5,top_a+X*6.5,top_b+X*6.5,top_b-X*6.5,Z)
        for sign in (-1,1):
            if u*sign>0:
                edge=X*(u+6.5*sign)
                quad(AL,edge+v(0,-13.4,26.33),edge+v(0,-54,37.4),
                     edge+v(0,-54,40.42),edge+v(0,-13.4,27.4),X*sign)
                panel(RED,edge+v(0,25.82,4.86)+X*(.41*sign),Y*6.13,Z*.876,X*sign)
                panel(DARK,edge+v(0,25.82,3.1)+X*(.29*sign),Y*6.15,Z*3.18,X*sign)
        beam(AL,v(u,-51.4,0),v(u,-51.4,37.),X*.62,Y*.62)
        # Block in the two rakes under the new soffit to make the light
        # wells and the termination at the end frame legible in elevation.
        for j in range(21):
            is_upper=j>=7
            h=11.56+(j-7)*1.14 if is_upper else 1+j*.66
            d=26.15+(j-7)*1.48 if is_upper else 16+j*1.45
            p=v(u,-d,h)
            rise=1.14 if is_upper else .66
            run=.742 if is_upper else .724
            beam(AL,p-X*6.478-Z*rise*.5,p+X*6.478-Z*rise*.5,Y*run,Z*(rise*.5))
            for i in range(20):
                q=p+X*((i-9.5)*.571)
                colour=(RED,GOLD,PAINT,RED)[(j//4+(i+int(u))//8)%4]
                panel(colour,q+Z*.168,X*.257,Y*.32,Z)
                panel(colour,q-Y*.31+Z*.37,X*.257,Z*.211+Y*.035,Y)
        panel(GLASS,v(u,-25.38,8.0),X*6.487,Z*3.29,Y)
        panel(DARK,v(u,-46.,13.53),X*6.487,Z*13.53,Y)
        for j in range(10):
            h=1.9+j*2.65 if j<3 else 11.36+(j-3)*2.29
            panel(GLASS,v(u+6.485,-16.9-j*3,h*.5),Y*1.496,Z*(h*.5),X)
        for j in range(12):
            d=.27+3.12*j
            a=v(u-6.25,-13.4-d,26.33+11.07*d/40.6)
            b=a-Y*3.12+Z*(11.07*3.12/40.6)
            beam(AL,a,b-Z*(.27+.043*d),X*.06,Z*.091)
            beam(DARK,a-Z*(.27+.043*d),b-Z*(.27+.043*(d+3.12)),X*.084,Z*.085)
    panel(DARK,v(0.,0.,0.),X*20.55,Y*54.,Z)
    for d in (-8.,8.,10.,17.):
        panel(PAINT,v(0,d,.018),X*20.55,Y*.097,Z)
    for d in (-7.,7.):
        beam(AL,v(-19.49,d,.412),v(19.49,d,.412),Y*.115,Z*.412,True)
    finish("Soffit datum")
    soffit=modules["Soffit datum"]
    scene.collection.objects.unlink(soffit)
    context.objects.link(soffit)
    for o in scene.objects:
        if o.name.startswith("Lantern"):
            # Apply the depth gradient only to the Blender display instance.
            o.location.z=26.33+11.07*6.5/40.6
            o.rotation_euler.x=math.atan(11.07/40.6)
            o.scale.y=4.34/math.cos(o.rotation_euler.x)
    bpy.ops.object.light_add(type="SUN", rotation=(.65,1.03,-.17))
    bpy.context.object.data.energy=3.0
    scene.world=bpy.data.worlds.new("Courtyard skylight")
    scene.world.color=(.36,.47,.65)
    if bpy.app.version < (5,0,0):
        scene.world.use_nodes=True
    sky=scene.world.node_tree.nodes.get("Background")
    sky.inputs["Color"].default_value=(.65,.76,.93,1.)
    sky.inputs["Strength"].default_value=.72
    bpy.ops.object.camera_add(location=(79.,-13.,10.))
    scene.camera=bpy.context.object
    scene.camera.data.lens=23
    scene.camera.rotation_euler=(Vector((0.,7.,16.))-scene.camera.location).to_track_quat("-Z","Y").to_euler()
    for area in bpy.context.screen.areas:
        if area.type=="VIEW_3D":
            area.spaces.active.region_3d.view_perspective="CAMERA"
            area.spaces.active.shading.color_type="MATERIAL"
            area.spaces.active.overlay.show_overlays=False
    bpy.context.preferences.filepaths.save_version=0
    bpy.ops.wm.save_as_mainfile(filepath=str(STUDIO),compress=True)
print("PASS: Shanghai straight bay geometry")
