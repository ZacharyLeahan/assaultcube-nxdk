.section .rdata,"dr"
.macro asset_file name path
.p2align 4
.globl _\name
_\name:
.incbin "generated/\path\().bin"
.globl _\name\()_end
_\name\()_end:
.endm
.macro asset name
asset_file \name \name
.endm
asset world
asset deltas
asset cell_light
asset gpu_geometry
asset prop_triangles
asset hud_poses
asset bot_poses

asset knife
asset usp
asset pistol_reload
asset pistol_akreload
asset tick9
asset tick11
asset auto
asset auto_reload
asset sub
asset sub_reload
asset shotgun
asset shotgun_reload
asset carbine
asset carbine_reload
asset sniper
asset sniper_reload
asset clip_empty
asset ric1
asset ric2
asset ric3
asset waterimpact
asset jump
asset land
asset step
asset footsteps
asset crouch
asset watersteps
asset watercrouch
asset crouch_in
asset crouch_out
asset pain1
asset pain2
asset pain3
asset pain4
asset pain5
asset pain6
asset gib
asset die1
asset die2
asset splash1
asset splash2
asset pickup_ammo_clip
asset pickup_health
asset pickup_helmet
asset pickup_armour
asset change_gun
.set "@feat.00", 1

asset grenade_pull
asset grenade_throw
asset grenade_bounce1
asset grenade_bounce2
asset grenade_exp

asset_file second_world ac_desert2/world
asset_file second_deltas ac_desert2/deltas
asset_file second_cell_light ac_desert2/cell_light
asset_file second_gpu_geometry ac_desert2/gpu_geometry
asset_file second_prop_triangles ac_desert2/prop_triangles
