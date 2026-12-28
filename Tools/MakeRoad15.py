"""Refresh just /Game/Finishes/M_Surface in an existing project checkout."""
import os
import runpy
import unreal as u

# No imports or changes to the shared aggregate texture on this path.
directory = '/Game/Finishes/'
mat = u.load_asset(directory + 'M_Surface')
texture = u.load_asset(directory + 'T_Aggregate')
assert mat and mat.get_editor_property('shading_model') == u.MaterialShadingModel.MSM_DEFAULT_LIT
assert texture and not texture.get_editor_property('srgb')
assert texture.get_editor_property('compression_settings') == u.TextureCompressionSettings.TC_BC7
project = u.Paths.convert_relative_path_to_full(u.Paths.project_dir())
runpy.run_path(os.path.join(project, 'Tools', 'MakeFinishes.py'), init_globals={'ROAD_ONLY': True})

custom = [n for n in u.MaterialEditingLibrary.get_material_expressions(mat)
          if isinstance(n, u.MaterialExpressionCustom)
          and n.get_editor_property('desc')!='Shanghai lateral skylight']
normal, = (n for n in custom if n.get_editor_property('desc') == 'Shanghai material detail')
surface, = (n for n in custom if n.get_editor_property('desc') != 'Shanghai material detail')
assert sum(str(p.get_editor_property('output_name')) == 'RoadResponse'
           for p in surface.get_editor_property('additional_outputs')) == 1
assert sum(str(p.get_editor_property('input_name')) == 'RoadDetail'
           for p in normal.get_editor_property('inputs')) == 1
u.log('SHANGHAI M_Surface: metric aggregate and local water-film response connected')
