// Copyright (C) 2026 JKX
#pragma once

namespace jkx {

// ClientSpawn applies these to the selected start, not to the world or
// the player's model. NOWEAPON is evaluated after restoring carried gear.
enum campaignSpawnFlag_t {
	KEEP_PREV_SP  = 1,
	STUN_BATON_SP = 32,
	NO_WEAPON_SP  = 64
};

inline void InitForcePowersSP( idDict &args, bool academy, bool devmap ) {
	// Academy reserves the full test loadout for devmaps. Outcast relies on
	// its opening ICARUS orders to take the powers away on early levels.
	const bool full = !academy || devmap;
	args.SetInt( "saber_offense", full ? 3 : 1 );
	args.SetInt( "saber_defense", full ? 3 : 1 );
	args.SetInt( "saber_throw", full ? 2 : 0 );
	args.SetInt( "force_heal_level", full ? 2 : 0 );
	args.SetInt( "force_jump_level", full ? 2 : 0 );
	args.SetInt( "force_push_level", full ? 1 : 0 );
	args.SetInt( "force_pull_level", full ? 1 : 0 );
	args.SetInt( "force_speed_level", full ? 2 : 0 );
	args.SetInt( "force_lightning_level", full ? 1 : 0 );
	args.SetInt( "force_mindtrick_level", full ? 2 : 0 );
	args.SetInt( "force_grip_level", full ? 2 : 0 );
	if ( academy ) {
		args.SetInt( "force_rage_level", full );
		args.SetInt( "force_protect_level", full );
		args.SetInt( "force_absorb_level", full );
		args.SetInt( "force_drain_level", full );
		args.SetInt( "force_sight_level", full );
	}
}

}
