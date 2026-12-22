from pathlib import Path
import unreal as u
sp='/Game/Flipbooks/EnemyNpcFlipbooks/OverWorld/DeepHeremus/Spider/'
L=u.EditorAssetLibrary
tools=u.AssetToolsHelpers.get_asset_tools()
def cfg(o,**properties):
    for k,v in properties.items():
        o.set_editor_property(k,v)
    return o
def save(o):
    assert o.get_path_name().startswith(sp) and L.save_loaded_asset(o,False)
def imp():
    for d in ['South','East','West','North']:
        for state,total in [('Walk',6),('Idle',2)]:
            base='Spider'+state+d
            p=sp+base
            path=Path(__file__).resolve().with_name(base+'.png')
            task=cfg(u.AssetImportTask(),automated=True,filename=str(path),destination_path=sp.rstrip('/'),destination_name=base,replace_existing=True,save=False)
            tools.import_asset_tasks([task])
            assert task.imported_object_paths and task.imported_object_paths[0].split('.')[0].lower()==p.lower()
            t=L.load_asset(p)
            cfg(t,filter=u.TextureFilter.TF_NEAREST,srgb=True,compression_settings=u.TextureCompressionSettings.TC_EDITOR_ICON,
                mip_gen_settings=u.TextureMipGenSettings.TMGS_NO_MIPMAPS,address_x=u.TextureAddress.TA_CLAMP,address_y=u.TextureAddress.TA_CLAMP,
                chroma_key_texture=False)
            assert (t.blueprint_get_size_x(),t.blueprint_get_size_y())==(120*total,120)
            save(t)
            frames=[]
            for idx in range(total):
                name=base+'_Sprite_'+str(idx)
                spr=L.load_asset(sp+name) if L.does_asset_exist(sp+name) else tools.create_asset(name,sp.rstrip('/'),u.PaperSprite,u.PaperSpriteFactory())
                cfg(spr,source_texture=t,source_uv=u.Vector2D(120*idx,0),source_dimension=u.Vector2D(120,120),pixels_per_unreal_unit=1,
                    pivot_mode=u.SpritePivotMode.CENTER_CENTER)
                if state=='Idle':cfg(spr,sprite_collision_domain=u.SpriteCollisionMode.NONE)
                save(spr)
                frames.append(cfg(u.PaperFlipbookKeyFrame(),sprite=spr,frame_run=1 if state=='Walk' else 4))
            name='F_'+base
            if state=='Idle' and not L.does_asset_exist(sp+name):assert L.duplicate_asset(sp+'F_SpiderWalk'+d,sp+name)
            f=L.load_asset(sp+name)
            cfg(f,key_frames=frames,frames_per_second=8.)
            save(f)
            u.log('SILK animation '+name+' '+str(len(frames)))

