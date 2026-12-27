"""Author one-shot Niagara effects in UE 5.9. Run as an editor Python commandlet.
The installed DirectionalBurstLightweight template supplies the emitter layout.
Local velocities, particle counts, lifetime, material and forces are project data.
"""
import unreal as u

lib = u.EditorAssetLibrary
m = u.MaterialEditingLibrary
factory = u.AssetToolsHelpers.get_asset_tools()
folder = '/Game/ContactFX'
lib.make_directory(folder)

smoke = """
struct FSmokeField {
    float rand2(float2 p) {
        float3 v=frac(p.xyx*float3(.11,.097,.089));
        v+=dot(v,v.yxz+21.78);
        return frac((v.x+v.y)*v.z);
    }
    float sample2(float2 p) {
        float2 i=floor(p), f=frac(p); f=f*f*(3.-2.*f);
        return lerp(lerp(rand2(i),rand2(i+float2(1,0)),f.x),
          lerp(rand2(i+float2(0,1)),rand2(i+1.),f.x),f.y);
    }
};
FSmokeField field;
float t=saturate(Age);
float2 q=UV*2.-1.;
float growth=.22+.78*sqrt(t);
float2 z=q/growth;
float2 warp=z*2.7+float2(2.*t,2.5*t)+Seed*18.;
float f=field.sample2(warp);
float g=field.sample2(warp.yx*2.1+float2(f-t,f+t));
float h=field.sample2(warp*4.9+g*1.4);
float n=.53*f+.31*g+.16*h;
float a=(1.-smoothstep(.06,.97,length(z)+(.5-n)*.48));
a*=smoothstep(.17,.66,n)*(.31+.69*smoothstep(0.,.095,t))*pow(1.-t,1.45);
float3 shade=lerp(float3(.32,.355,.38),float3(.78,.82,.855),.30+.60*n);
return float4(shade,.55*a);
"""

spark = """
float2 p=abs(UV-.5)*2.;
float t=saturate(Age);
float head=1.-smoothstep(.0,1.,p.y);
float w=(1.-smoothstep(.0,.32+.68*head,p.x));
float glow=pow(max(0.,1.-p.x),2.)*.26;
float3 hot=lerp(float3(41.,21.,4.),float3(7.6,1.32,.095),saturate(t*2.+.16*Seed));
return float4(hot, saturate((w+glow)*head)*(1.-t*t));
"""

def setp(obj, key, value):
    obj.set_editor_property(key, value)

def prop(obj, key):
    return obj.get_editor_property(key)

def material(name, code, metal):
    path = folder+'/'+name
    mat = u.load_asset(path) if lib.does_asset_exist(path) else factory.create_asset(name,folder,u.Material,u.MaterialFactoryNew())
    assert isinstance(mat,u.Material)
    m.delete_all_material_expressions(mat)
    setp(mat,'blend_mode',u.BlendMode.BLEND_ADDITIVE if metal else u.BlendMode.BLEND_TRANSLUCENT)
    setp(mat,'shading_model',u.MaterialShadingModel.MSM_UNLIT)
    setp(mat,'used_with_niagara_sprites',True)
    def node(kind,x,y,**props):
        n=m.create_material_expression(mat,getattr(u,'MaterialExpression'+kind),x,y)
        for k,v in props.items():
            setp(n,k,v)
        return n
    pins=[]
    sources={'UV':'TextureCoordinate','Age':'ParticleRelativeTime','Seed':'ParticleRandom'}
    for key in sources:
        p=u.CustomInput()
        setp(p,'input_name',key)
        pins.append(p)
    result=node('Custom',-850,0,code=code,inputs=pins,output_type=u.CustomMaterialOutputType.CMOT_FLOAT4)
    for i,(key,kind) in enumerate(sources.items()):
        assert m.connect_material_expressions(node(kind,-1210,i*190),'',result,key)
    rgb=node('ComponentMask',-520,0,r=True,g=True,b=True,a=False)
    alpha=node('ComponentMask',-520,200,r=False,g=False,b=False,a=True)
    assert m.connect_material_expressions(result,'',rgb,'')
    assert m.connect_material_expressions(result,'',alpha,'')
    assert m.connect_material_property(rgb,'',u.MaterialProperty.MP_EMISSIVE_COLOR)
    if not metal:
        depth=node('DepthFade',-275,200,fade_distance_default=23.)
        assert m.connect_material_expressions(alpha,'',depth,'Opacity')
        alpha=depth
    assert m.connect_material_property(alpha,'',u.MaterialProperty.MP_OPACITY)
    assert lib.save_loaded_asset(mat,False)
    return mat

def number(v):
    if len(v)==1:
        return str(v[0])
    return '('+','.join(k+'='+str(x) for k,x in zip('XYZ',v))+')'

def dist(obj,key,lo,hi):
    data=prop(obj,key)
    mode=('Uniform' if len(lo)==1 else 'NonUniform')+('Constant' if lo==hi else 'Range')
    values=','.join(str(x) for x in (lo if lo==hi else lo+hi))
    data.import_text('(Mode='+mode+',Min='+number(lo)+',Max='+number(hi)+',ChannelConstantsAndRanges=('+values+'))')
    setp(obj,key,data)

def make(name,mat,metal):
    path=folder+'/'+name
    if lib.does_asset_exist(path):
        system=u.load_asset(path)
    else:
        base=u.load_asset('/Niagara/DefaultAssets/Templates/Systems/DirectionalBurstLightweight')
        system=factory.duplicate_asset(name,folder,base)
    assert system
    emitters=[x for x in u.ObjectIterator() if x.get_outer()==system and x.get_class().get_name()=='NiagaraStatelessEmitter']
    assert len(emitters)==1
    emitter=emitters[0]
    system.modify()
    emitter.modify()
    mods={x.get_class().get_name().split('_')[-1]:x for x in prop(emitter,'modules')}
    for key in ['ScaleSpriteSizeBySpeed','ScaleColor','ShapeLocation']:
        setp(mods[key],'module_enabled',False)
    init=mods['InitializeParticle']
    vel=mods['AddVelocity']
    setp(vel,'velocity_type',u.NSM_VelocityType.LINEAR)
    setp(vel,'coordinate_space',u.NiagaraCoordinateSpace.LOCAL)
    if metal:
        dist(init,'lifetime_distribution',[.065],[.28])
        dist(init,'sprite_size_distribution',[.55,6.],[1.95,34.])
        dist(vel,'linear_velocity_distribution',[1450.,-390.,58.],[5400.,390.,493.])
        dist(mods['GravityForce'],'gravity_distribution',[0.,0.,-981.],[0.,0.,-981.])
        dist(mods['Drag'],'drag_distribution',[1.2],[3.3])
    else:
        dist(init,'lifetime_distribution',[.49],[1.38])
        dist(init,'sprite_size_distribution',[87.,68.],[246.,172.])
        dist(init,'sprite_rotation_distribution',[-36.],[36.])
        dist(vel,'linear_velocity_distribution',[85.,-92.,65.],[815.,92.,235.])
        dist(mods['GravityForce'],'gravity_distribution',[0.,0.,37.],[0.,0.,37.])
        dist(mods['Drag'],'drag_distribution',[2.4],[4.6])
    info=prop(emitter,'spawn_infos')[0]
    amount=14 if metal else 6
    info.import_text('(Type=Burst,SpawnTime=0.,bEnabled=True,Amount=(Mode=UniformConstant,Min=%d,Max=%d))'%(amount,amount))
    setp(emitter,'spawn_infos',[info])
    box=prop(emitter,'fixed_bounds')
    box.import_text('(Min=(X=-1610,Y=-1610,Z=-220),Max=(X=1610,Y=1610,Z=500),IsValid=True)')
    setp(emitter,'fixed_bounds',box)
    renderer=prop(emitter,'renderer_properties')[0]
    renderer.modify()
    setp(renderer,'material',mat)
    setp(renderer,'alignment',u.NiagaraSpriteAlignment.VELOCITY_ALIGNED if metal else u.NiagaraSpriteAlignment.UNALIGNED)
    assert lib.save_loaded_asset(system,False)
    u.log('MARK saved '+path+' '+prop(emitter,'spawn_infos')[0].export_text()[:270])
    u.log('MARK speed '+prop(vel,'linear_velocity_distribution').export_text()[:210])

make('NS_SkidJet',material('M_HotFilament',spark,True),True)
make('NS_TreadHaze',material('M_ShearSmoke',smoke,False),False)
