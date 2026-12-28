import unreal as u, math,random,json
from pathlib import Path
E,L=u.EditorLevelLibrary,u.EditorAssetLibrary
V,R=u.Vector,u.Rotator
root='/Game/CampOverlook'
def nm(a):return a.get_name()
def prop_yaw(name,yaw):
 return round(yaw/90)*90 if name in ('OreCart','Stores','Stool','Cask','Pail','Amphora','CourtBench') else yaw
def log(*args):u.log('OBSERV '+' '.join(str(a) for a in args))
def mesh(name):
 m=L.load_asset(root+'/Art/SM_RC2_'+name)
 assert m,name
 return m
def setp(a,**kw):
 for k,v in kw.items():a.set_editor_property(k,v)
 return a
def spawn(world,cls,x,y,z,label,folder):
 a=u.SilkBuilder.place(world,cls,V(x,y,z),R())
 a.set_actor_label('RC | '+label)
 a.set_folder_path('Overlook/'+folder)
 return a
def layers(world,sets):
 entries=[]
 for label,x,y,z,collide,cells in sets:
  a=spawn(world,u.TileMapTerrainActor,x,y,z,label,'Tile Map')
  palette=list(dict.fromkeys(cells.values()))
  defs=[setp(u.TileMapTileDefinition(),mesh=mesh('Tile'+n),tile_name=n) for n in palette]
  setp(a,grid_size=100.,block_mesh=mesh('Tile'+palette[0]),tile_palette=defs,generate_collision=collide,use_continuous_terrain_prototype=False,default_terrain_material=None)
  entries.append(('grid '+nm(a)+' '+ ' '.join('%d %d %d %d'%(i,j,h,1+palette.index(n)) for (i,j,h),n in cells.items()),a,len(cells)))
 (Path(u.SystemLibrary.get_project_saved_directory()).resolve()/'CampLayout.txt').write_text('\n'.join(s for s,a,n in entries))
 u.SystemLibrary.execute_console_command(world,'Camp.Layout apply')
 for s,a,n in entries:
  cnt=len(a.get_editor_property('occupied_blocks'))
  log(a.get_actor_label(),cnt,a.get_actor_bounds(False))
  assert cnt==n,(cnt,n)

