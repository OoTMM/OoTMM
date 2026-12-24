const carried = new Set([
  'can_swim', 'can_dive', 'can_dive_small', 'can_sink', 'can_hookshot', 'can_hookshot_short',
  'can_longshot', 'can_hookshot_underwater', 'hookshot_anywhere', 'longshot_anywhere',
  'climb_anywhere', 'can_use_deku_flower', 'can_jump_slash', 'glitch_megaflip',
  'can_form_zora', 'can_form_goron', 'can_form_deku', 'can_fly', 'air_movement',
  'can_crawl', 'underwater_walking', 'can_swim_or_sink', 'can_use_ice_arrow_platforms',
  'can_dive_deep', 'can_dive_big', 'can_use_farore', 'short_hook_anywhere',
]);

const burning_stick = new Set([
  ...carried,
  'can_use_bow', 'can_use_slingshot', 'can_boomerang', 'can_use_din', 'has_explosives',
  'can_play_emptiness', 'can_use_fire_arrows', 'can_use_ice_arrows', 'can_use_ice_arrow',
]);

export const blockedMacros = { carried, burning_stick };
