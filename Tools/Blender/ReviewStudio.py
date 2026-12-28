import sys
from pathlib import Path
import subprocess
import runpy
import bpy
import numpy as np
from mathutils import Vector, Matrix

root=Path(__file__).resolve().parents[2]
work=root/'.local/v70'
out=root/'Art/Cars'
args=sys.argv[sys.argv.index('--')+1:]
if '--mesh-dir' in args:
    work=Path(args[args.index('--mesh-dir')+1]).resolve()
names=[arg for arg in args if arg in ('RB20','W15','SF24')]
if not names:
    raise ValueError('Specify at least one of RB20, W15, SF24')
if '--check' in args:
    out=work/'review-check'
out.mkdir(parents=True,exist_ok=True)
# Import the mesh reader with an empty list so its quick-view loop stays idle.
sys.argv=['Studio.py','--']
studio=runpy.run_path(str(root/'Tools/Blender/Studio.py'))
assemble=studio['assemble']
assemble.__globals__['WORK']=work
try:
    commit=subprocess.check_output(['git','rev-parse','HEAD'],cwd=root,text=True,stderr=subprocess.DEVNULL).strip()
except (OSError, subprocess.CalledProcessError):
    commit='workspace'
coats={'RB20':(.346,.346),'W15':(.766,.196),'SF24':(.675,.227)}
labels={'Enamel':'车身漆','Twill':'碳纤维','Stripe':'饰带','Alloy':'合金','Aperture':'开口与凹槽',
        'Helmet':'头盔','Visor':'面罩','Halo':'Halo 防护架','Mirror':'镜片','Flash':'色块','Plate':'号码',
        'Lamp':'尾灯','Print':'涂装','Helmet print':'头盔图案','Beading':'胶条','Pad':'座舱内衬',
        'Belt':'安全带','Release':'快拆扣','Slick':'胎侧','Forging':'轮辋','Hub':'轮毂','Compound':'胎标',
        'Crown':'受载胎冠','Backing':'卡钳背板','Casting':'卡钳','Retainer':'固定扣','Brake disc':'刹车盘',
        'Bell':'盘帽','Drilling':'散热孔','Carbon':'导流翼','Halo stripe':'Halo 饰线','Halo print':'Halo 印字','Hydraulics':'液压杆'}
def group(parent,name,color):
    coll=bpy.data.collections.new(name)
    coll.color_tag=color
    parent.children.link(coll)
    return coll

def matrix_points(ob):
    flat=np.empty(3*len(ob.data.vertices),dtype=np.float32)
    ob.data.vertices.foreach_get('co',flat)
    return flat.reshape(-1,3)+np.asarray(ob.location)

def retarget(ob,point):
    ob.rotation_euler=(Vector(point)-ob.location).to_track_quat('-Z','Y').to_euler()

def build(name):
    bpy.ops.wm.read_factory_settings(use_empty=True)
    bpy.context.preferences.filepaths.save_version=0
    assemble(name)
    scene=bpy.context.scene
    scene.name=name+' · v37 审模'
    scene['source_revision']=commit
    scene['model_space']='metres, X nose, Y left, Z up'
    scene['purpose']='Static geometry inspection with Blender materials. Not an Unreal capture.'
    scene.unit_settings.system='METRIC'
    scene.unit_settings.scale_length=1.
    scene.unit_settings.length_unit='METERS'
    scene.render.engine='CYCLES'
    scene.cycles.samples=16
    scene.cycles.use_denoising=True
    scene.cycles.max_bounces=4
    scene.cycles.diffuse_bounces=1
    scene.cycles.glossy_bounces=2
    scene.render.resolution_x=1920
    scene.render.resolution_y=1080
    scene.render.resolution_percentage=100
    scene.render.filepath='//'+name+'-Review.png'
    scene.render.image_settings.file_format='PNG'
    scene.view_settings.view_transform='AgX'
    scene.view_settings.look='AgX - Medium High Contrast'
    scene.world=bpy.data.worlds.new('中性环境 · Neutral fill')
    scene.world.color=(.14,.16,.2)
    model=next(c for c in scene.collection.children if c.name.startswith(name))
    model.name='01 · '+name+' 整车'
    model.color_tag='COLOR_05'
    body=group(model,'01 · 车身与空气动力学','COLOR_05')
    cabin=group(model,'02 · 座舱与车手','COLOR_04')
    drs=group(model,'03 · DRS 与执行器','COLOR_03')
    running=group(model,'04 · 车轮与制动','COLOR_02')
    legs=['FL 左前','FR 右前','RL 左后','RR 右后']
    hubs=[group(running,leg,'COLOR_02') for leg in legs]
    views=group(scene.collection,'02 · 审模相机','COLOR_06')
    studio_set=group(scene.collection,'03 · 棚灯和地面','COLOR_07')
    objs=list(model.objects)
    assert len(objs)==75
    points=np.concatenate([matrix_points(o) for o in objs])
    assert abs(float(points[:,2].min()))<.00015
    triangles=sum(len(o.data.polygons) for o in objs)
    for obj in objs:
        part,label=obj.name.split(' | ',1)
        label=label.split('.')[0]
        target=body
        if part in ['DRS','Actuator']:target=drs
        if part=='Linkage':target=running
        if label in {'Helmet','Visor','Helmet print','Beading','Pad','Belt','Release','Halo','Halo print','Halo stripe','Mirror'}:target=cabin
        if part[-1].isdigit():target=hubs[int(part[-1])]
        obj['component']=part
        obj['finish']=label
        obj['source']='ShanghaiCar::BuildCar'
        obj.name=part+' · '+('悬挂连杆' if part=='Linkage' else labels.get(label,label))
        obj.data.name=obj.name
        mat=obj.data.materials[0]
        mat.name=name+' · '+label
        if label in {'Enamel','Stripe','Flash','Twill','Halo','Carbon','Plate','Print','Alloy'}:
            weight,rough=coats[name]
            if label in {'Twill','Halo','Carbon'}:weight,rough=.428,.265
            if label in {'Plate','Print'}:weight,rough=.321,.304
            if label=='Alloy':weight,rough=.06,.287
            p=mat.node_tree.nodes.get('Principled BSDF')
            p.inputs['Coat Weight'].default_value=weight
            p.inputs['Coat Roughness'].default_value=rough
        target.objects.link(obj)
        model.objects.unlink(obj)
    for i,coll in enumerate(hubs):
        crown=next(o for o in coll.objects if o['finish']=='Crown')
        co=matrix_points(crown)
        assert abs(float(co[:,2].min()))<.00015
        pivot=Vector((1.84 if i<2 else -1.56,.805 if i%2==0 else -.805,float(co[:,2].max())-.36))
        for o in coll.objects:
            o.data.transform(Matrix.Translation(-pivot))
            o.location=pivot
            o['axle']=legs[i]
    # Translation-only pivot change leaves the registered geometry in place.
    placed=np.concatenate([matrix_points(o) for o in objs])
    assert np.max(np.abs(points-placed))<2.e-6
    def lamp(label,location,target,watts,w,h,color):
        data=bpy.data.lights.new(label,'AREA')
        data.energy=watts
        data.shape='RECTANGLE'
        data.color=color
        data.size=w
        data.size_y=h
        ob=bpy.data.objects.new(label,data)
        studio_set.objects.link(ob)
        ob.location=location
        retarget(ob,target)
        ob.hide_select=True
    lamp("01 · 顶部柔光",(-.6,-1.,5.),(0,0,0),510,6,.91,(1.,.98,.95))
    lamp("02 · 轮廓光",(-1,3.,2.45),(0,0,.4),580,5,.43,(.70,.84,1.))
    lamp("03 · 侧面补光",(.25,-3.9,1.9),(0,0,.36),320,5.,1.3,(.88,.94,1.))
    lamp("04 · 前翼补光",(4,.28,3.),(1.,0,.15),360,2.,2.,(1.,.86,.73))
    floor=bpy.data.meshes.new('地面')
    floor.from_pydata([(-28,-28,0),(28,-28,0),(28,28,0),(-28,28,0)],[],[(0,1,2,3)])
    surface=studio['surface']('Basalt',(.052,.059,.071),0,.41,.08,False)
    floor.materials.append(surface)
    plate=bpy.data.objects.new('地面 · 视口中隐藏',floor)
    studio_set.objects.link(plate)
    plate.location.z=-.00005
    plate.hide_select=True
    bpy.context.view_layer.update()
    plate.hide_set(True)
    def cam(n,label,location,target,lens=65,ortho=False,frame=False):
        title=f'{n:02d} · {label}'
        data=bpy.data.cameras.new(title)
        camera=bpy.data.objects.new(title,data)
        views.objects.link(camera)
        camera.location=location
        retarget(camera,target)
        data.lens=lens
        data.clip_start=.008
        data.clip_end=120
        data.display_size=.10
        data.passepartout_alpha=.87
        data.sensor_fit='HORIZONTAL'
        data.sensor_width=36.
        if ortho:
            data.type='ORTHO'
            data.ortho_scale=6.25
        if frame:
            R=np.array(camera.rotation_euler.to_matrix())
            view=(points-np.array(location))@R
            proj=view[:,:2]/-view[:,2,None]
            aspect=16./9.
            width,height=np.ptp(proj,axis=0)
            data.lens=min(.87*36./width,.83*36./(aspect*height))
            mid=.5*(proj.min(0)+proj.max(0))
            data.shift_x=mid[0]*data.lens/36.
            data.shift_y=mid[1]*data.lens/36.
        marker=scene.timeline_markers.new(title,frame=n)
        marker.camera=camera
        return camera
    lead=cam(1,'整车前 3∕4',(6.30,-9.15,3.01),(.04,0,.51),frame=True)
    cam(2,'正侧视图',(.075,-9.,.613),(.075,0,.613),ortho=True)
    cam(3,'侧箱进气与下切',(2.05,-2.78,.91),(.176,-.580,.493),79)
    cam(4,'右前轮接地',(2.96,-2.06,.48),(1.84,-.787,.303),60)
    cam(5,'座舱与镜座',(.48,-2.58,1.46),(-.237,-.203,.702),69)
    cam(6,'尾翼与扩散器',(-4.43,2.81,1.05),(-1.96,0,.456),53)
    scene.camera=lead
    scene.frame_start=1
    scene.frame_end=6
    scene.frame_set(1)
    for ob in bpy.context.selected_objects:ob.select_set(False)
    bpy.context.view_layer.objects.active=None
    for screen in bpy.data.screens:
        for area in screen.areas:
            if area.type!='VIEW_3D':continue
            space=area.spaces.active
            space.clip_start=.003
            space.clip_end=120.
            space.lens=56.
            space.overlay.show_extras=False
            space.overlay.show_relationship_lines=False
            space.overlay.show_axis_x=False
            space.overlay.show_axis_y=False
            space.overlay.show_floor=False
            space.overlay.show_cursor=False
            if screen.name=='Layout':
                space.overlay.show_overlays=False
                space.show_gizmo=False
                space.camera=lead
                space.shading.type='SOLID'
                space.shading.light='STUDIO'
                space.shading.studio_light='paint.sl'
                space.shading.color_type='MATERIAL'
                space.shading.background_type='VIEWPORT'
                space.shading.background_color=(.105,.115,.135)
                space.shading.show_cavity=True
                space.shading.cavity_type='SCREEN'
                space.shading.curvature_ridge_factor=.48
                space.shading.curvature_valley_factor=.73
                space.shading.show_specular_highlight=True
                space.shading.show_object_outline=False
                space.region_3d.view_rotation=lead.rotation_euler.to_quaternion()
                space.region_3d.view_location=(.04,0.,.51)
                space.region_3d.view_distance=5.96
                space.region_3d.view_perspective='CAMERA'
                space.region_3d.view_camera_zoom=17.
    text=bpy.data.texts.new('00 · 审模说明.txt')
    text.write(f'''极速之境   /   {name}   /   v37 静态审模
这份文件供检查游戏网格与曲面接缝。车辆来自项目主树 {commit[:10]} 的生成器。
整车共 {len(objs)} 个网格，{triangles:,} 个三角形。单位为米，X 朝车头，Y 朝车手左侧，Z 向上。

时间轴的第 1 至 6 帧切换固定检查机位。按左右方向键切换，按小键盘 0 退出相机视图。
1  整车前 3/4     2  正侧视图    3  侧箱与底板入口
4  右前轮接地     5  座舱与镜座    6  尾翼与扩散器

轮胎处于平地静载状态，使用模拟器默认 800 kg 配置、22 psi 初始胎压，磨损与滑移均为零。
轮胎接地点为 Z=0，四角的局部原点移至对应轮轴。不要把分帧机位当作行驶动画。
模型采用三角网格和分裂法线。Panel metres 保存部分车身的曲面展开坐标。涂装与车身共用游戏导出参数，近似还原至 Blender 着色器。
打开时使用实体视图和材质颜色。灯光和地面供自行预览，无法再现 UE 的实时光照、镜面视频与湿膜效果。
几何依据项目造型拟合，未按车队 CAD 数据验证。无外链、无实时物理绑定。
''')
    text.use_fake_user=True
    bpy.context.view_layer.update()
    path=out/(name+'.blend')
    print('Saving',path,'lens',lead.data.lens,'shift',lead.data.shift_x,lead.data.shift_y,flush=True)
    assert 'FINISHED' in bpy.ops.wm.save_as_mainfile(filepath=str(path),compress=True)
    if '--check' not in args:
        scene.render.filepath=str(out/(name+'.png'))
        bpy.ops.render.render(write_still=True)

for model_name in names:
    build(model_name)
