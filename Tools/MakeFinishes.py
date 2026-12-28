"""Run with the UE PythonScript commandlet. The finished materials are cooked as regular assets."""
import os
import runpy
import unreal as u
# Refresh only the venue graph without touching the independent vehicle,
# foliage, crowd or safety fence assets.
venue_only=(globals().get('ROAD_ONLY',False) or os.environ.get('SHANGHAI_VENUE_ONLY')=='1' or
            '-shanghaivenueonly' in getattr(u.SystemLibrary,'get_command_line',lambda:'')().lower().split())
m = u.MaterialEditingLibrary
tools = u.AssetToolsHelpers.get_asset_tools()
directory = '/Game/Finishes'

# Linear packed map. The normal and colour functions share the same texture
# object, derivatives and world coordinates, including over ribbon seams.
def road_texture():
    name=directory+'/T_Aggregate'
    if not u.EditorAssetLibrary.does_asset_exist(name):
        source=os.path.join(u.Paths.convert_relative_path_to_full(u.Paths.project_dir()),
                            '.local','texture-source','T_Aggregate.tga')
        if not os.path.isfile(source):
            raise RuntimeError('Run node Tools/Aggregate.cjs before first import')
        task=u.AssetImportTask()
        for key,val in dict(filename=source,destination_path=directory,automated=True,save=True).items():
            task.set_editor_property(key,val)
        tools.import_asset_tasks([task])
    tex=u.load_asset(name)
    assert tex
    if venue_only and not tex.get_editor_property('srgb') and tex.get_editor_property('compression_settings')==u.TextureCompressionSettings.TC_BC7:
        return tex
    tex.set_editor_property('srgb',False)
    tex.set_editor_property('compression_settings',u.TextureCompressionSettings.TC_BC7)
    assert u.EditorAssetLibrary.save_loaded_asset(tex,False)
    return tex

stone_tex=road_texture()
script_dir=os.path.join(u.Paths.convert_relative_path_to_full(u.Paths.project_dir()),'Tools')
link_sward=runpy.run_path(os.path.join(script_dir,'SwardPins.py'))['link_sward']

def quarry_input(custom):
    # The tile stores material properties, not sRGB colour. Keep it external
    # to the driving solver: the tyre works on the common course profile.
    name = directory+'/T_Quarry'
    if not u.EditorAssetLibrary.does_asset_exist(name):
        source=os.path.join(u.Paths.convert_relative_path_to_full(u.Paths.project_dir()),
                            '.local','texture-source','T_Quarry.tga')
        if not os.path.isfile(source):
            raise RuntimeError('Bake Tools/Blender/Quarry.py before first import')
        task=u.AssetImportTask()
        for key,val in dict(filename=source,destination_path=directory,automated=True,save=True).items():
            task.set_editor_property(key,val)
        tools.import_asset_tasks([task])
    tex=u.load_asset(name)
    assert tex and tex.blueprint_get_size_x()==1024 and tex.blueprint_get_size_y()==1024
    if tex.get_editor_property('srgb') or tex.get_editor_property('compression_settings')!=u.TextureCompressionSettings.TC_BC7:
        tex.set_editor_property('srgb',False)
        tex.set_editor_property('compression_settings',u.TextureCompressionSettings.TC_BC7)
        assert u.EditorAssetLibrary.save_loaded_asset(tex,False)
    pins=list(custom.get_editor_property('inputs'))
    if not any(str(p.get_editor_property('input_name'))=='QuarryMap' for p in pins):
        src=node('TextureObject',-1640,2080,texture=tex,sampler_type=u.MaterialSamplerType.SAMPLERTYPE_LINEAR_COLOR)
        src.set_editor_property('desc','Asphalt relief | 2.56 metres')
        pin=u.CustomInput()
        pin.set_editor_property('input_name','QuarryMap')
        custom.set_editor_property('inputs',pins+[pin])
        assert m.connect_material_expressions(src,'',custom,'QuarryMap')

def stone_input(custom):
    quarry_input(custom)
    pins=list(custom.get_editor_property('inputs'))
    if any(str(p.get_editor_property('input_name'))=='StoneMap' for p in pins):
        return
    src=next((e for e in m.get_material_expressions(mat)
              if isinstance(e,u.MaterialExpressionTextureObject) and e.get_editor_property('desc')=='Road aggregate'),None)
    if not src:
        src=node('TextureObject',-1640,1890,texture=stone_tex,
                 sampler_type=u.MaterialSamplerType.SAMPLERTYPE_LINEAR_COLOR)
        src.set_editor_property('desc','Road aggregate')
    pin=u.CustomInput()
    pin.set_editor_property('input_name','StoneMap')
    custom.set_editor_property('inputs',pins+[pin])
    assert m.connect_material_expressions(src,'',custom,'StoneMap')

# Use a named output to share the two packed texture fetches and the exact
# local film between lighting lobes. No second approximation in the normal.
def road_output(custom):
    pins=list(custom.get_editor_property('additional_outputs'))
    for pin in pins:
        if str(pin.get_editor_property('output_name'))=='RoadResponse':
            assert pin.get_editor_property('output_type')==u.CustomMaterialOutputType.CMOT_FLOAT4
            return
    pin=u.CustomOutput()
    pin.set_editor_property('output_name','RoadResponse')
    pin.set_editor_property('output_type',u.CustomMaterialOutputType.CMOT_FLOAT4)
    custom.set_editor_property('additional_outputs',pins+[pin])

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
RoadResponse=float4(0.,0.,0.,0.);
float2 p = Coords;
// Tyre UVs use a centred lateral distance in cm and one revolution in V.
// Use arc length for isotropic grain, retaining the exact turn for grooves.
if (Layer>2.5 && Layer<3.5) p.y*=226.19467;
float px = max(length(ddx(p)),length(ddy(p)));
float2 q = float2(.8*p.x-.6*p.y,.6*p.x+.8*p.y);
float fine = (n.Hash(floor(q*1.4))-.5)*saturate(1.55-px*1.1);
float3 c = Tint.rgb;
float r = BaseRough;
if(Layer>.5 && Layer<1.5)
{
    // Reproject the larger stones and the binder independently. The broad
    // pass uses only coverage, never 5x enlarged stone normals. Filter both
    // before testing the track ribbon to keep UV derivatives valid.
    float2 matrixUV=p/256.;
    float2 layUV=float2(.96*p.x-.28*p.y,.28*p.x+.96*p.y)/1327.;
    float4 crownMap=Texture2DSampleGrad(QuarryMap,QuarryMapSampler,matrixUV,ddx(matrixUV),ddy(matrixUV));
    float4 layMap=Texture2DSampleGrad(QuarryMap,QuarryMapSampler,layUV,ddx(layUV),ddy(layUV));
    float exposed=crownMap.b-.51;
    float bonded=crownMap.a-.50;
    float trowel=layMap.a-.50;
    float2 uv=p/102.4;
    float4 chips=Texture2DSampleGrad(StoneMap,StoneMapSampler,uv,ddx(uv),ddy(uv));
    float2 uv2=float2(.8*uv.x+.6*uv.y,.8*uv.y-.6*uv.x)*.618;
    float4 chip2=Texture2DSampleGrad(StoneMap,StoneMapSampler,uv2,ddx(uv2),ddy(uv2));
    // The packed swatch is 1 mm per texel. The second, rotated octave
    // has a 1.62 mm pitch. Rotate its gradients back into the common basis.
    // Fade the two facet scales independently before they start sparkling.
    float fineScale=1.-smoothstep(.19,1.38,px);
    float coarseScale=1.-smoothstep(.52,3.36,px);
    float2 clastRG=chip2.rg-.5;
    float2 chipSlope=(chips.rg-.5)*(1.27*fineScale)+
        float2(.8*clastRG.x-.6*clastRG.y,.6*clastRG.x+.8*clastRG.y)*(.61*coarseScale);
    float reliefFade=1.-smoothstep(1.36,8.2,px);
    chipSlope=chipSlope*.84+(crownMap.rg-.5)*(.74*reliefFade);
    float clasts=(chips.b-.496)*1.55+(chip2.b-.496)*.63+.69*exposed;
    float stone = n.Grain(p*.33)*saturate(1.4-px*.19);
    float pebbles=n.Grain(q*.117)*saturate(1.32-px*.073);
    float pores=smoothstep(.23,.44,stone-.4*pebbles)*saturate(1.35-px*.18);
    float patch = n.Grain(q*.0064);
    float seams = n.Grain(p*.025);
    float coarse = n.Grain(q*.0018);
    float polish = saturate((Layer-1.)*4.);
    float puddles = smoothstep(-.18,.28,patch+.24*seams+.35*coarse+.11*pebbles);
    float wet = saturate(RainAmount*(.56+.74*puddles+.18*polish));
    // Irregular aggregate, long construction repairs and fine road grit.
    float course=n.Grain(float2(q.x*.00093,q.y*.008)+coarse*.32);
    float tar=1.-smoothstep(.001,.025+.009*px,abs(course+.24*patch+.056*seams));
    tar*=smoothstep(.17,.4,coarse+.4*seams)*saturate(1.-px*.083);
    float tint = 1.+.23*coarse+.17*patch+.114*seams+.32*stone+.27*fine+.24*pebbles+clasts-.19*pores+.096*course-.28*tar;
    // Paint aggregate wears away in occasional small chips; skid marks have
    // a polished, less diffuse finish, instead of large solid black strips.
    float paint = smoothstep(.15,.65,max(max(c.r,c.g),c.b));
    float flakes = smoothstep(.39,.56,stone+.28*fine+.33*seams-.33*clasts);
    float reflectance = lerp(tint,1.+.09*patch+.12*stone-.55*flakes+.29*clasts,paint);
    float grit=smoothstep(.28,.49,pebbles+.52*seams)*saturate(1.1-px*.055);
    c *= max(.32,reflectance)*(1.-.48*wet)*(1.+polish*.12*patch);
    c += (1.-paint)*(.009+.019*grit)*float3(.84,.77,.67)*(1.-wet);
    float rainGrain=n.Grain(q*.048+patch);
    float standing=smoothstep(.58,.99,wet+.23*rainGrain)*smoothstep(.38,.9,puddles);
    r = lerp(r+.15*stone+.09*fine+.12*patch-.09*polish-.13*tar,.165+.24*(1.-puddles)+.12*pebbles,wet);
    r = lerp(r,.083+.019*rainGrain,standing);
    c *= 1.-.17*standing;
    // Non-ribbon layers retain their own finish. Do not spawn circular
    // water disturbances on the vertical faces of the pit wall.
    RoadResponse=float4(chipSlope,wet,RoadFrame.x<-.5?0.:standing);
    float binder=(chips.a-.69)*.62+(chip2.a-.69)*.24;
    r+=binder*(1.-wet);
    // Signed racing-line distance, not a world-space noise mask. A common
    // pigment removes hard colour breaks at the old quad boundaries.
    if(RoadFrame.x<-.5) {
        // Negative U denotes a track-facing precast panel. U and V are
        // measured from the lower corner even when the barrier climbs.
        float2 face=float2(-1.-RoadFrame.x,RoadFrame.y);
        float rain=n.Grain(face*float2(11.,1.43)+.65*coarse);
        float streaks=n.Grain(face*float2(38.,2.2)+.09*rain)*saturate(1.2-px*.068);
        float base=1.-smoothstep(.10,.54,face.y+.09*coarse+.042*rain);
        float grime=smoothstep(-.22,.34,rain*.56+streaks*.24+coarse*.65+patch*.53);
        float rake=face.y+.024*sin(face.x*3.2)+.065*coarse;
        float scrub=n.Grain(face*float2(.72,43.)+.74*rake);
        float rub=(1.-smoothstep(.025,.124,abs(rake-.43)))*
            smoothstep(.12,.43,scrub+seams*.24+coarse+.24*rain)*saturate(1.56-px*.12);
        float jointD=min(face.x,abs(3.-face.x));
        float af=min(.06,.006+.45*fwidth(face.x));
        float gap=(1.-smoothstep(.003,.012+af,jointD))*saturate(.024/af);
        float pin=length(float2(jointD-.154,abs(face.y-.585)-.311));
        float hole=(1.-smoothstep(.014,.022+af,pin))*saturate(.023/af);
        float bevel=smoothstep(.018,.042,jointD)*(1.-smoothstep(.042,.073,jointD));
        c*=float3(.91,.88,.824)*(.89+.16*patch+.13*coarse+.105*rain+.12*streaks+.18*stone+.21*clasts);
        c*=1.-.19*grime-(.21+.28*grime)*base;
        c*=1.-.72*rub-.51*gap-.73*hole+.085*bevel;
        c=max(.005,c)*(1.-.22*wet);
        r=lerp(.71+.086*rain-.13*rub,.39,wet);
    }
    // The shoulder carries its own distance from the white line and a
    // 3 m block coordinate. Transfer and expansion joints sit ON the rib.
    // Reuse the filtered aggregate channels instead of adding a decal pass.
    if(RoadFrame.x>31. && RoadFrame.x<34.) {
        float acrossKerb=RoadFrame.x-32.;
        float blockD=min(RoadFrame.y,3.-RoadFrame.y);
        float fa=clamp(.005*px,.006,.24);
        float cut=(1.-smoothstep(.008,.022+fa,blockD))*saturate(.025/fa);
        float cap=1.-smoothstep(.07,.52,abs(acrossKerb-.43+.21*patch+.07*seams));
        float scrub=cap*RoadSeal.x*saturate(.73+1.04*coarse+.55*patch+.35*seams);
        float broken=smoothstep(.22,.47,clasts+.54*stone+.21*coarse)*saturate(1.38-.14*px);
        float bare=saturate((.21+.82*scrub)*broken+.23*scrub);
        c=lerp(c,float3(.24,.225,.209)*max(.32,tint)*(1.-.38*wet),bare);
        c*=1.-.65*cut-.38*scrub;
        r=lerp(r,.68+.11*stone-.33*wet,bare)-.086*scrub+.17*cut;
    }
    if(RoadFrame.x>5. && RoadFrame.x<27.) {
        float lane=RoadFrame.x-16.;
        float phase=RoadSeal.x*(6.28318530718*90./5451.);
        // Store the unwrapped cycle index per quad. Interpolating binder
        // coverage across wide shoulder triangles erases the debris band.
        float period=floor(RoadSeal.y+.015625);
        float transfer=saturate((RoadSeal.y-period)*(16./15.));
        float angle=phase/90.+period*(6.28318530718/90.);
        float seal=.5+.32*sin(angle*49.+.26*lane)+.18*cos(angle*117.-.12*lane);
        float wander=.047*sin(phase*3.)+.031*cos(phase*7.)+.07*patch;
        float across=abs(RoadFrame.y+wander);
        float edge=abs(across-.82);
        float laneMask=1.-smoothstep(.96,1.84,across+.15*coarse+.06*seams);
        float wheelMask=1.-smoothstep(.16,.63,edge+.044*patch);
        float wash=.47*laneMask+.53*wheelMask;
        // Exposed aggregate down the centre, torn bitumen near the edges
        // and narrow longitudinal strands of rubber under the tread.
        float strands=n.Grain(float2(across*33.,p.x*.004+p.y*.006));
        float dragging=n.Grain(float2(across*10.,p.x*.0027-p.y*.0024));
        float abrasion=wheelMask*(.17+.28*dragging+.33*strands*saturate(1.24-px*.22));
        float filmEdge=smoothstep(.34,.62,.52*coarse+.5*seal+.38*patch+.26*seams);
        float unsealed=saturate(wash*.83+filmEdge*.29+.089*pebbles);
        // Same 120 mm seal band as the wheel footprint in Pavement.h.
        float seamAxis=3.48+.075*sin(6.28318530718*RoadSeal.x*(90./5451.));
        float jointDist=abs(abs(lane)-seamAxis)+.008*seams+.004*stone;
        float fw=min(.26,.005+.56*fwidth(lane));
        float joint=(1.-smoothstep(.06-fw,.06+fw,jointDist))*saturate(.07/fw);
        float seamLip=(1.-smoothstep(.004,.013+fw,abs(jointDist-.065)))*saturate(.017/fw);
        float roller=saturate(.66*seal+.48*coarse+.31*patch-.12);
        // R holds the same signed retention potential used by the four
        // tyre contacts. Small optical ripples never enter the force model.
        // Recover cross-track masks after interpolation, even when one
        // shoulder triangle spans the entire off-line debris band.
        float roadBank=(Retention.g-.5)/6.;
        float roadWidth=6.9+Retention.b/.7;
        float pad=smoothstep(0.,.78,roadWidth-abs(lane));
        float cleanRoll=(1.-smoothstep(.16,.63,abs(abs(RoadFrame.y)-.82)))*smoothstep(.18,.68,roadWidth-abs(lane));
        float debris=smoothstep(2.05,3.25,abs(RoadFrame.y))*pad*smoothstep(.012,.076,lane*roadBank)*smoothstep(.012,.041,abs(roadBank))*(.55+.45*seal);
        float retention=pad*clamp(Retention.r*2.-1.+.23*clamp(-lane*roadBank/.245,-1.,1.)-.10*cleanRoll+.115*(seal-.5),-.84,.84);
        float film=saturate(RainAmount+RainAmount*(1.-RainAmount)*retention);
        float pools=saturate(.54*puddles+.21*roller+.27*retention+.125*wheelMask+.11);
        // Comminuted binder, polished aggregate and recessed cavities
        // are all read from the same packed swatch as the tangent normal.
        float stoneFace=smoothstep(.032,.32,clasts-.71*binder)*coarseScale;
        float voids=smoothstep(.089,.42,.72*binder-.78*clasts+.23*pores)*coarseScale;
        float facets=saturate(dot(chipSlope,chipSlope)*7.4);
        // Preserve the physical drainage field at both endpoints. Pores
        // fill first, while the tops of isolated stones stay exposed.
        float microPool=clamp(.86*(pools-.5)+.48*voids-.34*stoneFace-.27*bonded+.49*trowel,-.78,.78);
        float waterFilm=saturate(film+film*(1.-film)*microPool);
        float standingFilm=smoothstep(.29,.93,waterFilm)*smoothstep(.25,.83,pools);
        float glint=standingFilm*smoothstep(.48,.96,waterFilm+.12*rainGrain);
        float3 asphalt=lerp(float3(.033,.037,.043),float3(.052,.054,.055),unsealed);
        asphalt*=max(.18,tint)*(1.-.16*roller-.34*joint+.109*seamLip-abrasion);
        asphalt+=float3(.019,.015,.011)*smoothstep(.24,.48,clasts)*(.87-.55*joint);
        asphalt+=float3(.009,.008,.006)*grit*(.72+.45*wash);
        // Widen the braking band progressively into each turn, with twin
        // feathered wheel sweeps and a weaker, offset late-brake line.
        // No 3 m strip steps, floating overlays or hard material boundaries.
        float flow=RoadFrame.y+.053*patch+.029*seams;
        float feather=min(.34,.016+.54*fwidth(flow));
        float tyre=abs(abs(flow)-.82);
        float burn=1.-smoothstep(.067,.228+feather,tyre);
        float late=1.-smoothstep(.06,.192+feather,abs(abs(flow-.65+.21*coarse)-.82));
        float belt=1.-smoothstep(.79,1.72,abs(flow));
        float scuffed=transfer*saturate(.21*belt+(.66*burn+.32*late)*saturate(.18/feather)
            *(.81+.43*dragging+.39*strands*saturate(1.36-.24*px)+.38*patch));
        // Faint wheel paths are visible at mid-distance. Tiny chips and
        // rubber outside the line resolve only within their pixel footprint.
        float grainLane=n.Grain(float2(lane*4.2,phase*1.25+coarse));
        float dust=smoothstep(3.2,7.7,abs(lane)+patch*1.1);
        float ribbon=wheelMask*(.10+.12*grainLane+.055*dragging);
        float chip=smoothstep(.29,.49,pebbles+stone*.58+patch*.39);
        float marbles=chip*smoothstep(1.4,3.8,across)*smoothstep(.03,.27,coarse+patch)*saturate(1.21-.15*px);
        asphalt*=1.-ribbon+.133*grainLane*saturate(1.26-.034*px)-.61*marbles;
        asphalt+=float3(.012,.009,.006)*dust*saturate(.84+coarse+seams);
        // The sealed surface in the 2024 reference shows broad areas of
        // exposed grey stone and longitudinal dark bands. All paint and road
        // ribs are filtered in screen space. Station-dependent terms wrap.
        float runout=.048*sin(phase*2.)+.02*cos(phase*9.)+.082*patch;
        float broom=n.Grain(float2(42.*lane+1.5*seams,1.42*sin(phase)*3.+coarse));
        float swipes=n.Grain(float2(lane*1.32+coarse,.73*cos(phase)+.66*patch));
        float strip=abs(frac((lane+runout)/3.51+.5)-.5)*3.51;
        float passEdge=(1.-smoothstep(.02,.115+fw,strip))*saturate(.18/fw);
        float respray=smoothstep(-.105,.198,swipes+.42*coarse+.17*patch+.33*seal-.31*wash);
        float fines=smoothstep(.11,.38,clasts+.43*pebbles-.36*pores);
        float patchBond=lerp(.77,1.12,unsealed);
        asphalt*=patchBond*(1.-.19*respray-.19*passEdge+.071*swipes+.109*broom*saturate(1.33-px*.21));
        asphalt+=float3(.014,.0145,.0154)*fines*(1.-respray*.57)*saturate(1.46-px*.108);
        float beads=debris*smoothstep(.145,.45,stone+.35*patch+.61*fine)*saturate(1.66-px*.18);
        float cobble=smoothstep(.15,.40,abs(seams)+.53*chip)*saturate(1.18-.08*px);
        float torn=smoothstep(.18,.40,coarse+.73*patch+.21*grainLane);
        float dustLine=smoothstep(3.1,7.1,abs(lane))*smoothstep(.01,.47,.27*roller+.8*dragging);
        asphalt*=1.-.58*beads-.108*torn-.165*dustLine+.063*cobble;
        asphalt+=float3(.017,.014,.01)*dustLine*(1.-film)+.007*chip*cobble;
        // Binder is darkest in cavities. Worn patches expose pale,
        // flatter faces along the tyre tracks. Fine chips fade into a
        // broader specular lobe as their projected footprint shrinks.
        float polished=stoneFace*saturate(.35+.53*wash+.26*scuffed-.21*respray);
        asphalt*=1.-voids*(.24+.16*waterFilm)-.069*facets;
        asphalt+=float3(.0097,.0093,.0086)*polished;
        // Pale exposed stone, darkened bitumen and sub-metre rolling marks.
        // Crossfade the two pitches before the repeat becomes visible.
        float cut=clamp(.76*exposed+.33*bonded+.52*trowel,-.42,.42);
        float openGrain=smoothstep(.02,.25,cut)*(1.-.58*polished);
        asphalt*=1.+cut*(.92-.52*scuffed);
        asphalt+=float3(.0066,.0051,.0038)*openGrain;
        asphalt=max(.002,asphalt);
        c=asphalt*(1.-waterFilm*.55)*(1.-.11*glint)*(1.-.55*scuffed);
        float baseR=.79-.55*ribbon+.06*marbles-.09*wash+.09*patch+.09*stone+.078*fine+binder-.12*roller-.145*joint-.072*scuffed;
        baseR+=.044*fines-.135*respray-.052*passEdge+.054*broom-.069*laneMask;
        baseR+=.065*cobble+.15*beads-.084*torn+.041*dustLine;
        baseR+=.072*voids-.091*polished+.047*facets+.021*(1.-fineScale);
        float relief=saturate(1.-.41*scuffed-.29*respray-.18*polished+.13*voids);
        RoadResponse=float4(chipSlope*relief,waterFilm,standingFilm);
        // A rubbered-in dry surface must not show mirror-like wet streaks.
        baseR=max(.38+.037*stone,baseR+.12*cut+.059*openGrain-.044*wheelMask);
        r=lerp(lerp(baseR,.115+.21*(1.-pools)+.12*pebbles,waterFilm),.070+.027*rainGrain,glint);
    }
} else if(Layer>1.5 && Layer<2.5) {
    float2 tow=float2(p.x+p.y,p.x-p.y)*2.2;
    float parity=step(.5,frac((floor(tow.x)+floor(tow.y))*.5));
    float lane=lerp(tow.x,tow.y,parity);
    float weave=(.42-1.48*abs(frac(lane)-.5)+.09*sin(6.283*lane*4.)+.22*parity)*saturate(1.32-px*2.65);
    c *= 1.+.91*weave+.08*parity*saturate(1.-px*3.4);
    r += .17*weave;
} else if(Layer>2.5 && Layer<3.5) {
    float scrub=n.Grain(p*1.65)*saturate(1.-px*.55);
    float roll=n.Grain(p*float2(1.38,.024))*saturate(1.16-px*.8);
    float granule=n.Grain(p*float2(.61,.33))*saturate(1.26-px*.42);
    float pickup=smoothstep(.23,.49,granule+.41*roll);
    c *= 1.+.32*fine+.14*scrub+.39*roll+.22*granule+.34*pickup;
    r += .08*fine+.07*scrub+.09*roll+.13*pickup;
    c *= 1.-.19*RainAmount;
    r = lerp(r,.29+.18*pickup,.76*RainAmount);
    if (Layer>3.1) {
        // Circumference wraps exactly at 36 rows. Y is 0..1 revolution.
        float width=abs(p.x);
        float repeat=Coords.y*36.-width*.092;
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
} else if(Layer>6.5){
    // Granite joints in a staggered stone field. Photographic plaza shots
    // need individual pavers; from above they converge to an average colour.
    float2 st=p*float2(.00833,.01666);
    st.x+=.5*frac(floor(st.y)*.5)*2.;
    float2 d=abs(frac(st+.5)-.5)*float2(1.20,.6);
    float gap=(1.-smoothstep(.003,.009+.0032*px,min(d.x,d.y)))*saturate(1.6/(.45+px));
    float tile=n.Hash(floor(st))-.5;
    float grain=n.Grain(q*.188);
    c*=.98+.104*tile*saturate(2.-px*.018)+.22*grain+.182*fine-.51*gap+.12*n.Grain(p*.00164);
    c*=1.-.28*RainAmount;
    r=lerp(.68+.066*grain+.11*gap,.23+.13*gap,RainAmount);
} else if (Layer>5.5) {
    float depth=n.Grain(p*.00095)+.18*n.Grain(p*.007);
    float fetch=n.Grain(q*float2(.00082,.0066));
    c *= .87+.38*depth+.17*fetch;
    r = clamp(r+.068*fetch+.031*depth,.084,.24);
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
        if (Layer<4.15) {
            // Alternating mower passes. Windrows should merge with the sward
            // away from the eye, not resemble a sharp painted grid.
            float cut=dot(q,float2(.68,.7332))*.0087+.036*bank+.017*crown;
            float swath=sin(cut)*saturate(1.2-.014*px);
            float regrowth=n.Grain(p*.0013+.36*bank);
            float patches=smoothstep(.14,.46,.8*bank+regrowth+.39*tufts);
            c*=float3(.86,.95,.94)*(1.+.101*swath+.29*regrowth+.23*crown);
            c=lerp(c,float3(.146,.129,.047)*(1.+.41*tufts+.19*blades),patches*.59);
            float stem=n.Grain(float2(q.x*.74,q.y*.157)+.35*tufts)*saturate(1.21-.24*px);
            float sage=n.Grain(float2(p.x*.003,p.y*.0017)+.47*regrowth);
            c*=float3(.93,.952,1.09)*(1.+.38*stem+.22*sage);
            c+=float3(.024,.022,.009)*smoothstep(.27,.56,stem+.47*blades+.17*tufts);
            // Fine, broken thatch, patches of darker wet soil and broader
            // bands that follow the mower direction at oblique angles.
            float2 stubble=float2(q.x*.51,q.y*.21);
            float tufty=n.Grain(stubble+tufts*.35)*saturate(1.5-px*.38);
            float straw=smoothstep(.263,.47,tufty+.24*stem+.16*blades);
            float soil=smoothstep(.27,.58,-.61*regrowth+.74*bank+.28*tufts+.34*stem);
            float lanes=sin(.68*cut+sage*.4)*saturate(1.43-.023*px);
            c=lerp(c*float3(.92,.923,.76),float3(.070,.048,.026),.68*soil);
            c*=max(.21,.96+.14*lanes+.69*tufty+.18*tufts);
            c+=float3(.121,.096,.037)*straw;
            r+=.036*swath-.07*patches+.08*stem-.094*soil;
            // Match the chlorophyll and shaded crowns of the upright grass.
            float eroded=saturate(1.-Retention.r);
            c*=float3(.69,1.05,.84)*(1.-.22*saturate(1.2-px*.06));
            // Interleaved cut fibres follow two different passes. Retain the
            // broad growth pattern when the tips fall below a pixel.
            float cutMask=saturate(1.36-px*.92);
            float ribs=n.Grain(float2(q.x*.983,q.y*.175)+float2(.84*tufts,.35*flecks));
            float crossCut=n.Grain(float2(p.y*.69,p.x*.208)+.26*tufts);
            float thatch=smoothstep(.13,.42,.86*ribs+.53*crossCut+.21*stem);
            c=c*(1.+cutMask*(.53*ribs+.51*crossCut-.13))+
                float3(.058,.079,.013)*thatch*cutMask;
            c=lerp(c,float3(.077,.054,.032)*(1.+.37*tufts+.24*blades),eroded*.91);
            r=lerp(r,.89,eroded*.74);
            if(SwardRect.z>.0){
                float2 st=(SwardWorld.xy*.01-SwardRect.xy)*SwardRect.z;
                float2 fade=saturate(min(st,1.-st)*12.);
                float trackMask=Texture2DSampleLevel(SwardMap,SwardMapSampler,saturate(st),0.).r*fade.x*fade.y;
                float exposed=saturate((trackMask-.15)*1.24);
                float3 bedColor=float3(.062,.042,.025)*(.89+.47*stem+.42*tufts)*(1.-.40*RainAmount);
                c=lerp(c*(1.-.26*trackMask),bedColor,exposed*.83);
                r=lerp(r,.76-.42*RainAmount,trackMask);
            }
        }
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
    // Exterior facade materials share world-continuous coordinates.
    if (Layer>.39 && Layer<.49) {
        // The disc uses its own XZ plane in centimetres. Carbon friction
        // rings retain a radial finish as the upright steers and the bell spins.
        float radius=length(p);
        float wear=n.Grain(float2(radius*.85,13.));
        float turn=n.Grain(float2(radius*6.21,21.))*saturate(1.43-px*5.6);
        float score=n.Grain(float2(radius*18.6,37.))*saturate(1.45-px*19.);
        float binder=n.Grain(p*6.5)*saturate(1.5-8.*px);
        float track=smoothstep(8.75,9.66,radius);
        float tone=1.+.16*wear+.18*binder+.22*turn+.28*score;
        c*=tone*lerp(float3(.64,.65,.69),float3(.96,.94,.92),track);
        r=clamp(r+.08*wear-.17*track+.16*score+.07*turn,.25,.78);
    }
    else if(Layer>.03 && Layer<.05) {
        float2 wood=RoadFrame*100.;
        float knots=n.Grain(wood*.079);
        float bark=n.Grain(float2(wood.x*.86+knots*.56,wood.y*.091));
        float ridges=n.Grain(wood*float2(.21,.015)+.46*knots);
        c*=1.+.59*ridges+.42*bark*saturate(1.4-.12*px)+.21*knots;
        c+=float3(.029,.033,.009)*smoothstep(.28,.52,knots+.21*ridges);
        r-=.17*RainAmount;
        c*=1.-.23*RainAmount;
    }
    else if(Layer>.05 && Layer<.39) {
        // Architecture RGB encodes sky access, inverse bounce and rain
        // exposure. Unpainted batches and remote towers keep white vertices.
        float skyAccess=clamp(Retention.r,.35,1.);
        float returnLight=saturate(1.-Retention.g);
        float exposure=saturate(Retention.b);
        float wetWall=RainAmount*exposure;
        float2 wall=RoadFrame;
        float variation=n.Grain(q*.0032);
        float patina=n.Grain(p*.059)*saturate(1.21-.041*px);
        float streak=n.Grain(wall*float2(11.73,.53)+.24*patina)*saturate(1.35-.087*px);
        float drips=smoothstep(.12,.52,streak+.23*patina+.17*variation);
        float baseDirt=1.-smoothstep(.12,1.54,wall.y+.11*variation);
        float fineWall=saturate(1.23-.34*px);
        if(Layer<.15){
            // Cast concrete. Sparse pores, lime bloom and staining near
            // ground level; suppress the formwork seam below a pixel.
            float grain=n.Grain(p*.56)*fineWall;
            float pores=smoothstep(.25,.44,grain+.27*patina);
            float bloom=smoothstep(.09,.44,patina+.26*variation);
            float2 form=abs(frac(wall*float2(.417,.832)+.5)-.5);
            float seam=(1.-smoothstep(.001,.009,min(form.x,form.y)))*fineWall;
            c*=max(.45,.883+.079*grain+.12*variation+.053*bloom-.21*pores
                -.085*seam-.103*drips-.177*baseDirt);
            c*=lerp(float3(.949,.963,1.),float3(1.,.98,.93),bloom);
            r=clamp(r+.043*streak+.101*pores+.026*bloom,.62,.91);
        } else if(Layer<.25){
            // Folded aluminium. Use facade length / height rather than
            // diagonal world noise for the direction of the brushed grain.
            float alloy=n.Grain(wall*float2(3.21,174.1))*saturate(1.23-1.31*px);
            float mill=n.Grain(wall*float2(.43,24.4))*saturate(1.31-.21*px);
            c*=max(.59,.976+.109*variation+.145*mill+.191*alloy-.072*drips-.14*baseDirt);
            r=clamp(r+.175*alloy+.083*mill+.042*variation+.074*drips,.19,.72);
        } else {
            // Recessed glazing. Only large upright panes carry a normal in
            // RoadSeal. A ray is clipped to the *current* room at its wall,
            // ceiling or back, so oblique views never scroll into the next.
            float2 repeat=float2(1./2.88,1./3.51);
            float2 layoutUV=wall*repeat;
            float band=n.Hash(floor(layoutUV))-.5;
            float2 bay=frac(layoutUV);
            float shade=smoothstep(-.33,.41,-ViewDir.z+.07*variation);
            float edge=smoothstep(.006,.054,.5-max(abs(bay.x-.5),abs(bay.y-.5)));
            c*=lerp(float3(.58,.69,.77),float3(1.13,1.16,1.18),shade)
                *(.91+.32*band+.062*streak);
            r=.146+.038*variation+.027*patina+.047*band+.034*drips;
            if(dot(RoadSeal,RoadSeal)>.65){
                float front=abs(dot(ViewDir.xy,RoadSeal));
                float lateral=abs(RoadSeal.x)>abs(RoadSeal.y)?ViewDir.y:ViewDir.x;
                float2 ray=-float2(lateral,ViewDir.z)*repeat;
                float2 leave=lerp(bay,1.-bay,step(0.,ray))/max(.0001,abs(ray));
                float back=(1.69+.37*band)/max(.001,front);
                float depth=min(back,min(leave.x,leave.y));
                float2 room=saturate(bay+depth*ray);
                float top=smoothstep(.937,.994,room.y);
                float side=smoothstep(.432,.498,abs(room.x-.5));
                float recess=saturate(depth/back);
                float returnShade=.94-.42*side-.29*recess-.12*drips;
                float3 roomColour=lerp(float3(.016,.023,.033),float3(.079,.081,.073),top);
                float luminaire=(1.-smoothstep(.168,.244,abs(room.x-.5)))*
                    (1.-smoothstep(.028,.077,abs(recess-.54)))*top;
                float blind=step(.121,band)*smoothstep(.89-band,.903-band,bay.y);
                float slats=.5+.5*cos(bay.y*127.)*saturate(1.28-px*.074);
                roomColour=roomColour*returnShade+float3(.26,.192,.116)*luminaire;
                roomColour=lerp(roomColour,float3(.112,.114,.109)*(.61+.39*slats),blind);
                float fresnel=1.-saturate(front);
                float reflectance=.041+.914*fresnel*fresnel*fresnel*fresnel*fresnel;
                float visibility=(1.-reflectance)*edge*saturate(1.29-.023*px);
                c=lerp(c,roomColour,.73*visibility);
                c+=lerp(float3(.022,.025,.029),float3(.071,.092,.106),shade)*reflectance;
                c*=.79+.21*edge;
                r+=.056*(1.-edge);
            }
        }
        // A small warm return from the terrace deck cools towards the
        // shadowed recess. UE retains the actual sun and skylight response.
        c*=lerp(float3(.794,.87,.967),float3(1.,1.,1.),skyAccess)*skyAccess;
        c+=float3(.024,.016,.009)*returnLight;
        c*=1.-.19*wetWall;
        r=lerp(r,max(.083,r*.636),wetWall);
    }
}
return float4(c,saturate(r));
"""
# Avoid deleting rooted expressions in a commandlet. Keep existing graph links.
surface_path=directory+'/M_Surface'
if u.EditorAssetLibrary.does_asset_exist(surface_path):
    mat=u.load_asset(surface_path)
    nodes=[e for e in m.get_material_expressions(mat) if isinstance(e,u.MaterialExpressionCustom)]
    nodes=[e for e in nodes if e.get_editor_property('desc') not in ('Shanghai material detail','Shanghai lateral skylight')]
    if len(nodes)!=1:
        raise RuntimeError("Surface graph changed, expected one custom node")
    base=nodes[0]
    for channel,name in [(2,'RoadFrame'),(3,'RoadSeal'),(4,'ViewDir')]:
        inputs=list(base.get_editor_property('inputs'))
        if not any(str(x.get_editor_property('input_name'))==name for x in inputs):
            pin=u.CustomInput()
            pin.set_editor_property('input_name',name)
            base.set_editor_property('inputs',inputs+[pin])
            src=node('CameraVectorWS',-1650,-1960) if name=='ViewDir' else node('TextureCoordinate',-1650,-1040-channel*210,coordinate_index=channel)
            assert m.connect_material_expressions(src,'',base,name)
    inputs=list(base.get_editor_property('inputs'))
    if not any(str(x.get_editor_property('input_name'))=='Retention' for x in inputs):
        pin=u.CustomInput()
        pin.set_editor_property('input_name','Retention')
        base.set_editor_property('inputs',inputs+[pin])
        assert m.connect_material_expressions(node('VertexColor',-1660,-2220),'',base,'Retention')
    stone_input(base)
    link_sward(mat,base,True)
    road_output(base)
    base.set_editor_property("code",code)
    # Save after the receiving normal pin is connected successfully.
else:
    create('M_Surface',u.MaterialShadingModel.MSM_DEFAULT_LIT)
    inputs = {
        'Tint':node('VectorParameter',-1100,-500,parameter_name='Color',default_value=u.LinearColor(.15,.15,.15,1)),
        'Coords':node('TextureCoordinate',-1100,-180),
        'ViewDir':node('CameraVectorWS',-1650,-1960),
        'RoadFrame':node('TextureCoordinate',-1650,-1460,coordinate_index=2),
        'RoadSeal':node('TextureCoordinate',-1650,-1670,coordinate_index=3),
        'Retention':node('VertexColor',-1660,-2220),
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
    stone_input(n)
    link_sward(mat,n,True)
    road_output(n)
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
    # One time node drives the water normal. Other layers remain stationary.
    props=expr.get_editor_property('inputs')
    if not any(str(x.get_editor_property('input_name'))=='WaveTime' for x in props):
        pin=u.CustomInput()
        pin.set_editor_property('input_name','WaveTime')
        expr.set_editor_property('inputs',list(props)+[pin])
        assert m.connect_material_expressions(node('Time',-1100,1500),'',expr,'WaveTime')
    props=expr.get_editor_property('inputs')
    if not any(str(x.get_editor_property('input_name'))=='Moisture' for x in props):
        pin=u.CustomInput()
        pin.set_editor_property('input_name','Moisture')
        expr.set_editor_property('inputs',list(props)+[pin])
        rain=scalar('RainFilm' if asset=='M_Coachwork' else 'RainAmount',0.,1660)
        assert m.connect_material_expressions(rain,'',expr,'Moisture')
    # The same HLSL is compiled for the paint pass. Bind only the road node.
    normal_code="""
float2 xy=P;
if(Kind>2.5 && Kind<3.5) xy.y*=226.19467;
float span=max(length(ddx(xy)),length(ddy(xy)));
float2 q=floor(xy*1.4);
float3 k=frac(float3(q.xyx)*float3(.1031,.1030,.0973));
k+=dot(k,k.yzx+33.33);
float2 grain=frac((k.xx+k.yz)*k.zy)-.5;
float2 slope=grain*.017;
if(Kind>.39 && Kind<.49) {
    float d=length(xy);
    float arc=(.026*sin(d*51.62)+.012*sin(d*124.727))*saturate(1.3-span*16.);
    slope=xy/max(.001,d)*arc+grain*.024;
} else if(Kind>.5 && Kind<1.5) {
    // Stone microfacets disappear under a water film. A stochastic
    // travelling ring is confined to the interior of its 32 cm cell.
    float rippleWater=Moisture;
    slope=grain*.135*(1.-.68*Moisture)*saturate(1.2-span*.68);
    // AGGREGATE
    float2 cell=xy/32.;
    float2 tile=floor(cell);
    float3 h=frac(tile.xyx*float3(.11369,.13787,.129));
    h+=dot(h,h.yzx+19.19);
    float3 seed=frac((h.xxy+h.yzz)*h.zyx);
    float2 delta=frac(cell)-.5+(seed.xy-.5)*.27;
    float radius=length(delta);
    float age=frac(WaveTime*(1.12+.67*seed.x)+seed.z);
    float offset=radius-age*.289;
    float front=sin(offset*109.)*saturate(1.-abs(offset)*18.)*(1.-age);
    float impulse=smoothstep(.04,.14,age)*smoothstep(.14,.81,rippleWater);
    slope+=delta/max(.028,radius)*(.107*front*impulse*saturate(1.15-.42*span));
    return normalize(float3(slope,1.));
} else if(Kind>1.5 && Kind<2.5) {
    float2 tow=float2(xy.x+xy.y,xy.x-xy.y)*2.2;
    float flip=step(.5,frac((floor(tow.x)+floor(tow.y))*.5));
    slope=float2(1.,1.-2.*flip)*sin(6.283*lerp(tow.x,tow.y,flip))*.095*saturate(1.15-3.8*span);
} else if (Kind>2.5 && Kind<3.5) {
    slope=grain*.112;
} else if (Kind>6.5) {slope=grain*.115;}
else if (Kind>5.5) {
    float2 metres=xy*.01;
    float2 wind=float2(.907,.421);
    float2 crossWind=float2(-wind.y,wind.x);
    float a=dot(metres,wind),b=dot(metres,crossWind);
    float windWave=sin(3.1*a+sin(.79*b)-WaveTime*1.38);
    float capillary=sin(18.1*a+5.2*b-.81*windWave-WaveTime*3.7)*saturate(1.4-.07*span);
    slope=wind*(.057*windWave+.047*capillary)+crossWind*(.023*sin(5.71*b+.2*a+WaveTime*.95));
    return normalize(float3(slope*saturate(1.31-.013*span),1.));
} else if (Kind>3.5) {slope=grain*.22;}
else if(Kind>.05 && Kind<.39) {
    // Concrete pores, directional rolling marks and smooth glazing.
    float2 finish=Kind<.15?float2(.092,.092):Kind<.25?float2(.016,.065):float2(.004,.004);
    slope=grain*finish*saturate(1.24-.73*span);
    return normalize(float3(slope,1.));
}
else {
    // Beads on the clear coat bend the reflected environment. Scale fades
    // before aliasing at racing distance. Dry orange peel is independent.
    float2 dome=frac(xy*1.26)-.5+grain*.37;
    float r2=dot(dome,dome);
    slope+=dome*.91*(1.-smoothstep(.018,.073,r2))*Moisture;
    slope+=.005*float2(sin(xy.x*4.12),sin(xy.y*4.55));
}
return normalize(float3(slope*saturate(1.22-span*1.5),1.));
"""
    if asset=='M_Surface':
        colour=next(e for e in expressions if isinstance(e,u.MaterialExpressionCustom)
                    and e.get_editor_property('desc') not in (mark,'Shanghai lateral skylight'))
        props=list(expr.get_editor_property('inputs'))
        if not any(str(x.get_editor_property('input_name'))=='RoadDetail' for x in props):
            pin=u.CustomInput()
            pin.set_editor_property('input_name','RoadDetail')
            expr.set_editor_property('inputs',props+[pin])
        assert m.connect_material_expressions(colour,'RoadResponse',expr,'RoadDetail')
        normal_code=normal_code.replace('// AGGREGATE',"""
    [branch] if(span>=5.13) return float3(0.,0.,1.);
    float localFilm=RoadDetail.z;
    rippleWater=RoadDetail.w;
    slope=grain*.135*(1.-.68*localFilm)*saturate(1.2-span*.68);
    slope+=RoadDetail.xy*(1.-.67*localFilm)*(1.-.72*rippleWater);
    [branch] if(rippleWater<=.14 || span>=2.74) return normalize(float3(slope,1.));
""")
    expr.set_editor_property('code',normal_code)
    save()

if not venue_only and not u.EditorAssetLibrary.does_asset_exist(directory+'/M_RearView'):
    create('M_RearView',u.MaterialShadingModel.MSM_UNLIT)
    sample=node('TextureSampleParameter2D',-400,0,parameter_name='ViewFeed',texture=u.load_asset('/Engine/EngineResources/DefaultTexture'))
    output(sample,'EMISSIVE_COLOR')
    save()
if not venue_only and not u.EditorAssetLibrary.does_asset_exist(directory+'/M_Coachwork'):
    create('M_Coachwork',u.MaterialShadingModel.MSM_CLEAR_COAT)
    output(node('VectorParameter',-640,-200,parameter_name='Color',default_value=u.LinearColor(.2,.2,.2,1)),'BASE_COLOR')
    output(scalar('Roughness',.24,0),'ROUGHNESS')
    output(scalar('Metallic',.36,180),'METALLIC')
    if hasattr(u.MaterialProperty,'MP_CUSTOM_DATA_0'):
        output(scalar('Coat',.91,360),'CUSTOM_DATA_0')
        output(scalar('Polish',.105,540),'CUSTOM_DATA_1')
    save()
micro_normal('M_Surface','Shanghai material detail',0.)
if not venue_only:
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
    targets=[e for e in exprs if isinstance(e,u.MaterialExpressionCustom) and e.get_editor_property('desc') not in ('Shanghai paint finish','Shanghai lateral skylight')]
    assert len(targets)==(2 if asset=='M_Surface' else 1)
    for target in targets:
        pin='P' if target.get_editor_property('desc') in ('Shanghai material detail','Shanghai paint detail') else 'Coords'
        assert m.connect_material_expressions(combine,'',target,pin)
    save()

world_uv('M_Surface')
if not venue_only:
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
float speckle=(seed.x-.5)*saturate(1.18-2.4*footprint);
float2 d=frac(lattice)-lerp(.18,.82,seed);
float flake=(1.-smoothstep(.008,.077,dot(d,d)))*smoothstep(.5,.98,seed.y)*saturate(1.12-4.*footprint);
float peel=sin(xy.x*4.1+sin(xy.y*1.53))*sin(xy.y*5.14+sin(xy.x*2.2))*saturate(1.23-footprint*2.2);
float film=saturate(RainFilm);
float3 pigment=Pigment.rgb*(1.+.055*peel+(.075+.23*MetalLevel)*speckle);
// A secondary cluster of fine aluminium flakes under one continuous coat.
float2 cell2=xy*2.13+float2(xy.y*.47,-xy.x*.47);
float3 b2=frac(floor(cell2).xyx*float3(.1371,.1179,.1763));
b2+=dot(b2,b2.yzx+39.31);
float grain2=frac((b2.x+b2.y)*b2.z)-.5;
float metallicFleck=grain2*saturate(1.55-1.5*footprint)*(.068+.16*MetalLevel);
pigment*=1.+metallicFleck;
pigment+=float3(.085,.094,.113)*flake*(.29+MetalLevel);
// Smooth the flake lobe at the point where it becomes subpixel.
float rough=Finish+.017*peel+.042*speckle-.047*flake-.14*metallicFleck+.026*smoothstep(.1,.52,footprint);
float2 kid=floor(xy*1.4);
float3 key=frac(float3(kid.xyx)*float3(.1031,.1030,.0973));
key+=dot(key,key.yzx+33.33);
float2 bead=frac(xy*1.26)-.5+(frac((key.xx+key.yz)*key.zy)-.5)*.37;
float waterSpot=(1.-smoothstep(.018,.073,dot(bead,bead)))*saturate(1.22-1.5*footprint)*film;
rough -= waterSpot*.08;
pigment *= 1.-waterSpot*.17;
return float4(pigment*(1.-.096*film),clamp(rough*(1.-.35*film),.095,.58));
""")
    save()

if not venue_only:
    coach_finish()

# Import the project-authored alpha atlas only when absent. The Node tool
# creates the offline source. Existing cooked projects don't require Node.
def make_bough():
    global mat
    texname=directory+'/T_Bough'
    refresh=os.environ.get('SHANGHAI_REFRESH_BOUGH')=='1'
    if refresh or not u.EditorAssetLibrary.does_asset_exist(texname):
        task=u.AssetImportTask()
        source=os.path.join(u.Paths.convert_relative_path_to_full(u.Paths.project_dir()),'.local','texture-source','T_Bough.tga')
        if not os.path.isfile(source):
            raise RuntimeError("Run node Tools/Foliage.cjs first")
        for key,val in dict(filename=source,destination_path=directory,automated=True,save=True,replace_existing=refresh).items():
            task.set_editor_property(key,val)
        tools.import_asset_tasks([task])
        if not task.get_editor_property('imported_object_paths'):
            raise RuntimeError('No updated bough atlas')
        u.log('SHANGHAI BOUGH: refreshed masked canopy')
    tex=u.load_asset(texname)
    assert tex
    if u.EditorAssetLibrary.does_asset_exist(directory+'/M_Spray'):
        mat=u.load_asset(directory+'/M_Spray')
        return
    create('M_Spray',u.MaterialShadingModel.MSM_TWO_SIDED_FOLIAGE)
    mat.set_editor_property('blend_mode',u.BlendMode.BLEND_MASKED)
    mat.set_editor_property('two_sided',True)
    mat.set_editor_property('opacity_mask_clip_value',.355)
    sample=node('TextureSample',-1280,-560,texture=tex)
    vertex=node('VertexColor',-1280,-175)
    hue=node('Multiply',-805,-525)
    assert m.connect_material_expressions(sample,'RGB',hue,'A')
    assert m.connect_material_expressions(vertex,'',hue,'B')
    output(hue,'BASE_COLOR')
    output(sample,'OPACITY_MASK','A')
    transmission=node('Multiply',-535,-292,const_b=.46)
    assert m.connect_material_expressions(hue,'',transmission,'A')
    output(transmission,'SUBSURFACE_COLOR')
    output(scalar('Roughness',.81,170),'ROUGHNESS')
    output(scalar('Specular',.21,392),'SPECULAR')
    # UV1 = stable tree phase and tip flex in cm. Both root corners are fixed.
    wires={'Twig':node('TextureCoordinate',-1240,693,coordinate_index=1),'Clock':node('Time',-1240,923)}
    pins=[]
    for key in wires:
        pin=u.CustomInput()
        pin.set_editor_property("input_name",key)
        pins.append(pin)
    sway=node('Custom',-535,626,inputs=pins,output_type=u.CustomMaterialOutputType.CMOT_FLOAT3,
        code="""float gust=sin(Clock*1.87+Twig.x)+.33*sin(Clock*3.27+Twig.x*1.31);
return float3(gust,.33*gust+.23*sin(Clock*2.53+Twig.x),.105*gust)*Twig.y;""")
    for key,value in wires.items():
        assert m.connect_material_expressions(value,'',sway,key)
    output(sway,'WORLD_POSITION_OFFSET')
    save()
if not venue_only:
    make_bough()

# All articulated supporters share one draw. The linear vertex colours
# encode diffuse reflectance and material roughness. UV3 contains phase and
# flexibility in cm above the pelvis, so adjacent pieces move together.
def supporters():
    global mat
    if u.EditorAssetLibrary.does_asset_exist(directory+'/M_Supporters'):
        mat=u.load_asset(directory+'/M_Supporters')
        return
    create('M_Supporters',u.MaterialShadingModel.MSM_DEFAULT_LIT)
    vertex=node('VertexColor',-1160,-560)
    output(vertex,'BASE_COLOR')
    output(vertex,'ROUGHNESS','A')
    output(scalar('Specular',.255,-120),'SPECULAR')
    pins=[]
    sources={'Motion':node('TextureCoordinate',-1260,100,coordinate_index=3),
             'Clock':node('Time',-1260,365)}
    for key in sources:
        pin=u.CustomInput()
        pin.set_editor_property('input_name',key)
        pins.append(pin)
    motion=node('Custom',-650,86,inputs=pins,output_type=u.CustomMaterialOutputType.CMOT_FLOAT3,
        code="""
float beat=Clock*(1.44+.42*sin(Motion.x*4.3))+Motion.x;
float reach=max(0.,Motion.y-1.31);
float wave=sin(beat*3.68)*sin(beat*.51);
return Motion.y*float3(.75*sin(beat),.52*cos(beat*.86),.39*sin(beat*1.85))
     + reach*float3(1.86*wave,.84*sin(beat*2.37),1.49*cos(beat*3.14));""")
    for key,value in sources.items():
        assert m.connect_material_expressions(value,'',motion,key)
    output(motion,'WORLD_POSITION_OFFSET')
    save()
if not venue_only:
    supporters()

def blade_shader():
    global mat
    if u.EditorAssetLibrary.does_asset_exist(directory+'/M_GrassBlade'):
        return
    create('M_GrassBlade',u.MaterialShadingModel.MSM_TWO_SIDED_FOLIAGE)
    mat.set_editor_property('two_sided',True)
    colour=node('VertexColor',-1270,-350)
    output(colour,'BASE_COLOR')
    gain=node('Multiply',-820,-240,const_b=.72)
    assert m.connect_material_expressions(colour,'',gain,'A')
    output(gain,'SUBSURFACE_COLOR')
    output(scalar('Roughness',.836,140),'ROUGHNESS')
    output(scalar('Specular',.173,310),'SPECULAR')
    # Use the upward growth normal on both sides of the thin blade.
    sign=node('TwoSidedSign',-1360,544)
    axis=node('Constant3Vector',-1360,718,constant=u.LinearColor(0.,0.,1.,1.))
    direction=node('Multiply',-650,586)
    assert m.connect_material_expressions(axis,'',direction,'A')
    assert m.connect_material_expressions(sign,'',direction,'B')
    output(direction,'NORMAL')
    pins=[]
    wires={'Sway':node('TextureCoordinate',-1340,984,coordinate_index=1),
           'T':node('Time',-1340,1208)}
    for key in wires:
        pin=u.CustomInput()
        pin.set_editor_property('input_name',key)
        pins.append(pin)
    flex=node('Custom',-690,1080,inputs=pins,output_type=u.CustomMaterialOutputType.CMOT_FLOAT3,
        code="""float p=Sway.x+T*2.27;
return float3(sin(p)+.16*cos(2.6*p),.33*cos(p*1.32),.05*sin(2.*p))*Sway.y;""")
    for key,src in wires.items():
        assert m.connect_material_expressions(src,'',flex,key)
    output(flex,'WORLD_POSITION_OFFSET')
    save()

if not venue_only:
    blade_shader()

# Thin welded wire is filtered analytically. At distance its subpixel wires
# converge to open-area coverage, without thousands of individual cylinders.
def safety_net():
    global mat
    wire="""
float2 cell=UV*float2(8.,6.);
float2 footprint=max(fwidth(cell),.001);
float2 width=float2(.036,.031);
float2 d=abs(frac(cell+.5)-.5);
float2 lo=max(d-footprint*.5,-width*.5);
float2 hi=min(d+footprint*.5,width*.5);
float2 edge=saturate((hi-lo)/footprint);
edge=lerp(edge,width,smoothstep(.43,1.,footprint));
float coverage=edge.x+edge.y-edge.x*edge.y;
return .83*coverage*(1.-.78*smoothstep(.8,3.5,min(footprint.x,footprint.y)));
"""
    path=directory+'/M_SafetyNet'
    if u.EditorAssetLibrary.does_asset_exist(path):
        mat=u.load_asset(path)
        codes=[e for e in m.get_material_expressions(mat) if isinstance(e,u.MaterialExpressionCustom)]
        assert len(codes)==1
        codes[0].set_editor_property('code',wire)
    else:
        create('M_SafetyNet',u.MaterialShadingModel.MSM_UNLIT)
        mat.set_editor_property('blend_mode',u.BlendMode.BLEND_TRANSLUCENT)
        mat.set_editor_property('two_sided',True)
        pin=u.CustomInput()
        pin.set_editor_property('input_name','UV')
        expr=node('Custom',-570,100,inputs=[pin],code=wire,output_type=u.CustomMaterialOutputType.CMOT_FLOAT1)
        assert m.connect_material_expressions(node('TextureCoordinate',-1090,80),'',expr,'UV')
        output(expr,'OPACITY')
        output(node('Constant3Vector',-580,-230,constant=u.LinearColor(.036,.044,.049,1.)),'EMISSIVE_COLOR')
    save()

if not venue_only:
    safety_net()
    # Keep full regeneration and a single-material refresh identical.
    import runpy
    runpy.run_path(os.path.join(u.Paths.convert_relative_path_to_full(u.Paths.project_dir()),
                                'Tools', 'MakeCoachwork.py'))
    runpy.run_path(os.path.join(u.Paths.convert_relative_path_to_full(u.Paths.project_dir()),
                                'Tools', 'MakeLiving.py'))
