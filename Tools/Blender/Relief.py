"""Blender 5.2. Bake Anting relief from the approved filtered DSM grid.
Work in metres with X forward, Y to the left, positive Z up.
The exported grid is blended to the course corridor and foundations by UE.
"""
import math,bpy
from pathlib import Path
from mathutils import Vector
root=Path(__file__).resolve().parents[2]
src=root/'.local/world100'
bpy.ops.wm.read_factory_settings(use_empty=True)
scene=bpy.context.scene
scene.unit_settings.system='METRIC'
scene['Source']=(root/'Content/Survey/Attribution.txt').read_text(encoding='utf-8')
def mesh(name,vertices,faces,color):
    geom=bpy.data.meshes.new(name)
    geom.from_pydata(vertices,[],faces)
    if geom.validate(verbose=True):raise RuntimeError(name)
    geom.update()
    obj=bpy.data.objects.new(name,geom)
    scene.collection.objects.link(obj)
    mat=bpy.data.materials.new(name)
    mat.diffuse_color=(*color,1.)
    geom.materials.append(mat)
    for p in geom.polygons:p.use_smooth=True
    print(name,len(geom.vertices),len(geom.polygons))
    return obj
rows=[[float(k) for k in r.split()] for r in (src/'dsm.dat').read_text().splitlines()]
verts=[((x-48)*24.,(38-y)*24.,z) for y,r in enumerate(rows) for x,z in enumerate(r)]
faces=[(i,i+97,i+98,i+1) for i in range(96*97) if i%97<96]
base=mesh('01 | Anting filtered surface before grading',verts,faces,(.14,.235,.088))
assert len(base.data.vertices)==9409 and min(p.normal.z for p in base.data.polygons)>.95
heights=[round(p.co.z*100) for p in base.data.vertices]
assert max(heights)<320 and min(heights)>-180
header="""// Anting DSM, relative centimetres. Generated with Tools/Blender/Relief.py.
// produced using Copernicus WorldDEM-30 © DLR e.V. 2010-2014 and © Airbus Defence and Space GmbH 2014-2018 provided under COPERNICUS by the European Union and ESA; all rights reserved.
static constexpr short AntingRelief[97][97]={
"""
for i in range(97):
    header+='    {'+','.join(map(str,heights[97*i:97*(i+1)]))+'},\n'
(root/'Source/Shanghai/Sim/AntingGround.inl').write_text(header+'};\n',encoding='utf8',newline='\n')
# Display the course independently. Hide the ungraded surface to inspect
# the full metre-by-metre ribbon without the effects of civil grading.
data=[tuple(map(float,r.split())) for r in (src/'axes.dat').read_text().splitlines()]
if len(data)!=5451 or len(data[0])!=8:raise ValueError("Centreline --bed required")
for number,(l,r,col,name) in enumerate([(-1,1,(.095,.101,.109),'Asphalt'),(-1.17,-1,(.41,.38,.32),'Left shoulder'),(1,1.17,(.41,.38,.32),'Right shoulder')]):
    verts=[];faces=[]
    for s,x,y,a,z,w,b,g in data:
        j=len(verts);k=(j+2)%(2*len(data))
        for d in (l*w,r*w):
            verts.append((x-math.sin(a)*d,-y-math.cos(a)*d,z+b*d))
        faces.append((j,j+1,k+1,k))
    ob=mesh('0%d | '%(number+2)+name,verts,faces,col)
    ob.show_in_front=True
    if min(p.normal.z for p in ob.data.polygons)<.96:raise ValueError(name)
bpy.ops.object.light_add(type='SUN',location=(360,-810,415))
sun=bpy.context.object
sun.rotation_euler=(.79,.02,-.76)
sun.data.energy=3.3
bpy.ops.object.camera_add(location=(-800,890,1830))
cam=bpy.context.object
cam.data.clip_end=8000.
cam.data.lens=32.
cam.rotation_euler=(Vector((15.,-300.,1.))-cam.location).to_track_quat('-Z','Y').to_euler()
scene.camera=cam
for area in bpy.context.screen.areas:
    if area.type=='VIEW_3D':
        view=area.spaces.active
        view.shading.color_type='MATERIAL'
        view.clip_end=8000.
        view.region_3d.view_distance=1320.
        view.region_3d.view_location=Vector((15.,-300.,1.))
bpy.context.preferences.filepaths.save_version=0
bpy.ops.wm.save_as_mainfile(filepath=str(src/'Relief.blend'),compress=True)
