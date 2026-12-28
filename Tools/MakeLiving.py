"""Update the two WPO nodes without rebuilding any texture atlases."""
import unreal as u


def replace(name, channel, code):
    mat = u.load_asset('/Game/Finishes/' + name)
    nodes = u.MaterialEditingLibrary.get_material_expressions(mat)
    motion, = (n for n in nodes if isinstance(n, u.MaterialExpressionCustom)
               and channel + '.' in n.get_editor_property('code'))
    motion.set_editor_property('code', code)
    assert u.EditorAssetLibrary.save_loaded_asset(mat, False)
    u.log('SHANGHAI ' + name + ' v14 spatial motion')


# All multipliers on the phase are integers so neighbouring trees
# remain in sync across the +/- pi seam. Root vertices have zero travel.
replace('M_Spray', 'Twig', """
float sweep = Clock*1.59-Twig.x;
float envelope = .66+.32*sin(Clock*.72-Twig.x);
float lateral = sin(sweep)*envelope+.19*sin(Clock*4.13-2.*Twig.x);
return Twig.y*float3(lateral,.34*lateral+.17*cos(sweep),-.13*lateral*lateral);
""")

# Both full material regeneration and a single-asset refresh use this graph.
import os
import runpy
project = u.Paths.convert_relative_path_to_full(u.Paths.project_dir())
runpy.run_path(os.path.join(project, 'Tools', 'MakeSupporters.py'))
