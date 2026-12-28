// Copyright (C) 2026 JKX
#pragma once

#include "ActorPolicy.h"
#include "../../GameVariant.h"

namespace jkx {
// Script, Sith sword and twin healing all write the same PW_INVINCIBLE
// slot. Keep the saved timer names, but let each new write replace it.
inline bool ForceInvincibleSP( const idDict &args, int now ) {
	return InvincibilityActiveSP( args.GetBool( "force_invincible" ), now, args.GetInt( "twinInvincibleUntil" ),
								  args.GetInt( "swordInvincibleUntil" ) );
}

inline bool ActorDamageGuard( const idDict &args, gameTitle_t campaign, int now, bool noProtection = false ) {
	const bool god = args.GetBool( "actor_invincible" );
	if ( campaign == TITLE_UNSET ) {
		// Native and arena actors retain their direct flags. Campaign
		// deadlines belong only to the effective single-player title.
		return god || args.GetBool( "force_invincible" );
	}
	const bool bypass = ScriptBypassNPCSP( noProtection, god, args.GetBool( "script_undying" ) );
	return ScriptDamageGuardSP( campaign == GAME_JK3, god, ForceInvincibleSP( args, now ), bypass );
}

// player_die clears every powerup, including timed protection from a
// recharge or healing pulse. FL_GODMODE is a separate script flag.
inline void ClearForceInvincibleSP( idDict &args ) {
	args.Delete( "force_invincible" );
	args.Delete( "twinInvincibleUntil" );
	args.Delete( "swordInvincibleUntil" );
}

inline void SetForceInvincibleSP( idDict &args, bool scripted, int twinUntil = 0, int swordUntil = 0 ) {
	args.SetBool( "force_invincible", scripted );
	if ( twinUntil ) {
		args.SetInt( "twinInvincibleUntil", twinUntil );
	} else {
		args.Delete( "twinInvincibleUntil" );
	}
	if ( swordUntil ) {
		args.SetInt( "swordInvincibleUntil", swordUntil );
	} else {
		args.Delete( "swordInvincibleUntil" );
	}
}
}
