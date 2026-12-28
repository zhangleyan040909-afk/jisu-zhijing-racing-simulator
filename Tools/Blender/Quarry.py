"""Shanghai wearing course, 2.56 m periodic relief and UE packed surface map.
Blender 5.2, no external scans. Run from the project root with -b -t 2 -P.
BGRA on disk. R/G hold tangent slope, B exposed stone and A binder/repair age.
"""
from pathlib import Path
import struct
import sys
import bpy
import numpy as np

root = Path(__file__).resolve().parents[2]
dest = root / '.local' / 'texture-source'
dest.mkdir(parents=True, exist_ok=True)
asset = root / 'Art' / 'World100' / 'Quarry.blend'
check = '--check' in sys.argv
N = 1024
rng = np.random.default_rng(45104)
y, x = np.indices((N, N), dtype=np.float32)/N


def field(cells, rows=None):
    """Wrap lattice indexes before interpolation, including at lap-seam UVs."""
    rows = rows or cells
    u, v = x*cells, y*rows
    i, j = u.astype(int), v.astype(int)
    u, v = u-i, v-j
    u, v = u*u*(3-2*u), v*v*(3-2*v)
    f = rng.uniform(-1., 1., (rows, cells)).astype(np.float32)
    return (((1-u)*f[j,i]+u*f[j,(i+1)%cells])*(1-v)
            +((1-u)*f[(j+1)%rows,i]+u*f[(j+1)%rows,(i+1)%cells])*v).astype(np.float32)


def clamp(a):
    return np.clip(a, 0., 1.)


# Split, angular aggregate. Nearest and next-nearest edges define the depth
# of the binder channel. Each piece gets its own tilted top and break colour.
cells = 166
u, v = (x*cells+.19*field(240)), (y*cells+.16*field(225))
i, j = np.floor(u).astype(int), np.floor(v).astype(int)
stones = rng.uniform(-1, 1, (cells,cells,6)).astype(np.float32)
near = np.full(x.shape, 8., np.float32)
second = near.copy()
facet, stone, tilt = (np.zeros_like(x) for _ in range(3))
for dj in (-1, 0, 1):
    for di in (-1, 0, 1):
        a, b, c, d, e, f = np.moveaxis(stones[(j+dj)%cells,(i+di)%cells], -1, 0)
        dx = (u-i-di-.5-.43*a).astype(np.float32)
        dy = (v-j-dj-.5-.43*b).astype(np.float32)
        dist = dx*dx + dy*dy + .29*np.abs(dx*dy)
        pick = dist < near
        second = np.minimum(second, np.maximum(near,dist))
        near = np.minimum(near,dist)
        facet = np.where(pick, c, facet)
        stone = np.where(pick, d, stone)
        tilt = np.where(pick, dx*e+dy*f, tilt)

edge = clamp((second-near)*4.4)
pore = clamp((field(133)+.38*field(354)-.48)*2.5)
age = field(5,10)*.34+field(17,27)*.31+field(48)*.19+field(103)*.16
# Shallow hairline meanders in a periodic tile, not holes in the collision mesh.
crack = np.abs(field(5)+.095*field(51)+.025*field(189))
line = clamp(1.-crack*53.)*clamp((field(6,9)+.18)*2.7)
matrix = clamp(.62+.26*facet+.22*age-.63*pore)
height = (edge*matrix*(1.03+.32*tilt)-.39*pore-.57*line
          +.18*field(331)+.20*field(42)+.09*field(98)) # millimetres
face = clamp(.44+edge*(.13+.24*stone+.085*tilt)-.18*pore-.24*line+.16*age)
binder = clamp(.52+.62*age-.24*line-.15*pore+.085*stone)
# Build authored patch as Blender relief, then sample a periodic central
# difference across its matching boundary at the same metric scale.
bpy.ops.wm.read_factory_settings(use_empty=True)
size = 256
bpy.ops.mesh.primitive_grid_add(x_subdivisions=size, y_subdivisions=size, size=2.56)
obj = bpy.context.object
obj.name = 'Shanghai | exposed aggregate 2.56 m'
mesh = obj.data
coord = np.empty((len(mesh.vertices),3),np.float32)
mesh.vertices.foreach_get('co',coord.ravel())
def lookup(values):
    ix, iy = np.rint((coord[:,:2]/2.56+.5)*N).astype(int).T % N
    return values[(-iy)%N,ix]
coord[:,2] = lookup(height)*.001
mesh.vertices.foreach_set('co',coord.ravel())
colour = lookup(face)*.096+.008
rgba = np.stack((colour*.94,colour,colour*1.06,np.ones_like(colour)),axis=-1)
attr = mesh.color_attributes.new(name='Aggregate', type='FLOAT_COLOR', domain='POINT')
attr.data.foreach_set('color',rgba.astype(np.float32).ravel())
mat = bpy.data.materials.new('Bound mineral')
mat.use_nodes = True
node = mat.node_tree.nodes.new('ShaderNodeVertexColor')
node.layer_name = attr.name
shader = mat.node_tree.nodes.get('Principled BSDF')
mat.node_tree.links.new(node.outputs[0],shader.inputs['Base Color'])
shader.inputs['Roughness'].default_value=.72
obj.data.materials.append(mat)
mesh.update()
assert not mesh.validate() and len(mesh.polygons)>=65000 and np.isfinite(coord).all()
assert len(mesh.vertices)==(size+1)**2
z = coord[:,2].reshape((size+1,size+1))
assert np.array_equal(z[0],z[-1]) and np.array_equal(z[:,0],z[:,-1])
def diff(axis):
    return (np.roll(height,1,axis)-np.roll(height,-1,axis))/(5120./N)
slope = np.stack((diff(1),diff(0)),axis=-1)
assert abs(slope.mean()) < 1e-5 and .02 < slope.std() < .25
packed = np.stack((face,clamp(.5+slope[:,:,1]*1.9),clamp(.5+slope[:,:,0]*1.9),binder),axis=-1)
tga = struct.pack('<BBBHHBHHHHBB',0,0,2,0,0,0,0,0,N,N,32,40)+np.rint(packed*255.).astype('uint8').tobytes()
if check:
    assert (dest/'T_Quarry.tga').read_bytes()==tga
    bpy.ops.wm.open_mainfile(filepath=str(asset),load_ui=False)
    stored = bpy.context.scene.objects[0].data
    data = np.empty_like(coord)
    stored.vertices.foreach_get('co',data.ravel())
    assert np.allclose(data,coord,atol=1e-7)
else:
    (dest/'T_Quarry.tga').write_bytes(tga)
    bpy.context.preferences.filepaths.save_version=0
    bpy.ops.wm.save_as_mainfile(filepath=str(asset),compress=True)
print('QUARRY PASS: 65536 relief quads, %d cells, RMS slope %.4f, %d bytes' % (cells*cells,slope.std(),len(tga)))
