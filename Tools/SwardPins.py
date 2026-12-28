"""Idempotent world-space footprint bindings shared by ground and wind graphs."""
import unreal as u

def link_sward(mat, expr, pixel):
    m = u.MaterialEditingLibrary
    pins = list(expr.get_editor_property('inputs'))
    known = {str(p.get_editor_property('input_name')) for p in pins}
    new = {}
    for k in ['SwardRect','SwardMap']+(['SwardWorld'] if pixel else []):
        if k in known:
            continue
        kind = {'SwardRect':u.MaterialExpressionVectorParameter,
                'SwardMap':u.MaterialExpressionTextureObjectParameter,
                'SwardWorld':u.MaterialExpressionWorldPosition}[k]
        node=m.create_material_expression(mat,kind,-1990,3870+len(new)*280)
        if k=='SwardWorld':
            node.set_editor_property('world_position_shader_offset',
                                     u.WorldPositionIncludedOffsets.WPT_EXCLUDE_ALL_SHADER_OFFSETS)
        else:
            node.set_editor_property('parameter_name',k)
            if k=='SwardMap':
                # Cook an existing linear placeholder. The window is inactive
                # until the first transient, linear single-channel map arrives.
                node.set_editor_property('texture',u.load_asset('/Game/Finishes/T_Aggregate'))
                node.set_editor_property('sampler_type',u.MaterialSamplerType.SAMPLERTYPE_LINEAR_COLOR)
            else:
                node.set_editor_property('default_value',u.LinearColor(0.,0.,0.,0.))
        pin=u.CustomInput()
        pin.set_editor_property('input_name',k)
        pins.append(pin)
        new[k]=node
    if new:
        expr.set_editor_property('inputs',pins)
        for k,node in new.items():
            assert m.connect_material_expressions(node,'',expr,k),k
