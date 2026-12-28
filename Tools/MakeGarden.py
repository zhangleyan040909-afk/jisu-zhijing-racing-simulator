"""Run in Unreal after MakeLiving. Refresh turf, leaf and grass materials in place."""
import os
import runpy
import unreal as u

project = u.Paths.convert_relative_path_to_full(u.Paths.project_dir())
runpy.run_path(os.path.join(project, 'Tools', 'MakeRoad15.py'))
m = u.MaterialEditingLibrary
link_sward = runpy.run_path(os.path.join(project, 'Tools', 'SwardPins.py'))['link_sward']

# World-space positions exclude the offset itself. Units are metres until
# the final offset, where the procedural mesh stores flex in centimetres.
motion = """
float2 turfXY = FieldPosition.xy*.01;
float sweep = dot(turfXY,float2(.239,.107))-Seconds*1.37;
float gust = .53+.31*sin(sweep)+.16*sin(dot(turfXY,float2(-.071,.143))-Seconds*.73);
float wave = .74*sin(sweep*2.+.24*Flex.x)+.26*sin(Seconds*4.13-2.*Flex.x);
float bend = (.46+.77*gust)*(.78+.57*Moisture)*(.47+.76*wave);
float3 windTravel = float3(bend,.37*bend+.19*cos(sweep-Flex.x),-.12*bend*bend);
if (Cover < .5) return windTravel*Flex.y;
float2 diff = turfXY-Runner.xy;
float2 nose = Bearing.xy;
float2 side = float2(-nose.y,nose.x);
float back = -dot(diff,nose);
float across = dot(diff,side);
float wake = saturate(Runner.z*.020)*saturate(1.-abs(back-5.)*.087);
wake *= saturate(1.-abs(across)/max(1.8,2.3+.22*back)) * saturate(back+2.);
float fold = saturate((.29-abs(abs(across)-.80))*8.)*saturate((2.03-abs(back))*4.)*Bearing.z;
float3 fromPoint = float3(Runner.xy,Bearing.z);
"""
for pt in ('PrintA', 'PrintB', 'PrintC'):
    motion += """
{
    float2 pathXY = MARK.xy-fromPoint.xy;
    float2 ray = turfXY-fromPoint.xy;
    float inv = rsqrt(max(dot(pathXY,pathXY),.0025));
    float2 tangent = pathXY*inv;
    float along = dot(ray,tangent);
    float width = abs(dot(ray,float2(-tangent.y,tangent.x)));
    float lengthMask = saturate(1.+min(along,dot(pathXY,tangent)-along)*3.);
    fold = max(fold,MARK.z*lengthMask*saturate((.28-abs(width-.80))*7.));
    fromPoint = MARK;
}
""".replace('MARK', pt)
motion += """
if(Passing.z>.5){
    float2 offset=turfXY-Passing.xy;
    float2 heading=float2(cos(Passing.z-7.),sin(Passing.z-7.));
    float aft=-dot(offset,heading);
    float left=dot(offset,float2(-heading.y,heading.x));
    float other=saturate(1.-abs(aft-4.)*.122)*saturate(aft+1.5)*
                saturate(1.-abs(left)/max(1.5,2.5+.19*aft));
    windTravel.xy+=heading*other*1.45;
    windTravel.z-=.54*other;
}
if(SwardRect.z>.0){
    float2 st=(turfXY-SwardRect.xy)*SwardRect.z;
    float2 fade=saturate(min(st,1.-st)*12.);
    float crush=Texture2DSampleLevel(SwardMap,SwardMapSampler,saturate(st),0.).r;
    fold=max(fold,crush*fade.x*fade.y);
}
float2 draft = (nose*1.12+side*clamp(across,-1.,1.)*.76)*wake;
float tip = min(1.,Flex.y*1.724);
float3 laid = float3(nose*fold*3.7,-fold*4.1-.86*wake)*tip;
return (windTravel*1.31+float3(draft,0.))*Flex.y*(1.-fold*.92)+laid;
"""


def update(name, uv, clock):
    mat = u.load_asset('/Game/Finishes/' + name)
    nodes = m.get_material_expressions(mat)
    offset, = (n for n in nodes if isinstance(n, u.MaterialExpressionCustom)
               and uv + '.' in n.get_editor_property('code'))
    current = list(offset.get_editor_property('inputs'))
    existing = {str(i.get_editor_property('input_name')) for i in current}
    links = {}
    for key in ('FieldPosition', 'Moisture', 'Cover', 'Runner', 'Bearing', 'PrintA', 'PrintB', 'PrintC', 'Passing'):
        if key in existing:
            continue
        y = 1470+len(links)*220
        if key == 'FieldPosition':
            node = m.create_material_expression(mat, u.MaterialExpressionWorldPosition, -1490, y)
            node.set_editor_property('world_position_shader_offset',
                                     u.WorldPositionIncludedOffsets.WPT_EXCLUDE_ALL_SHADER_OFFSETS)
        else:
            scalar = key in ('Moisture', 'Cover')
            kind = u.MaterialExpressionScalarParameter if scalar else u.MaterialExpressionVectorParameter
            node = m.create_material_expression(mat, kind, -1490, y)
            node.set_editor_property('parameter_name', 'Verge'+key)
            if not scalar:
                node.set_editor_property('default_value', u.LinearColor(0., 0., 0., 0.))
        links[key] = node
        pin = u.CustomInput()
        pin.set_editor_property('input_name', key)
        current.append(pin)
    if links:
        offset.set_editor_property('inputs', current)
    for key, src in links.items():
        assert m.connect_material_expressions(src, '', offset, key)
    link_sward(mat, offset, False)
    offset.set_editor_property('code', motion.replace('Seconds', clock).replace('Flex.', uv+'.'))
    if name == 'M_Spray' and not any(isinstance(n, u.MaterialExpressionTwoSidedSign) for n in nodes):
        # Preserve authored crown normals on back faces, just like solid blades.
        assert mat.get_editor_property('tangent_space_normal')
        sign = m.create_material_expression(mat, u.MaterialExpressionTwoSidedSign, -1270, -1100)
        up = m.create_material_expression(mat, u.MaterialExpressionConstant3Vector, -1270, -950)
        up.set_editor_property('constant', u.LinearColor(0., 0., 1., 1.))
        oriented = m.create_material_expression(mat, u.MaterialExpressionMultiply, -770, -960)
        assert m.connect_material_expressions(up, '', oriented, 'A')
        assert m.connect_material_expressions(sign, '', oriented, 'B')
        assert m.connect_material_property(oriented, '', u.MaterialProperty.MP_NORMAL)
    if name == 'M_GrassBlade':
        # A narrow midrib, mottled sheaths and fine veins. Texture coordinates
        # taper to (.5,1) at the leaf tip. Fade the detail as it goes subpixel.
        detail = next((n for n in nodes if isinstance(n, u.MaterialExpressionCustom)
                       and n.get_editor_property('desc') == 'Leaf lamina'), None)
        if not detail:
            vertex, = (n for n in nodes if isinstance(n, u.MaterialExpressionVertexColor))
            coords = m.create_material_expression(mat, u.MaterialExpressionTextureCoordinate, -1680, -710)
            detail = m.create_material_expression(mat, u.MaterialExpressionCustom, -845, -655)
            detail.set_editor_property('desc', 'Leaf lamina')
            detail.set_editor_property('output_type', u.CustomMaterialOutputType.CMOT_FLOAT3)
            pins = []
            for key in ['BladeTint', 'LeafUV']:
                pin = u.CustomInput()
                pin.set_editor_property('input_name', key)
                pins.append(pin)
            detail.set_editor_property('inputs', pins)
            assert m.connect_material_expressions(vertex, '', detail, 'BladeTint')
            assert m.connect_material_expressions(coords, '', detail, 'LeafUV')
            assert m.connect_material_property(detail, '', u.MaterialProperty.MP_BASE_COLOR)
            gain, = (n for n in nodes if isinstance(n, u.MaterialExpressionMultiply)
                     and abs(n.get_editor_property('const_b')-.72) < .01)
            assert m.connect_material_expressions(detail, '', gain, 'A')
        detail.set_editor_property('code', """
float acrossLeaf = (LeafUV.x-.5)*2.;
float growth = saturate(LeafUV.y);
float width = max(.001,fwidth(acrossLeaf));
float middle = (1.-smoothstep(.025,.11+.3*width,abs(acrossLeaf)))*saturate(1.2-3.*width);
float fibre = sin(43.*acrossLeaf+growth*2.)*saturate(1.-9.*width);
float edge = smoothstep(.60,.99,abs(acrossLeaf));
float sheath = .61+.39*smoothstep(.015,.54,growth);
return BladeTint.rgb*float3(.90,1.02,.89)*sheath*(1.+.255*middle+.081*fibre+.10*edge+.12*acrossLeaf);
""")
    assert u.EditorAssetLibrary.save_loaded_asset(mat, False)
    u.log('SHANGHAI ' + name + ' wind and tyre bend inputs ' + str(len(current)))


update('M_GrassBlade', 'Sway', 'T')
update('M_Spray', 'Twig', 'Clock')
