"""Camp V2 salvage props. Run install() on the loaded map after importing Cargo."""
import unreal as u

ROOT='/Game/CampOverlook/Art/'
E=u.EditorLevelLibrary
V=u.Vector

def tags(actor,*add):
    actor.set_editor_property('tags',list(dict.fromkeys([str(t) for t in actor.get_editor_property('tags')]+list(add))))

def install():
    world=E.get_editor_world()
    assert world.get_name()=='RediitCampV2'
    actors=list(E.get_all_level_actors())
    placed={a.get_actor_label():a for a in actors if a.actor_has_tag('RC_CargoArt')}
    mus=u.EditorAssetLibrary.load_asset(ROOT+'M_RC2_Cargo')
    assert mus
    def update(a,key,location,scale,rotate=False,motor=False):
        mesh=u.EditorAssetLibrary.load_asset(ROOT+'SM_RC2_'+key)
        assert mesh
        a.modify()
        c=a.static_mesh_component
        c.modify()
        c.set_mobility(u.ComponentMobility.MOVABLE if motor else u.ComponentMobility.STATIC)
        c.set_editor_property('static_mesh',mesh)
        c.set_material(0,mus)
        overhead=key in ('Feeder','FeederEast')
        c.set_cast_shadow(not overhead)
        a.set_actor_location(location,False,True)
        a.set_actor_scale3d(scale)
        # Keep the parked wagons, their shafts and all other cargo on the
        # camp's cardinal grid, including the shared battle scene.
        yaw=0 if rotate else round(a.get_actor_rotation().yaw/90)*90
        a.set_actor_rotation(u.Rotator(0,0,yaw),True)
        tags(a,'RC_CargoArt')
        # Battle-scene dressing never blocks a participant or a scripted move.
        solid=not motor and not overhead and not a.actor_has_tag('RC_Practice')
        a.set_actor_enable_collision(solid)
        c.set_collision_profile_name('BlockAll' if solid else 'NoCollision')
        if solid:
            c.set_editor_property('can_character_step_up_on',u.CanBeCharacterBase.ECB_NO)
            c.set_collision_response_to_channel(u.CollisionChannel.ECC_CAMERA,u.CollisionResponseType.ECR_IGNORE)
            tags(a,'RC_SolidCargo')
        if motor:
            tags(a,'RC_MillRotor')
            if key=='Flywheel':tags(a,'RC_Dynamo')
    def place(key,label,point,s=1.):
        name='RC | '+label
        actor=placed.get(name)
        if not actor:
            if hasattr(u,'SilkBuilder'):
                actor=u.SilkBuilder.place(world,u.StaticMeshActor,point,u.Rotator())
            else:
                actor=E.spawn_actor_from_object(u.EditorAssetLibrary.load_asset(ROOT+'SM_RC2_'+key),point)
            actor.set_actor_label(name)
            actor.set_folder_path('Overlook/Salvage')
        update(actor,key,point,V(s,s,s),True,key in ('Rotor','Flywheel'))
        return actor
    for a in actors:
        p=a.get_actor_location()
        if p.z>1000:continue
        if a.get_class().get_name()=='BP_LootContainerJar_C':
            # Preserve the original inventory, loot ID, billboard and interaction child.
            # The old solid box sat behind the pot. Its replacement follows the new art.
            a.modify()
            for sprite in a.get_components_by_class(u.PaperSpriteComponent):
                sprite.modify()
                sprite.set_visibility(False,False)
                sprite.set_hidden_in_game(True,False)
                sprite.set_collision_profile_name('NoCollision')
            for box in a.get_components_by_class(u.BoxComponent):
                if box.get_name()=='box collision':
                    box.modify()
                    box.set_collision_profile_name('NoCollision')
            place('Amphora','Salvage pot '+a.get_name(),V(p.x,p.y-5,p.z-44),.99)
            continue
        if not isinstance(a,u.StaticMeshActor):continue
        mesh=a.static_mesh_component.get_editor_property('static_mesh')
        if not mesh:continue
        k=mesh.get_name()
        if k in ('SM_RC2_OreCart','SM_RC2_Stores','SM_RC2_Stool'):
            # Turn the shafts away from the house threshold and smithy stock.
            if k=='SM_RC2_OreCart' and a.get_name() in ('Court_RCOreCart_384','Court_RCOreCart_11'):
                a.modify()
                a.set_actor_rotation(u.Rotator(0,0,180),True)
                if a.get_name()=='Court_RCOreCart_384':p=V(1914,210,p.z)
            update(a,k[7:],p,a.get_actor_scale3d())
        elif a.get_name()=='Court_RCT_HeremusFoliage4_Mesh9_124':
            # Keep the approach to the wagon clear beside Augustus's home.
            a.modify()
            a.set_actor_location(V(-832,244,p.z),False,True)
        elif k in ('Barrel','SM_Barrel_01','SM_Bucket_2'):
            center,ext=a.get_actor_bounds(False)
            bucket=k=='SM_Bucket_2'
            r=min(ext.x/18,1.) if bucket else ext.z/32
            update(a,'Pail' if bucket else 'Cask',V(center.x,center.y,max(-1.,center.z-ext.z)),V(r,r,r),True)
    # Keep a broad lane between each plinth and the nearest dwelling or find.
    for name,x,y,s in [('West',-3097,2060,1.),('East',3780,3224,.91),('South',-2650,3900,1.03)]:
        pos=V(x,y,-1.)
        place('Windpump',name+' wind generator',pos,s)
        place('Rotor',name+' vanes',pos+V(0,32,276)*s,s)
        place('Flywheel',name+' pulley',pos+V(75,41,59)*s,s)
        # The east line runs behind the vanes. Its terminal is inland of
        # the generator, clear of the rear wall and the nearby pickup.
        east=name=='East'
        line=pos+V(0,-18,0)*s
        wire=place('FeederEast' if east else 'Feeder',name+' service wires',line,s)
        relay=place('Relay',name+' relay station',line+V(-375 if east else 365,0,0)*s,s)
        tags(wire,'RC_Overhead')
        tags(relay,'RC_Relay')
    built=list(E.get_all_level_actors())
    u.log('OBSERV solid salvage {} rotors {} flashback {}'.format(*[sum(a.actor_has_tag(t) for a in built) for t in ['RC_SolidCargo','RC_MillRotor','RC_FlashbackBuilding']]))
