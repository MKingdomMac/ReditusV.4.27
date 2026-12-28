"""Wind cycles drawn in Canopy.lua. Build only in the staging project."""
from pathlib import Path
import unreal as u
A=Path(__file__).resolve().parent
L=u.EditorAssetLibrary
art='/Game/CampOverlook/Art'
tree_base='/Game/Flipbooks/MiscAssets/Trees/GreenSwaying/Animated_Tree2'
types=['GardenPear','BluffOak','SilverBirch','SaltPine']
tools=u.AssetToolsHelpers.get_asset_tools()
def setp(o,**kw):
    for k,v in kw.items():o.set_editor_property(k,v)
    return o
def save(obj):
    assert obj.get_path_name().startswith(art+'/')
    assert L.save_loaded_asset(obj,False)
def wind_assets():
    assert Path(u.SystemLibrary.get_project_directory()).resolve()==Path('E:/ReditusBuilds/Observatory/Game')
    for kind in types:
        tex='T_RC2_'+kind
        t=setp(u.AssetImportTask(),automated=True,filename=str(A/(tex+'.png')),destination_path=art,destination_name=tex,replace_existing=True,save=False)
        tools.import_asset_tasks([t])
        assert t.imported_object_paths
        obj=L.load_asset(art+'/'+tex)
        setp(obj,filter=u.TextureFilter.TF_NEAREST,srgb=True,compression_settings=u.TextureCompressionSettings.TC_EDITOR_ICON,
             mip_gen_settings=u.TextureMipGenSettings.TMGS_NO_MIPMAPS,address_x=u.TextureAddress.TA_CLAMP,address_y=u.TextureAddress.TA_CLAMP,chroma_key_texture=False)
        assert (obj.blueprint_get_size_x(),obj.blueprint_get_size_y())==(768,768)
        save(obj)
        frames=[]
        for i in range(16):
            name='S_RC2_'+kind+'_%02d'%i
            p=art+'/'+name
            sprite=L.load_asset(p) if L.does_asset_exist(p) else tools.create_asset(name,art,u.PaperSprite,u.PaperSpriteFactory())
            setp(sprite,source_texture=obj,source_uv=u.Vector2D(192*(i%4),192*(i//4)),source_dimension=u.Vector2D(192,192),pixels_per_unreal_unit=1.,
                 pivot_mode=u.SpritePivotMode.BOTTOM_CENTER,sprite_collision_domain=u.SpriteCollisionMode.NONE)
            save(sprite)
            frames.append(setp(u.PaperFlipbookKeyFrame(),sprite=sprite,frame_run=1))
        path=art+'/F_RC2_'+kind
        if not L.does_asset_exist(path):assert L.duplicate_asset(tree_base,path)
        fb=L.load_asset(path)
        setp(fb,key_frames=frames,frames_per_second=8.)
        save(fb)
        u.log('OBSERV Wind '+kind+' '+str(len(frames)))

