"""Bake light availability above the road on the project's Shanghai site.
CC BY-SA 4.0 survey derivatives. See Content/Survey/Attribution.txt.
Run in Blender 5.2 background mode, not in the UE interpreter.
"""
from pathlib import Path
from math import  sqrt, sin, cos
from mathutils import Vector
import runpy
import struct
import sys

root = Path(__file__).resolve().parents[2]
scene = runpy.run_path(str(root/'Tools/Blender/AntingSky.py'), init_globals={'RECEIVERS_ONLY':True})
bvh = scene['scene']
tints = scene['reflect']
size = 512
pitch = 2.75 # metres, centred on the starting grid
directions = []
for k in range(40):
    r = sqrt((k+.5)/40.)
    directions.append(Vector((r*cos(k*2.399963),r*sin(k*2.399963),sqrt(1-r*r))))
# Decode: R/G are sky visibility in the two lateral hemifields, B upward
# visibility, A estimated energy returned by the obstructing geometry.
# Normalise each bucket independently so open space stays exactly white.
weights = [sum(v.z for v in directions),sum(max(-v.y,0.) for v in directions),
           sum(max(v.y,0.) for v in directions)]
pixels=bytearray()
hits=0
for j in range(size):
    for i in range(size):
        origin=Vector(((i+.5-256)*pitch,-(j+.5-256)*pitch,1.32))
        left=right=up=returned=0.
        for vec in directions:
            _,normal,index,dist=bvh.ray_cast(origin,vec,60.)
            if index is None:
                continue
            tint=tints[index]
            block=max(0.,1.-dist/60.)*(.46 if tint<0 else 1.)
            up+=block*vec.z
            if vec.y>0:
                left+=block*vec.y
            else:
                right-=block*vec.y
            returned+=block*abs(tint)*abs(normal.dot(vec))
        edge=min(1.,min(i,j,size-1-i,size-1-j)*.125)
        values=[round(255*(1.-edge*d/w)) for d,w in zip((up,right,left),weights)]
        # TGA is BGRA with origin at the top left.
        pixels.extend((*values,min(255,round(255*returned*.1*edge))))
        hits+=up>0.
assert 0<hits<size*size
tga=struct.pack('<BBBHHBHHHHBB',0,0,2,0,0,0,0,0,size,size,32,40)+pixels
out=root/'.local'/'texture-source'/'T_LowSky.tga'
out.parent.mkdir(parents=True,exist_ok=True)
if '--check' in sys.argv:
    assert out.read_bytes()==tga
else:
    out.write_bytes(tga)
print('LowSky PASS',size*size*len(directions),'rays,',hits,'receivers under partial cover')
