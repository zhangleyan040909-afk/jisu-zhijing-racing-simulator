"""Install the Blender low-sky field on the moving car and venue receivers.
Run after MakeRoad15 and MakeCoachwork. The extra input controls UE's
ambient occlusion only. It must not tint base colour or attenuate headlights.
"""
import os
import unreal as u

ed = u.MaterialEditingLibrary
folder='/Game/Finishes'
path=folder+'/T_LowSky'
if not u.EditorAssetLibrary.does_asset_exist(path):
    filename=os.path.join(u.Paths.convert_relative_path_to_full(u.Paths.project_dir()),
                          '.local','texture-source','T_LowSky.tga')
    if not os.path.isfile(filename):
        raise RuntimeError('Run Tools/Blender/LowSky.py first')
    task=u.AssetImportTask()
    for k,v in dict(filename=filename,destination_path=folder,automated=True,save=True).items():
        task.set_editor_property(k,v)
    u.AssetToolsHelpers.get_asset_tools().import_asset_tasks([task])
tex=u.load_asset(path)
assert tex and tex.blueprint_get_size_x()==512 and tex.blueprint_get_size_y()==512
tex.set_editor_property('srgb',False)
tex.set_editor_property('compression_settings',u.TextureCompressionSettings.TC_BC7)
assert u.EditorAssetLibrary.save_loaded_asset(tex,False)
code="""
// Sample at world metres, independent of vehicle UV, heading and time.
// The texture border is open sky. A roof does not occlude itself.
float2 local=Receiver.xy/140800.;
float2 uv=saturate(.5+local);
float4 env=Texture2DSample(Shelter,ShelterSampler,uv);
float3 n=Facing.xyz;
float side=lerp(env.r,env.g,saturate(.5+.5*n.y));
float above=lerp(side,env.b,saturate(n.z));
float available=saturate(.22+.78*above+.155*env.a);
float rise=1.-smoothstep(320.,920.,Receiver.z);
return lerp(1.,available,rise);
"""
for name in ('M_Coachwork','M_RaceTyre','M_Surface'):
    mat=u.load_asset(folder+'/'+name)
    assert mat
    label='Shanghai lateral skylight'
    old=next((node for node in ed.get_material_expressions(mat)
              if isinstance(node,u.MaterialExpressionCustom) and node.get_editor_property('desc')==label),None)
    if not old:
        ao=u.MaterialProperty.MP_AMBIENT_OCCLUSION
        assert ed.get_material_property_input_node(mat,ao) is None, name+' has an unrelated AO path'
        old=ed.create_material_expression(mat,u.MaterialExpressionCustom,-420,2250)
        old.set_editor_property('desc',label)
        old.set_editor_property('output_type',u.CustomMaterialOutputType.CMOT_FLOAT1)
        pins=[]
        wires={}
        for i,(key,kind) in enumerate([('Receiver','WorldPosition'),('Facing','PixelNormalWS'),('Shelter','TextureObject')]):
            n=ed.create_material_expression(mat,getattr(u,'MaterialExpression'+kind),-930,2150+i*200)
            if key=='Shelter':
                n.set_editor_property('texture',tex)
                n.set_editor_property('sampler_type',u.MaterialSamplerType.SAMPLERTYPE_LINEAR_COLOR)
            pin=u.CustomInput()
            pin.set_editor_property('input_name',key)
            pins.append(pin)
            wires[key]=n
        old.set_editor_property('inputs',pins)
        for k,n in wires.items():
            assert ed.connect_material_expressions(n,'',old,k)
        assert ed.connect_material_property(old,'',ao)
    old.set_editor_property('code',code)
    assert u.EditorAssetLibrary.save_loaded_asset(mat,False)
    u.log('SHANGHAI LowSky '+name)
