"""Refresh only the existing M_Coachwork graph with a UE PythonScript commandlet.
MakeFinishes.py builds the graph from scratch and calls this file as its last step.
"""
import unreal as u

ed = u.MaterialEditingLibrary
mat = u.load_asset('/Game/Finishes/M_Coachwork')
assert mat and mat.get_editor_property('shading_model') == u.MaterialShadingModel.MSM_CLEAR_COAT
nodes = ed.get_material_expressions(mat)


def scalar(name, value, y):
    found = next((n for n in nodes if isinstance(n, u.MaterialExpressionScalarParameter)
                  and str(n.get_editor_property('parameter_name')) == name), None)
    if found:
        return found
    node = ed.create_material_expression(mat, u.MaterialExpressionScalarParameter, -330, y)
    node.set_editor_property('parameter_name', name)
    node.set_editor_property('default_value', value)
    return node


def coat_output(name, channel, default):
    # UE exposes MP_CustomData0 as MP_CUSTOM_DATA0 in some builds. Never
    # silently leave the clear-coat or clear-coat roughness pins unconnected.
    prop = next((getattr(u.MaterialProperty, key) for key in
                 ('MP_CUSTOM_DATA' + channel, 'MP_CUSTOM_DATA_' + channel)
                 if hasattr(u.MaterialProperty, key)), None)
    if prop is None:
        raise RuntimeError('No clear-coat pin ' + channel + ' in ' + str(dir(u.MaterialProperty)))
    assert ed.connect_material_property(scalar(name, default, 560 + int(channel) * 180), '', prop)
    u.log('SHANGHAI clear-coat input ' + name + ' -> ' + str(prop))


def custom(label):
    return next(n for n in nodes if isinstance(n, u.MaterialExpressionCustom)
                and n.get_editor_property('desc') == label)


coat_output('Coat', '0', .72)
# The top dielectric film varies over droplets and machining marks. Keep
# the same per-team value exposed to the material instance.
polish = scalar('Polish', .205, 740)
finish = custom('Shanghai paint finish')
normal = custom('Shanghai paint detail')
pins = list(finish.get_editor_property('inputs'))
if not any(str(p.get_editor_property('input_name')) == 'Family' for p in pins):
    pin = u.CustomInput()
    pin.set_editor_property('input_name', 'Family')
    finish.set_editor_property('inputs', pins + [pin])
pins=list(finish.get_editor_property('inputs'))
if not any(str(p.get_editor_property('input_name')) == 'Lobe' for p in pins):
    pin=u.CustomInput()
    pin.set_editor_property('input_name','Lobe')
    finish.set_editor_property('inputs',pins+[pin])
assert ed.connect_material_expressions(polish,'',finish,'Lobe')
outs=list(finish.get_editor_property('additional_outputs'))
if not any(str(p.get_editor_property('output_name')) == 'ClearWidth' for p in outs):
    ext=u.CustomOutput()
    ext.set_editor_property('output_name','ClearWidth')
    ext.set_editor_property('output_type',u.CustomMaterialOutputType.CMOT_FLOAT1)
    finish.set_editor_property('additional_outputs',outs+[ext])
top = next(getattr(u.MaterialProperty, key) for key in ('MP_CUSTOM_DATA1','MP_CUSTOM_DATA_1')
           if hasattr(u.MaterialProperty,key))
assert ed.connect_material_property(finish,'ClearWidth',top)
# Layer is also wired to Kind on the normal expression.
assert ed.connect_material_expressions(scalar('Layer', 0., 930), '', finish, 'Family')

# Both expressions use one signed, local, centimetre coordinate, reconstructed
# from UV0 and UV1. No time or screen-space phase on moving cars or DRS.
common = """
float footprint = max(length(ddx(p)),length(ddy(p)));
float micro = 1.-smoothstep(.032,.138,footprint);
float grainMask = 1.-smoothstep(.19,.58,footprint);
float2 bead = 0.;
float drops = 0.;
[branch] if (film > .001 && grainMask > 0.) {
    float2 cell = p*.94;
    float3 h = frac(floor(cell).xyx*float3(.1031,.11369,.13787));
    h += dot(h,h.yzx+19.19);
    float3 rand3 = frac((h.xxy+h.yzz)*h.zyx);
    float radius = .053+.154*rand3.z;
    bead = (frac(cell)-.5-(rand3.xy-.5)*.52)/radius;
    float dome = 1.-smoothstep(.25,1.,dot(bead,bead));
    // Below one projected pixel the water is represented by the film lobe.
    drops = film*dome*grainMask*smoothstep(.09,.30,rand3.z)
             *(1.-smoothstep(.68,1.85,footprint/radius));
}
"""
# Follow a single height field for both lobe width and tangent normal.
# The partials include cross terms from the low-frequency phase distortion.
peel = """
float2 phaseUV = float2(5.1,4.7)*p + sin(float2(1.4,1.8)*p.yx);
float2 wave = sin(phaseUV);
"""
# Bias the warp and weft by 45 degrees. Each bundle passes over two bands
# and under the next two. Filter before sub-pixel to suppress moire.
twill = """
float2 tow = float2(p.x+p.y,p.y-p.x)*2.02;
float phase = frac((floor(tow.x)-floor(tow.y))*.25);
float over = step(.5,phase);
float lane = lerp(tow.x,tow.y,over);
float flute = frac(lane)-.5;
float crown = 1.-4.*flute*flute;
float seam = smoothstep(.365,.50,abs(flute));
float visible = 1.-smoothstep(.054,.172,footprint);
"""
colour = """
float2 p = LocalCM;
float film = saturate(RainFilm);
""" + common + """
float3 base = Pigment.rgb;
float rough = Finish;
// Normal variance is folded into the film width before the underlying
// pattern vanishes at a distance. A wet bead forms its own narrower lobe.
float variance = .004+.006*(1.-grainMask);
[branch] if (Family > 1.5) {
    // Satin alloy. Filter even the coarser machining grooves at distance.
    float radial = sin(95.*p.y+1.4*sin(p.x*.23))*(1.-smoothstep(.014,.043,footprint));
    base *= 1.+.045*radial;
    rough += .035*radial;
    variance += .021*radial;
} else if (Family > .5) {
""" + twill + """
    // Fade fine strands before the woven bundles themselves.
    float strand = sin(lane*31.416)*(1.-smoothstep(.012,.042,footprint));
    base *= 1.+visible*(.19*(over-.5)+.21*(crown-.6667)-.28*seam+.045*strand);
    variance += visible*(.024*seam-.018*(crown-.6667))+.012*(1.-visible);
    rough += visible*(.08*seam+.061*(over-.5)-.062*(crown-.6667));
} else {
    // A continuous satin or gloss film over pigmented and metallic bases.
    float2 uv = p*4.8;
    float3 h2 = frac(floor(uv).xyx*float3(.1231,.1793,.1317));
    h2 += dot(h2,h2.yzx+32.13);
    float2 seed = frac((h2.xx+h2.yz)*h2.zy);
    float grain = (seed.x-.5)*micro;
    float2 d = frac(uv)-lerp(.18,.82,seed);
    float flake = (1.-smoothstep(.006,.08,dot(d,d)))*smoothstep(.6,.98,seed.y)*micro;
""" + peel + """
    float peelHeight = wave.x*wave.y*grainMask;
    base *= 1.+.006*peelHeight+(.08+.19*MetalLevel)*grain;
    base += float3(.052,.056,.061)*flake*MetalLevel;
    rough += .018*peelHeight+.029*grain-.037*flake+.008*(1.-micro);
    // Clear lacquer flows over multiple flake cells. Use a smooth, local
    // variation instead of changing the roughness of entire body panels.
    float flow = sin(.56*p.x+.67*sin(.84*p.y))*sin(.42*p.y-.31*p.x);
    variance += (.017*peelHeight+.019*grain-.034*flake+.014*flow)
                *(1.-smoothstep(.62,2.6,footprint));
}
ClearWidth=clamp(Lobe+variance*(1.-film)-.046*drops,.046,.55);
return float4(saturate(base*(1.-.07*film-.13*drops)),clamp(rough*(1.-.24*film)-.074*drops,.088,.65));
"""
relief = """
float2 p = P;
float film = saturate(Moisture);
""" + common + """
float2 slope;
[branch] if (Kind > 1.5) {
    slope = float2(.002*sin(p.x*4.),.058*sin(p.y*95.+1.4*sin(p.x*.23)))*(1.-smoothstep(.014,.043,footprint));
} else if (Kind > .5) {
""" + twill + """
    float2 direction = lerp(float2(1.,1.),float2(-1.,1.),over);
    // Rounded resin between bundles. Keep a soft trough at their joins.
    slope = direction*((.159+.084*seam)*flute*crown*visible);
} else {
""" + peel + """
    float2 partials = cos(phaseUV)*wave.yx;
    float2 crossRate = float2(1.8,1.4)*cos(float2(1.8,1.4)*p);
    slope = -(partials*float2(5.1,4.7)+partials.yx*crossRate)*.00185*grainMask;
}
slope = slope*(1.-.32*film)+bead*(.41*drops);
return normalize(float3(slope,1.));
"""
finish.set_editor_property('code', colour)
normal.set_editor_property('code', relief)
assert u.EditorAssetLibrary.save_loaded_asset(mat, False)
u.log('SHANGHAI M_Coachwork v37 split lacquer, filtered twill, beads and machined metal')
