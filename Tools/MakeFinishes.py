"""Run with the UE PythonScript commandlet. The finished materials are cooked as regular assets."""
import unreal as u
m = u.MaterialEditingLibrary
tools = u.AssetToolsHelpers.get_asset_tools()
directory = '/Game/Finishes'

def create(name, model):
    global mat
    path = directory+'/'+name
    mat = u.load_asset(path) if u.EditorAssetLibrary.does_asset_exist(path) else tools.create_asset(name,directory,u.Material,u.MaterialFactoryNew())
    m.delete_all_material_expressions(mat)
    mat.set_editor_property('shading_model',model)

def node(kind, x, y, **settings):
    instance=m.create_material_expression(mat,getattr(u,'MaterialExpression'+kind),x,y)
    for key,value in settings.items():
        instance.set_editor_property(key,value)
    return instance

def output(n, prop, pin=''):
    assert m.connect_material_property(n,pin,getattr(u.MaterialProperty,'MP_'+prop)),prop

def save():
    # The first editor load and UAT cook compile these materials for the target RHI.
    assert u.EditorAssetLibrary.save_loaded_asset(mat,False)
    u.log('SHANGHAI '+mat.get_name())

def scalar(key,value,y):
    return node('ScalarParameter',-1100,y,parameter_name=key,default_value=value)

create('M_Surface',u.MaterialShadingModel.MSM_DEFAULT_LIT)
inputs = {
    'Tint':node('VectorParameter',-1100,-500,parameter_name='Color',default_value=u.LinearColor(.15,.15,.15,1)),
    'Coords':node('TextureCoordinate',-1100,-180),
    'Layer':scalar('Layer',0,0), 'RainAmount':scalar('RainAmount',0,190),
    'BaseRough':scalar('Roughness',.55,370)
}
# UV units are centimetres. Grid noise and mottling are attenuated with pixel footprint.
code = """
float2 p = Coords;
float sizePx = max(length(ddx(p)),length(ddy(p)));
float2 q = floor(p*1.8);
float3 seed = frac(float3(q.xyx)*float3(.1031,.1030,.0973));
seed += dot(seed,seed.yzx+33.33);
float dust = (frac((seed.x+seed.y)*seed.z)-.5)*saturate(1.35-sizePx*.17);
float wave = sin(p.x*.17+p.y*.13)*sin(p.y*.027-p.x*.16);
float3 c = Tint.rgb;
float r = BaseRough;
if(Layer>0.5 && Layer<1.5){
    float pools = .7+.16*sin(.006*p.x+.004*p.y)+.11*sin(.017*p.y-.004*p.x)+.05*wave;
    float wet = saturate(RainAmount*pools*1.23);
    c *= (1+ .61*dust+.046*wave+.032*sin(.035*p.x+.008*p.y))*(1-.38*wet);
    r = saturate(lerp(r,.12,wet)+dust*.19);
} else if(Layer>1.5 && Layer<2.5){
    float weave = sin(16.0*(p.x+p.y))*sin(16.0*(p.x-p.y))*saturate(1-sizePx*2.8);
    c *= 1+.38*weave;
    r += .11*weave;
} else if(Layer>2.5 && Layer<3.5){
    c *= 1+.35*dust+.045*wave;
    r += .1*dust;
} else if(Layer>3.5){
    float blades = sin(.45*p.x+.03*p.y)*sin(.033*p.y+.28*p.x);
    c *= 1+.69*dust+.08*wave+.057*blades+.077*sin(.014*p.y-.004*p.x);
} else {
    c *= 1+.024*dust;
}
return float4(c,saturate(r));
"""
pins=[]
for key in inputs:
    pin=u.CustomInput()
    pin.set_editor_property("input_name",key)
    pins.append(pin)
n=node('Custom',-600,0,inputs=pins,code=code,output_type=u.CustomMaterialOutputType.CMOT_FLOAT4)
for key,expression in inputs.items():
    assert m.connect_material_expressions(expression,'',n,key),key
for selector, prop, y in [(False,'BASE_COLOR',-110),(True,'ROUGHNESS',210)]:
    mask=node('ComponentMask',-300,y,r=not selector,g=not selector,b=not selector,a=selector)
    assert m.connect_material_expressions(n,'',mask,'')
    output(mask,prop)
output(scalar('Metallic',0,560),'METALLIC')
output(scalar('Specular',.42,740),'SPECULAR')
save()
create('M_RearView',u.MaterialShadingModel.MSM_UNLIT)
sample=node('TextureSampleParameter2D',-400,0,parameter_name='ViewFeed',texture=u.load_asset('/Engine/EngineResources/DefaultTexture'))
output(sample,'EMISSIVE_COLOR')
save()
create('M_Coachwork',u.MaterialShadingModel.MSM_CLEAR_COAT)
output(node('VectorParameter',-640,-200,parameter_name='Color',default_value=u.LinearColor(.2,.2,.2,1)),'BASE_COLOR')
output(scalar('Roughness',.24,0),'ROUGHNESS')
output(scalar('Metallic',.36,180),'METALLIC')
if hasattr(u.MaterialProperty,'MP_CUSTOM_DATA_0'):
    output(scalar('Coat',.91,360),'CUSTOM_DATA_0')
    output(scalar('Polish',.105,540),'CUSTOM_DATA_1')
save()
