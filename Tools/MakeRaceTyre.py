"""Build only the live contact-patch material, via UE's PythonScript commandlet."""
import unreal as u

m = u.MaterialEditingLibrary
folder = '/Game/Finishes'
name = 'M_RaceTyre'
path = folder+'/'+name
if u.EditorAssetLibrary.does_asset_exist(path):
    mat = u.load_asset(path)
    assert isinstance(mat, u.Material)
    m.delete_all_material_expressions(mat)
else:
    mat = u.AssetToolsHelpers.get_asset_tools().create_asset(name, folder, u.Material, u.MaterialFactoryNew())
assert mat
mat.set_editor_property('shading_model', u.MaterialShadingModel.MSM_DEFAULT_LIT)


def node(kind, x, y, **props):
    n = m.create_material_expression(mat, getattr(u, 'MaterialExpression'+kind), x, y)
    for key, value in props.items():
        n.set_editor_property(key, value)
    return n


def scalar(label, value, y):
    return node('ScalarParameter', -1360, y, parameter_name=label, default_value=value)


def link(n, prop):
    assert m.connect_material_property(n, '', getattr(u.MaterialProperty, 'MP_'+prop)), prop


sources = dict(
    TreadUV=node('TextureCoordinate', -1360, -630),
    Scars=node('VertexColor', -1360, -420),
    Layer=scalar('Layer', 3., -200),
    Wet=scalar('RainAmount', 0., -15),
    Grain=scalar('Grain', 0., 190),
    Cured=scalar('Cured', 0., 390),
    Debris=scalar('Debris', 0., 590),
    Seed=scalar('TreadSeed', 0., 790),
    WidthCM=scalar('WidthCM', 15.25, 990),
)

# Ring-local UV coordinates are lateral cm and revolutions. Noise periods
# divide a revolution exactly. Suppress frequencies above the pixel footprint.
common = """
struct FTreadTexture
{
    float Hash(float2 i, float period)
    {
        i.y=frac(i.y/period)*period;
        float3 h=frac(i.xyx*float3(.1091,.1067,.0973));
        h+=dot(h,h.yzx+31.31);
        return frac((h.x+h.z)*h.y);
    }
    float Noise(float2 p,float fx,float fy)
    {
        float2 q=p*float2(fx,fy);
        float2 i=floor(q),a=frac(q);
        a=a*a*(3.-2.*a);
        return lerp(lerp(Hash(i,fy),Hash(i+float2(1.,0.),fy),a.x),
                    lerp(Hash(i+float2(0.,1.),fy),Hash(i+1.,fy),a.x),a.y)-.5;
    }
};
FTreadTexture n;
float2 uv=TreadUV+float2(Seed*17.7,Seed*.21);
float2 filterWidth=fwidth(TreadUV)*float2(1.,226.19467);
float px=max(filterWidth.x,filterWidth.y);
float micro=saturate(1.65-px*5.);
float mid=saturate(1.48-px*1.45);
float broad=saturate(1.65-px*.49);
float shoulder=smoothstep(.69,1.03,abs(TreadUV.x)/WidthCM);
float wear=saturate(Scars.r);
float locked=saturate(Scars.g);
float blister=saturate(Scars.b);
float brokenIn=smoothstep(.005,.122,wear);
float patch=n.Noise(uv,.33,43.)*broad;
float2 curved=uv+float2(.13*patch,0.);
float ribbons=n.Noise(curved,1.88,9.)*mid;
float weave=n.Noise(curved+float2(.087*sin(uv.y*69.11504),0.),4.28,33.)*micro;
float roughChip=n.Noise(uv,1.8,239.)*mid;
float pock=smoothstep(.21,.43,roughChip+.46*patch)*blister;
float scuff=smoothstep(.14,.45,.8*roughChip+.63*ribbons+.53*weave)*saturate(Grain+wear*.72);
float gap=0.;
if(Layer>3.1)
{
    float width=abs(TreadUV.x)*15.25/WidthCM;
    float arc=TreadUV.y*36.-width*.092;
    float fw=min(.25,.5*fwidth(arc));
    float slot=1.-smoothstep(.065-fw,.105+fw,abs(frac(arc)-.5));
    float blur=min(.65,.48*fwidth(width));
    float drain=1.-smoothstep(.32-blur,.57+blur,abs(width-4.7));
    float lateral=slot*step(1.,width)*saturate(1.3-3.*fw);
    float deep=step(3.26,Layer)*(1.-smoothstep(.32-blur,.55+blur,abs(width-8.9)));
    gap=(1.-smoothstep(12.,13.5,width))*max(drain,max(lateral,deep))*saturate(1.4-.68*px);
}
"""

colour = common + """
// Polished rub-in gives way to torn, heat-aged carbon black. The thin
// circumferential mould seam disappears on the first sustained scrub.
float mold=(1.-smoothstep(.025,.15+filterWidth.x,abs(TreadUV.x)))*(1.-brokenIn)*mid;
float mill=n.Noise(uv,5.37,837.)*micro;
float drag=n.Noise(uv,.52,187.)*mid;
float tear=saturate(.78*wear+.56*Grain+.57*locked);
float tracked=sin(TreadUV.x*2.78+.97*patch)*.5+.5;
float polish=brokenIn*(1.-wear*.75)*(1.-.9*tear)*tracked;
float3 rubber=lerp(float3(.011,.012,.0145),float3(.025,.0245,.024),wear);
rubber*=1.+.24*patch+.34*ribbons+.26*weave+.2*mill+.24*roughChip
        +.25*shoulder*brokenIn+tear*(.55*drag+.49*ribbons)+.11*Cured;
rubber+=float3(.009,.008,.007)*mold+float3(.027,.023,.019)*scuff;
rubber=lerp(rubber,float3(.035,.030,.026)*(1.+.61*drag+.46*patch),locked);
rubber*=1.-.73*pock-.18*polish;
float dust=saturate(Debris*(.37+1.1*roughChip+.61*patch+.17*shoulder));
rubber+=dust*float3(.097,.074,.038);
float rough=.51+.093*brokenIn+.15*wear+.12*Cured+.14*Grain+.21*locked
          +.10*shoulder+.14*ribbons+.105*weave+.132*roughChip+.18*scuff-.19*polish;
rough=lerp(rough,.19+.17*scuff+.15*wear,.78*Wet);
return float4(max(.001,rubber*(1.-.24*Wet)*(1.-.88*gap)),clamp(lerp(rough,.84,gap),.14,.98));
"""

normal = common + """
float2 grain=float2(weave,roughChip);
float depth=.15+.25*wear+.39*Grain+.19*locked;
float2 slope=grain*depth+float2(.084*ribbons,.13*patch);
slope+=float2(ribbons,roughChip)*(.43*scuff-.55*pock);
slope*=(1.-.68*Wet)*(1.-.62*gap);
return normalize(float3(slope,1.));
"""


def custom(code, desc, y, output):
    pins = []
    for key in sources:
        pin = u.CustomInput()
        pin.set_editor_property('input_name',key)
        pins.append(pin)
    expression = node('Custom',-810,y,inputs=pins,code=code,output_type=output,desc=desc)
    for key, value in sources.items():
        assert m.connect_material_expressions(value,'',expression,key), key
    return expression


coat = custom(colour, 'Tread carbon, moulding, abrasion and drainage', -310, u.CustomMaterialOutputType.CMOT_FLOAT4)
for alpha, prop, y in [(False,'BASE_COLOR',-200),(True,'ROUGHNESS',-20)]:
    mask = node('ComponentMask',-370,y,r=not alpha,g=not alpha,b=not alpha,a=alpha)
    assert m.connect_material_expressions(coat,'',mask,'')
    link(mask,prop)
link(custom(normal, 'Tread grain relief', 310, u.CustomMaterialOutputType.CMOT_FLOAT3),'NORMAL')
link(scalar('Specular',.25,1190),'SPECULAR')
assert u.EditorAssetLibrary.save_loaded_asset(mat,False)
u.log('SHANGHAI M_RaceTyre saved with vertex wear, lock and blister masks')
