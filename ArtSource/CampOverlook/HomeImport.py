"""Aseprite sheets, Paper2D, PaperZD, enemy and skill. Isolated camp editor only."""
from pathlib import Path
import unreal as u,json
art=Path(__file__).resolve().parent
D=Path("E:/ReditusBuilds/Observatory")
game=D/'Game'
assert Path(u.SystemLibrary.get_project_directory()).resolve()==game
data=game/'Content/TurnBasedJRPGTemplate/Blueprints/DataTable'
assert data.resolve().is_relative_to(game) if hasattr(Path,'is_relative_to') else game in data.resolve().parents
L=u.EditorAssetLibrary
E=u.EditorLevelLibrary
H=u.SpiderLab
tools=u.AssetToolsHelpers.get_asset_tools()
base='/Game/CampOverlook/Art/'
def log(*a):u.log('OBSERV '+' '.join(str(v) for v in a))
def edit(o,**kw):
 for k,v in kw.items():o.set_editor_property(k,v)
 return o
def save(o):
 assert o.get_path_name().startswith((base,'/Game/TurnBasedJRPGTemplate/Blueprints/DataTable/DT_Enemies.','/Game/TurnBasedJRPGTemplate/Blueprints/DataTable/DT_Skills.'))
 assert L.save_loaded_asset(o,False)
def ensure(k,c,f):
 return L.load_asset(base+k) if L.does_asset_exist(base+k) else tools.create_asset(k,base[:-1],c,f())
def cmd(k,fields):
 (game/'Saved/House.tsv').write_text('\n'.join(x+'\t'+y for x,y in fields.items()),encoding='utf8')
 u.SystemLibrary.execute_console_command(E.get_editor_world(),'Camp.House '+k)
def sheet(tag,w,h,n,cols,ppu=1.):
 k='T_RC2_'+tag
 task=edit(u.AssetImportTask(),automated=True,filename=str(art/(k+'.png')),destination_path=base[:-1],destination_name=k,replace_existing=True,save=False)
 tools.import_asset_tasks([task])
 assert task.imported_object_paths,k
 tex=edit(L.load_asset(base+k),filter=u.TextureFilter.TF_NEAREST,srgb=True,compression_settings=u.TextureCompressionSettings.TC_EDITOR_ICON,
  mip_gen_settings=u.TextureMipGenSettings.TMGS_NO_MIPMAPS,address_x=u.TextureAddress.TA_CLAMP,address_y=u.TextureAddress.TA_CLAMP)
 assert tex.blueprint_get_size_x()==cols*w
 save(tex)
 ss=[]
 for i in range(n):
  s=ensure('S_RC2_%s_%02d'%(tag,i),u.PaperSprite,u.PaperSpriteFactory)
  edit(s,source_texture=tex,source_uv=u.Vector2D(w*(i%cols),h*(i//cols)),source_dimension=u.Vector2D(w,h),pixels_per_unreal_unit=ppu,
       pivot_mode=u.SpritePivotMode.CENTER_CENTER,sprite_collision_domain=u.SpriteCollisionMode.NONE)
  save(s);ss.append(s)
 log('sprites',tag,n)
 return ss
def book(k,ss,hz,runs=None):
 b=ensure('F_RC2_'+k,u.PaperFlipbook,u.PaperFlipbookFactory)
 edit(b,frames_per_second=float(hz),key_frames=[edit(u.PaperFlipbookKeyFrame(),sprite=x,frame_run=t) for x,t in zip(ss,runs or [1]*len(ss))])
 save(b)
 return b
def conversation():
 book('Dandelion',sheet('Dandelion',160,84,21,4),9)
 book('AugustusCounsel',sheet('AugustusCounsel',72,72,4,4),1)
def make_art():
 conversation()
 book('Porridge',sheet('Porridge',228,110,17,4),8)
 cat=sheet('HearthCat',96,72,20,5,1.5)
 book('HearthCat',cat[:12],12,[6,4,4,4,4,3,2,5,1,1,3,6])
 book('HearthRun',cat[12:],16)
 return battle_cat()
def battle_cat():
 f=sheet('HisHissness',192,144,22,4)
 def action(tag,poses,rate,runs=None):
  return book('Hiss'+tag,[f[i] for i in poses],rate,runs)
 book('HissRake',sheet('HissRake',192,176,6,3),20)
 # The party is on the left when the house cat grows outside.
 action('Guard',[21,16,17,18,17,16],10,[8,3,2,4,2,3])
 # Contact on frame 6 just before the area damage at 0.52s.
 action('Fever',[3,4,8,9,10,11,7,3,1],12,[1,1,1,3,1,1,1,1,1])
 return {'Idle':book('HissIdle',sheet('HissBreath',192,144,20,4),10,[2,2,2,2,2,1,1,2,2,2,1,2,2,2,2,2,2,2,2,2]),
   'Walk':action('Run',[4,5,6,7],10,[1,1,2,1]),
   'Staggered':action('Stagger',[13],1),
   'Attack':action('Bite',[2,4,5,6,7,3,1],10,[1,1,1,2,1,1,1]),
   'Hit':action('Hurt',[13,3,1],9),
   'Dies':action('Down',[12,13,14,15],8,[2,2,1,4])}
def chess():
 # The two Paper2D components run independently of any paused sequence.
 # Use the original character origins, interactions and patrol settings.
 frames=sheet('Chess',112,72,16,4)
 actors={a.get_name():a for a in E.get_all_level_actors()}
 for name,offset,wait in [('Girl',0,7),('Boy',8,43)]:
  poses=[frames[offset+i] for i in (0,1,2,3,4,5,6,7,0)]
  loop=book('Chess'+name,poses,12,[wait,3,2,3,2,3,2,4,53-wait])
  actor=actors[name+'Child_2']
  actor.modify()
  # The NPC's facing logic reselects this property on BeginPlay. Assign
  # the seated pose to that direction as well as to the preview sprite.
  if name=='Boy':assert H.set_field(actor,'West Flipbook',"PaperFlipbook'"+loop.get_path_name()+"'")
  p=actor.get_component_by_class(u.PaperFlipbookComponent)
  log('Seated',name,p.get_world_location(),p.get_world_scale(),p.get_flipbook().get_name())
  p.modify()
  p.set_mobility(u.ComponentMobility.MOVABLE)
  p.set_flipbook(loop)
  p.set_looping(True)
  p.play_from_start()
  assert p.get_flipbook()==loop
  log('Chess gestures',name,p.get_flipbook().get_name(),[v[:100] for v in u.SpiderLab.fields(actor,True) if 'Idle' in v or 'Flipbook' in v][:6])

def zd(books):
 src='/Game/TurnBasedJRPGTemplate/Animations/2DAnimations/BattleAnimSources/EnemyUnits/DeepHeremus/EmberSkitter/'
 refs={}
 def copy(name,to):
  a=L.load_asset(src+name)
  assert a,name
  c=L.load_asset(base+to) if L.does_asset_exist(base+to) else L.duplicate_asset(src+name,base+to)
  assert c,to
  refs[a.get_path_name()]=c.get_path_name()
  return c
 source=copy('AS_EmberSkitter','AS_HisHissness')
 seqs=[edit(copy('AnimSequences/AZ_EmberSkitter'+name,b.get_name().replace('F_RC2_','AZ_')),anim_data_source=[b]) for name,b in books.items()]
 bp=copy('ABP_EmberSkitter','ABP_HisHissness')
 cmd('zd',refs)
 assert H.compile_asset(bp)
 for o in [source,*seqs,bp]:save(o)
 cls=u.load_class(None,bp.get_path_name()+'_C')
 assert cls and cls.get_class().get_name()=='PaperZDAnimBPGeneratedClass'
 log('PaperZD ready',cls.get_path_name())
 return cls
def rows(k):
 dt=L.load_asset('/Game/TurnBasedJRPGTemplate/Blueprints/DataTable/DT_'+k)
 return dt,{str(n):dict(str(v).split('=',1) for v in H.read_enemy(dt,n)) for n in u.DataTableFunctionLibrary.get_data_table_row_names(dt)}
def field(r,key):return next(v for k,v in r.items() if k==key or k.startswith(key+'_'))
def tables(cls):
 for k,id,origin in [('Skills','CatScratchFever','EarthSlam'),('Enemies','HisHissness','EmberSkitter')]:
  dt,old=rows(k)
  if k=='Skills':
   values=dict(DisplayName='NSLOCTEXT("ReditusSkills","CatScratchFever","Cat Scratch Fever")',
    ShortDescription='NSLOCTEXT("ReditusSkills","CatScratchShort","One sweeping claw strike inflicts Berserk on the party.")',
    LongDescription='NSLOCTEXT("ReditusSkills","CatScratchLong","His Hissness rakes the whole party with one paw, dealing physical damage and inflicting Berserk.")',
    BuffDebuff=field(old['MacyOverdrive'],'BuffDebuff'),DamageMultiplier='1.65',AttackElement='Phys',MPCost='0',AlwaysHIt='False',ProjectileID='None')
  else:
   skills=old['ScrapCrew']['Skills'].replace('MolotovCocktail','CatScratchFever').replace('0.600000','0.35').replace('0.400000','0.65')
   assert 'CatScratchFever' in skills
   values=dict(DisplayName='NSLOCTEXT("ReditusEnemies","HisHissness","His Hissness")',
      Description='NSLOCTEXT("ReditusEnemies","HisHissnessDesc","Lord of the hearth. Tolerates neither trespassers nor cold porridge.")',
      SpriteThumbnail=L.load_asset(base+'S_RC2_HisHissness_00').get_path_name(),EnemyClass='Beast',
      FirstLevelStats='(MaxHP=99000,MaxMP=300,Attack=920,MagicalAttack=740,Defense=385,Speed=88,Hit=150,MagicDefense=325,ActionTime=1.100000,MaxOverdrivePoints=200.000000)',
      LastLevelStats='(MaxHP=99999,MaxMP=999,Attack=999,MagicalAttack=900,Defense=580,Speed=110,Hit=210,MagicDefense=560,ActionTime=1.000000)',
      ExpReward='0',GoldReward='0',Drops='()',LegacyStatusImmunityClasses='()',StatusImmunities='()',Skills=skills,
      BattleSpriteScale='2.0',Pixel2DZOffset='50.0',bCanEnterOverdrive='False',bCanUseAMP='False',
      PaperZDAnimClass="PaperZDAnimBPGeneratedClass'"+cls.get_path_name()+"'")
  cmd('row '+id+' '+origin,values)
  _,current=rows(k)
  assert id in current,id
  new=current.pop(id)
  old.pop(id,None)
  assert old==current
  save(dt)
  log('inserted',id,len(old),'existing rows preserved')
  (D/(id+'.json')).write_text(json.dumps(new,indent=1))
if __name__=='__main__':tables(zd(make_art()))

