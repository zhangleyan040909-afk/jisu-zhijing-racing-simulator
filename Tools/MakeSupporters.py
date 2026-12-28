"""Only refresh the existing M_Supporters graph. Run in UE PythonScript."""
import unreal as u

m = u.MaterialEditingLibrary
mat = u.load_asset('/Game/Finishes/M_Supporters')
assert mat
nodes = m.get_material_expressions(mat)
offset, = (n for n in nodes if isinstance(n, u.MaterialExpressionCustom)
           and 'Motion.' in n.get_editor_property('code'))
pins = list(offset.get_editor_property('inputs'))
known = {str(pin.get_editor_property('input_name')) for pin in pins}
assert {'Clock', 'Motion'} <= known
links = {}
for key in ('Gesture', 'GuestPosition', 'CrowdCar'):
    if key in known:
        continue
    y = 750 + 270 * len(links)
    if key == 'Gesture':
        source = m.create_material_expression(mat, u.MaterialExpressionTextureCoordinate, -1370, y)
        source.set_editor_property('coordinate_index', 2)
    elif key == 'GuestPosition':
        source = m.create_material_expression(mat, u.MaterialExpressionWorldPosition, -1370, y)
        source.set_editor_property('world_position_shader_offset',
                                   u.WorldPositionIncludedOffsets.WPT_EXCLUDE_ALL_SHADER_OFFSETS)
    else:
        source = m.create_material_expression(mat, u.MaterialExpressionVectorParameter, -1370, y)
        source.set_editor_property('parameter_name', key)
        source.set_editor_property('default_value', u.LinearColor(0., 0., 0., 0.))
    links[key] = source
    pin = u.CustomInput()
    pin.set_editor_property('input_name', key)
    pins.append(pin)
if links:
    offset.set_editor_property('inputs', pins)
for key, source in links.items():
    assert m.connect_material_expressions(source, '', offset, key)

motion = """
// UV3: continuous seat phase and height-weighted sway in centimetres.
// UV2: signed head radius vector, or gesture family and arm weight.
// CrowdCar: player XY in world centimetres and positive ground speed (m/s).
float phase = Motion.x;
float beat = Clock*1.57-phase;
float3 rest = Motion.y*float3(.44*sin(beat),.38*cos(beat),.21*sin(Clock*2.14+2.*phase));
[branch] if(all(Gesture.xy==0.)) return rest;
float role = abs(Gesture.x);
float2 radius = role<32. ? Gesture.xy : float2(0.,0.);
float2 delta = (CrowdCar.xy-GuestPosition.xy+radius)*.01;
float proximity = (1.-smoothstep(28.,94.,length(delta)))*smoothstep(2.,13.,CrowdCar.z);
[branch] if(role<32.) {
    // Rotate about a common neck pivot. Filter the direction at the
    // crossover so the yaw remains finite at minimum lateral distance.
    float turn = -.52*delta.x*rsqrt(135.+dot(delta,delta))*clamp(delta.y*.11,-1.,1.);
    float s = turn*proximity+.045*sin(Clock*.87+phase);
    float c = sqrt(1.-s*s);
    return rest+float3((c-1.)*radius+s*float2(-radius.y,radius.x),0.);
}
float weight = Gesture.y;
float pulse = saturate(.36+.54*sin(.78*Clock-phase)+.66*proximity);
float handed = sign(Gesture.x);
[branch] if(role<96.) {
    // Hands holding a phone lift together; the phone stays level.
    rest.z += weight*(.86*sin(beat*.5)+3.20*proximity);
    rest.x += weight*.72*sin(beat)*pulse;
} else if(role<160.) {
    // Close the palms by less than their initial separation.
    rest.x -= handed*weight*pulse*(.65+.93*cos(Clock*13.2-2.*phase));
    rest.z += weight*pulse*.48*sin(Clock*6.6-phase);
} else {
    rest.x += handed*weight*pulse*3.61*sin(Clock*5.1-3.*phase);
    rest.z += weight*pulse*(1.9+1.43*cos(Clock*3.14+phase));
    rest.y += weight*pulse*1.19*sin(beat*2.);
}
return rest;
"""
offset.set_editor_property('code', motion)
assert u.EditorAssetLibrary.save_loaded_asset(mat, False)
u.log('SHANGHAI M_Supporters: UV2 gestures, UV3 sway and CrowdCar tracking')
