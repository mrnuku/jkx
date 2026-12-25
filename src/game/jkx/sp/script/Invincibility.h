#pragma once

#include "ActorPolicy.h"

namespace jkx {
// Script, Sith sword and twin healing all write the same PW_INVINCIBLE
// slot. Keep the saved timer names, but let each new write replace it.
inline bool ForceInvincibleSP( const idDict &args, int now ) {
	return InvincibilityActiveSP( args.GetBool( "force_invincible" ), now, args.GetInt( "twinInvincibleUntil" ),
								  args.GetInt( "swordInvincibleUntil" ) );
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
