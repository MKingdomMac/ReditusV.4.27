"""Apply the field lens to Rediit Camp V2. Does not edit the Prologue or V1."""
import unreal as u

def field_lens(volume=None):
    if volume is None:
        volume,=[a for a in u.EditorLevelLibrary.get_all_level_actors()
                 if isinstance(a,u.PostProcessVolume) and a.get_actor_label()=='RC | Late afternoon']
    blur=u.EditorAssetLibrary.load_asset('/Game/Material/PostProcessingMaterial/M_GaussianBlur_Inst')
    assert blur
    volume.modify()
    post=volume.get_editor_property('settings')
    blend=post.get_editor_property('weighted_blendables')
    entries=[x for x in blend.get_editor_property('array') if x.get_editor_property('object')!=blur]
    lens=u.WeightedBlendable()
    lens.set_editor_property('weight',1.)
    lens.set_editor_property('object',blur)
    blend.set_editor_property('array',entries+[lens])
    post.set_editor_property('weighted_blendables',blend)
    # The original material supplies the whole near/far focus falloff.
    for key in ('depth_of_field_focal_distance','depth_of_field_sensor_width','depth_of_field_fstop'):
        post.set_editor_property('override_'+key,False)
    volume.set_editor_property('settings',post)
    volume.set_editor_property('enabled',True)
    volume.set_editor_property('unbound',True)
    assert volume.get_editor_property('settings').get_editor_property('weighted_blendables').get_editor_property('array')[-1].get_editor_property('object')==blur
