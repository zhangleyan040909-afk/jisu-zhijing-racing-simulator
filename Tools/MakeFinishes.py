"""Run with the UE PythonScript commandlet. The finished materials are cooked as regular assets."""
import unreal as u
m = u.MaterialEditingLibrary
tools = u.AssetToolsHelpers.get_asset_tools()
directory = '/Game/Finishes'

def create(name, model):
    global mat
    path = directory+'/'+name
    mat = tools.create_asset(name,directory,u.Material,u.MaterialFactoryNew())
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

code = """
// All three noise scales are world locked, in centimetres, including across
// individual road quads. Suppress detail as it crosses a pixel's footprint.
struct FShanghaiAggregate
{
    float Hash(float2 x)
    {
        float3 s = frac(float3(x.xyx)*float3(.1031,.1030,.0973));
        s += dot(s,s.yzx+33.33);
        return frac((s.x+s.y)*s.z);
    }
    float Grain(float2 x)
    {
        float2 i=floor(x), t=frac(x);
        t=t*t*(3.-2.*t);
        return lerp(lerp(Hash(i),Hash(i+float2(1,0)),t.x),
                    lerp(Hash(i+float2(0,1)),Hash(i+1.),t.x),t.y)-.5;
    }
};
FShanghaiAggregate n;
float2 p = Coords;
float px = max(length(ddx(p)),length(ddy(p)));
float2 q = float2(.8*p.x-.6*p.y,.6*p.x+.8*p.y);
float fine = (n.Hash(floor(q*1.4))-.5)*saturate(1.55-px*1.1);
float3 c = Tint.rgb;
float r = BaseRough;
if(Layer>.5 && Layer<1.5)
{
    float stone = n.Grain(p*.33)*saturate(1.4-px*.19);
    float pebbles=n.Grain(q*.117)*saturate(1.32-px*.073);
    float pores=smoothstep(.23,.44,stone-.4*pebbles)*saturate(1.35-px*.18);
    float patch = n.Grain(q*.0064);
    float seams = n.Grain(p*.025);
    float coarse = n.Grain(q*.0018);
    float polish = saturate((Layer-1.)*4.);
    float puddles = smoothstep(-.18,.28,patch+.24*seams+.35*coarse+.11*pebbles);
    float wet = saturate(RainAmount*(.56+.74*puddles+.18*polish));
    float tint = 1.+.159*coarse+.19*patch+.104*seams+.44*stone+.54*fine+.205*pebbles-.22*pores;
    // Paint aggregate wears away in occasional small chips; skid marks have
    // a polished, less diffuse finish, instead of large solid black strips.
    float paint = smoothstep(.15,.65,max(max(c.r,c.g),c.b));
    float chips = smoothstep(.39,.56,stone+.28*fine+.33*seams);
    float reflectance = lerp(tint,1.+.09*patch+.12*stone-.55*chips,paint);
    float grit=smoothstep(.28,.49,pebbles+.52*seams)*saturate(1.1-px*.055);
    c *= max(.32,reflectance)*(1.-.48*wet)*(1.+polish*.12*patch);
    c += (1.-paint)*(.009+.019*grit)*float3(.84,.77,.67)*(1.-wet);
    r = lerp(r+.14*stone+.09*fine+.10*patch-.09*polish,.145+.22*(1.-puddles)+.13*pebbles,wet);
} else if(Layer>1.5 && Layer<2.5) {
    float2 tow=float2(p.x+p.y,p.x-p.y)*2.2;
    float parity=step(.5,frac((floor(tow.x)+floor(tow.y))*.5));
    float lane=lerp(tow.x,tow.y,parity);
    float weave=(.42-1.48*abs(frac(lane)-.5)+.09*sin(6.283*lane*4.)+.22*parity)*saturate(1.32-px*2.65);
    c *= 1.+.84*weave;
    r += .17*weave;
} else if(Layer>2.5 && Layer<3.5) {
    float scrub=n.Grain(p*1.65)*saturate(1.-px*.55);
    c *= 1.+.30*fine+.14*scrub;
    r += .08*fine+.07*scrub;
    if (Layer>3.1) {
        // Circumference wraps exactly at 36 rows. Y is 0..1 revolution.
        float width=abs(p.x);
        float repeat=p.y*36.-width*.092;
        float sweep=abs(frac(repeat)-.5);
        float heavy=step(3.26,Layer);
        float edge=1.-smoothstep(12.,13.5,width);
        float footprint=min(.25,.5*fwidth(repeat));
        float slot=1.-smoothstep(.065-footprint,.105+footprint,sweep);
        float blur=min(.65,.48*fwidth(p.x));
        float drain=1.-smoothstep(.32-blur,.57+blur,abs(width-4.7));
        float lateral=slot*step(1.,width)*saturate(1.3-3.*footprint);
        float cuts=max(drain,max(lateral,heavy*(1.-smoothstep(.32-blur,.55+blur,abs(width-8.9)))));
        float depth=edge*cuts*saturate(1.4-.68*px);
        c*=1.-.88*depth;
        r=lerp(r-.17,.85,depth);
    }
} else if(Layer>3.5) {
    float facets = n.Grain(p*.19)*saturate(1.28-px*.11);
    float flecks = n.Grain(q*float2(.42,.062))*saturate(1.28-px*.10);
    float tufts = n.Grain(p*.034);
    float bank = n.Grain(q*.0037);
    c *= 1.+.42*fine+.52*facets+.20*tufts+.24*bank;
    if (Layer<4.5) {
        float crown=n.Grain(p*.013);
        float blades=n.Grain(float2(q.x*.19,q.y*.052))*saturate(1.32-px*.095);
        c *= float3(1.+.48*bank+.17*tufts,1.+.12*tufts,1.-.18*bank)*(1.+.32*flecks+.28*blades+.21*crown);
        c += float3(.012,.010,.002)*smoothstep(.17,.45,tufts+.42*blades);
        if (Layer>4.15) {
            // A second scale breaks up flat canopy silhouettes in side light.
            float leaves=n.Grain(float2(q.x*.075,q.y*.143)) * saturate(1.34-px*.05);
            float clusters=n.Grain(p*.023+tufts*.42);
            float tips=smoothstep(.08,.49,.82*leaves+.75*clusters+.22*bank);
            c *= .78+.59*leaves+.57*clusters+.34*tips;
            c += float3(.036,.057,.009)*tips;
            r -= .11*tips;
        }
        c *= 1.-.24*RainAmount;
        r -= .19*RainAmount;
    } else {
        c *= 1.+.62*facets+.46*flecks;
    }
} else {
    c *= 1.+.024*fine;
}
return float4(c,saturate(r));
"""
# Avoid deleting rooted expressions in a commandlet. Keep existing graph links.
surface_path=directory+'/M_Surface'
if u.EditorAssetLibrary.does_asset_exist(surface_path):
    mat=u.load_asset(surface_path)
    nodes=[e for e in m.get_material_expressions(mat) if isinstance(e,u.MaterialExpressionCustom)]
    nodes=[e for e in nodes if e.get_editor_property('desc')!='Shanghai material detail']
    if len(nodes)!=1:
        raise RuntimeError("Surface graph changed, expected one custom node")
    nodes[0].set_editor_property("code",code)
    save()
else:
    create('M_Surface',u.MaterialShadingModel.MSM_DEFAULT_LIT)
    inputs = {
        'Tint':node('VectorParameter',-1100,-500,parameter_name='Color',default_value=u.LinearColor(.15,.15,.15,1)),
        'Coords':node('TextureCoordinate',-1100,-180),
        'Layer':scalar('Layer',0,0), 'RainAmount':scalar('RainAmount',0,190),
        'BaseRough':scalar('Roughness',.55,370)
    }
    # UV units are centimetres. Grid noise and mottling are attenuated with pixel footprint.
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
# Feed filtered tangent-space detail to the PBR lighting pass, without
# replacing the graph on rerun. Materials without a layer retain flat normals.
def micro_normal(asset, mark, kind):
    global mat
    mat=u.load_asset(directory+'/'+asset)
    expressions=m.get_material_expressions(mat)
    existing=[e for e in expressions if isinstance(e,u.MaterialExpressionCustom) and e.get_editor_property('desc')==mark]
    if existing:
        expr=existing[0]
    else:
        pins=[]
        for key in ['P','Kind']:
            pin=u.CustomInput()
            pin.set_editor_property('input_name',key)
            pins.append(pin)
        expr=node('Custom',-410,1090,inputs=pins,output_type=u.CustomMaterialOutputType.CMOT_FLOAT3)
        expr.set_editor_property('desc',mark)
        assert m.connect_material_expressions(node('TextureCoordinate',-890,1040),'',expr,'P')
        assert m.connect_material_expressions(scalar('Layer',kind,1240),'',expr,'Kind')
        output(expr,'NORMAL')
    expr.set_editor_property('code',"""
float2 xy=P;
float span=max(length(ddx(xy)),length(ddy(xy)));
float2 q=floor(xy*1.4);
float3 k=frac(float3(q.xyx)*float3(.1031,.1030,.0973));
k+=dot(k,k.yzx+33.33);
float2 grain=frac((k.xx+k.yz)*k.zy)-.5;
float2 slope=grain*.017;
if(Kind>.5 && Kind<1.5) {
    slope=grain*.32;
} else if(Kind>1.5 && Kind<2.5) {
    float2 tow=float2(xy.x+xy.y,xy.x-xy.y)*2.2;
    float flip=step(.5,frac((floor(tow.x)+floor(tow.y))*.5));
    slope=float2(1.,1.-2.*flip)*sin(6.283*lerp(tow.x,tow.y,flip))*.095*saturate(1.15-3.8*span);
} else if (Kind>2.5 && Kind<3.5) {
    slope=grain*.112;
} else if (Kind>3.5) {slope=grain*.22;}
return normalize(float3(slope*saturate(1.22-span*1.5),1.));
""")
    save()

if not u.EditorAssetLibrary.does_asset_exist(directory+'/M_RearView'):
    create('M_RearView',u.MaterialShadingModel.MSM_UNLIT)
    sample=node('TextureSampleParameter2D',-400,0,parameter_name='ViewFeed',texture=u.load_asset('/Engine/EngineResources/DefaultTexture'))
    output(sample,'EMISSIVE_COLOR')
    save()
if not u.EditorAssetLibrary.does_asset_exist(directory+'/M_Coachwork'):
    create('M_Coachwork',u.MaterialShadingModel.MSM_CLEAR_COAT)
    output(node('VectorParameter',-640,-200,parameter_name='Color',default_value=u.LinearColor(.2,.2,.2,1)),'BASE_COLOR')
    output(scalar('Roughness',.24,0),'ROUGHNESS')
    output(scalar('Metallic',.36,180),'METALLIC')
    if hasattr(u.MaterialProperty,'MP_CUSTOM_DATA_0'):
        output(scalar('Coat',.91,360),'CUSTOM_DATA_0')
        output(scalar('Polish',.105,540),'CUSTOM_DATA_1')
    save()
micro_normal('M_Surface','Shanghai material detail',0.)
micro_normal('M_Coachwork','Shanghai paint detail',0.)

# The procedural mesh stores a signed local residual and an integer 512 cm
# tile index in UV0 and UV1. Recombine after interpolation in full precision.
# Tyres supply the unwrapped UV0 and the default zero UV1.
def world_uv(asset):
    global mat
    mat=u.load_asset(directory+'/'+asset)
    exprs=m.get_material_expressions(mat)
    mark='Shanghai split coordinates'
    combine=next((e for e in exprs if isinstance(e,u.MaterialExpressionAdd)
                  and e.get_editor_property('desc')==mark),None)
    if not combine:
        local=node('TextureCoordinate',-1850,510,coordinate_index=0)
        blocks=node('TextureCoordinate',-1850,720,coordinate_index=1)
        scale=node('Multiply',-1570,710,const_b=512.)
        combine=node('Add',-1290,570)
        combine.set_editor_property('desc',mark)
        assert m.connect_material_expressions(blocks,'',scale,'A')
        assert m.connect_material_expressions(local,'',combine,'A')
        assert m.connect_material_expressions(scale,'',combine,'B')
    targets=[e for e in exprs if isinstance(e,u.MaterialExpressionCustom) and e.get_editor_property('desc')!='Shanghai paint finish']
    assert len(targets)==(2 if asset=='M_Surface' else 1)
    for target in targets:
        pin='P' if target.get_editor_property('desc') in ('Shanghai material detail','Shanghai paint detail') else 'Coords'
        assert m.connect_material_expressions(combine,'',target,pin)
    save()

world_uv('M_Surface')
world_uv('M_Coachwork')

# Draw a fine metallic base beneath the continuous clear coat. Use local
# coordinates so the flakes stick to the car and the moving DRS element.
def coach_finish():
    global mat
    mat=u.load_asset(directory+'/M_Coachwork')
    exprs=m.get_material_expressions(mat)
    mark='Shanghai paint finish'
    expr=next((x for x in exprs if isinstance(x,u.MaterialExpressionCustom)
               and x.get_editor_property('desc')==mark),None)
    if not expr:
        def parameter(name):
            return next(x for x in exprs if isinstance(x,(u.MaterialExpressionScalarParameter,u.MaterialExpressionVectorParameter))
                        and str(x.get_editor_property('parameter_name'))==name)
        coords=next(x for x in exprs if isinstance(x,u.MaterialExpressionAdd)
                    and x.get_editor_property('desc')=='Shanghai split coordinates')
        wires={'LocalCM':coords,'Pigment':parameter('Color'),'Finish':parameter('Roughness'),
               'MetalLevel':parameter('Metallic'),'RainFilm':scalar('RainFilm',0.,1700)}
        pins=[]
        for name in wires:
            pin=u.CustomInput()
            pin.set_editor_property('input_name',name)
            pins.append(pin)
        expr=node('Custom',-440,-450,inputs=pins,output_type=u.CustomMaterialOutputType.CMOT_FLOAT4)
        expr.set_editor_property('desc',mark)
        for name,wire in wires.items():
            assert m.connect_material_expressions(wire,'',expr,name)
        for alpha,prop,y in [(False,'BASE_COLOR',-430),(True,'ROUGHNESS',-155)]:
            mask=node('ComponentMask',-218,y,r=not alpha,g=not alpha,b=not alpha,a=alpha)
            assert m.connect_material_expressions(expr,'',mask,'')
            output(mask,prop)
    expr.set_editor_property('code',"""
float2 xy=LocalCM;
float footprint=max(length(ddx(xy)),length(ddy(xy)));
float2 lattice=xy*4.2;
float3 v=frac(floor(lattice).xyx*float3(.1231,.1793,.1317));
v+=dot(v,v.yzx+32.13);
float2 seed=frac((v.xx+v.yz)*v.zy);
float speckle=(seed.x-.5)*saturate(1.18-3.1*footprint);
float2 d=frac(lattice)-lerp(.18,.82,seed);
float flake=(1.-smoothstep(.008,.077,dot(d,d)))*smoothstep(.5,.98,seed.y)*saturate(1.12-4.*footprint);
float peel=sin(xy.x*4.1+sin(xy.y*1.53))*sin(xy.y*5.14+sin(xy.x*2.2))*saturate(1.23-footprint*2.2);
float film=saturate(RainFilm);
float3 pigment=Pigment.rgb*(1.+.055*peel+(.075+.23*MetalLevel)*speckle);
pigment+=float3(.135,.148,.158)*flake*(.31+MetalLevel);
float rough=Finish+.024*peel+.08*speckle-.095*flake;
return float4(pigment*(1.-.096*film),clamp(rough*(1.-.35*film),.095,.58));
""")
    save()

coach_finish()
