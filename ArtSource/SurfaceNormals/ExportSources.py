"""UE 4.27, File > Execute Python Script. Export art source data without saving packages."""
from pathlib import Path
import unreal as ue

DEST = Path(ue.Paths.convert_relative_path_to_full(ue.Paths.project_saved_dir())) / 'NormalInputs'
DEST.mkdir(parents=True, exist_ok=True)
groups = {
    'BanditCave': ['DrillTrain'],
    'DeepHeremus': ['DH_NorthBank', 'DH_Waterworks', 'DH_Spillway', 'DH_SpringFlow', 'DH_RidgeRoad'],
    'DeepHeremus/MagiciaTower': ['DH_MagiciaTower'],
    'DeepHeremus/Highway': ['DH_Roofs', 'DH_Wrecks'],
    'DeepHeremus/Sirocco': ['DH_SandFlow'],
    'Heremus/WestWorks': ['WestWorks'],
    'Heremus/WestWorks/Refit': ['WestWorks', 'WW_Scree', 'WW_DryGrass'],
    'QuickSand': ['QS_Cableway'],
    'RediitBazaar/Textures': ['RediitBazaar_Color'],
    'RediitCamp/Canvas': ['CampCanvas_Ochre', 'CampCanvas_Oxide', 'CampCanvas_Sage'],
    'Vehere': ['VehereA', 'VehereB', 'VehereTavern', 'FelnisRefuge']
}
for folder, names in groups.items():
    for name in names:
        key = folder + '/T_' + name
        source = ue.load_object(None, '/Game/Art/' + key + '.T_' + name)
        if not source:
            raise RuntimeError('Missing ' + key)
        stem = 'T_' + name if folder == 'RediitCamp/Canvas' else key.replace('/', '_')
        task = ue.AssetExportTask()
        task.set_editor_property('object', source)
        task.set_editor_property('filename', str(DEST / (stem + '.tga')))
        task.set_editor_property('automated', True)
        task.set_editor_property('prompt', False)
        task.set_editor_property('replace_identical', True)
        task.set_editor_property('exporter', ue.TextureExporterTGA())
        if not ue.Exporter.run_asset_export_task(task):
            raise RuntimeError('Could not export ' + key)
ue.log('Normal map sources exported to ' + str(DEST))
