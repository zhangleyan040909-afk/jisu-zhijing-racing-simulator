"""Generate the metre-locked microaggregate surface for the deformable trap."""
import unreal as u

lib=u.EditorAssetLibrary
edit=u.MaterialEditingLibrary
name='M_TrapBed'
folder='/Game/Finishes'
path=folder+'/'+name
mat=u.load_asset(path) if lib.does_asset_exist(path) else u.AssetToolsHelpers.get_asset_tools().create_asset(name,folder,u.Material,u.MaterialFactoryNew())
assert isinstance(mat,u.Material)
edit.delete_all_material_expressions(mat)
mat.set_editor_property('shading_model',u.MaterialShadingModel.MSM_DEFAULT_LIT)

# Independent offset per cell. The second closest chip controls crevice
# darkening. Only the coarse, raised stones are separate triangles.
code="""
struct FBallast {
    float3 hash3(float2 key) {
        float3 q=frac(key.xyx*float3(.1231,.1113,.0987));
        q+=dot(q,q.yxz+33.33);
        return frac((q.xxy+q.yzz)*q.zyx);
    }
    float4 grain(float2 q,float px) {
        float2 origin=floor(q),local=frac(q),uv=0.;
        float a=5.,b=5.,tone=0.;
        [unroll] for(int j=-1;j<=1;j++) {
            [unroll] for(int i=-1;i<=1;i++) {
                float2 cell=float2(i,j);
                float3 seed=hash3(origin+cell);
                float2 d=local-cell-(.046+.908*seed.xy);
                float r=dot(d,d)+.049*seed.z;
                if(r<a){b=a;a=r;uv=d;tone=seed.z;}
                else b=min(b,r);
            }
        }
        float border=sqrt(b)-sqrt(a);
        float dome=smoothstep(.006,.186+px*.22,border);
        float light=(.62+.93*tone)*(.55+.5*dome);
        float2 slope=uv*(.71+.47*(1.-dome))+.18*(hash3(origin+floor(local-uv)).xy-.5);
        float fade=1.-smoothstep(.16,1.33,px);
        return float4(slope*fade,lerp(1.,light,fade),fade*(.5-tone));
    }
};
FBallast bed;
float2 p=Tile*512.+Detail;
float w=max(length(ddx(p)),length(ddy(p)));
float2 q=float2(dot(p,float2(.8,.6)),dot(p,float2(-.6,.8)));
float4 a=bed.grain(q*float2(.324,.382),.37*w);
float4 b=bed.grain(p*.916,.916*w);
float2 grad=float2(dot(a.xy,float2(.8,-.6)),dot(a.xy,float2(.6,.8)));
float2 slope=grad+.41*b.xy;
float variation=lerp(a.z,b.z,.245);
float mottled=bed.hash3(floor(p*.194)).x;
float rough=.88+.095*a.w+.04*b.w;
return float4(slope,variation*(.945+.11*mottled),rough);
"""

def node(kind,x,y,**props):
    exp=edit.create_material_expression(mat,getattr(u,'MaterialExpression'+kind),x,y)
    for k,v in props.items():
        exp.set_editor_property(k,v)
    return exp

def wire(a,b,slot):
    assert edit.connect_material_expressions(a,'',b,slot),slot

def output(n,k):
    assert edit.connect_material_property(n,'',getattr(u.MaterialProperty,'MP_'+k)),k

pins=[]
for key in ('Detail','Tile'):
    pin=u.CustomInput()
    pin.set_editor_property('input_name',key)
    pins.append(pin)
field=node('Custom',-940,0,inputs=pins,code=code,output_type=u.CustomMaterialOutputType.CMOT_FLOAT4)
for i,key in enumerate(('Detail','Tile')):
    wire(node('TextureCoordinate',-1220,i*180,coordinate_index=i),field,key)

def mask(y,channels):
    exp=node('ComponentMask',-690,y,**{k:(k in channels) for k in 'rgba'})
    wire(field,exp,'')
    return exp

albedo=node('Multiply',-280,-220)
wire(node('VectorParameter',-690,-415,parameter_name='Color',default_value=u.LinearColor(.241,.189,.138,1.)),albedo,'A')
wire(mask(-190,'b'),albedo,'B')
output(albedo,'BASE_COLOR')
output(mask(0,'a'),'ROUGHNESS')
unit=node('AppendVector',-402,212)
wire(mask(212,'rg'),unit,'A')
wire(node('Constant',-690,378,r=1.),unit,'B')
norm=node('Normalize',-151,212)
wire(unit,norm,'')
output(norm,'NORMAL')
output(node('Constant',-430,52,r=.205),'SPECULAR')
assert lib.save_loaded_asset(mat,False)
u.log('MARK M_TrapBed saved')
