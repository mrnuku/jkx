#pragma once

#include "../../mp/Charge.h"
#include "../../mp/DeathDrops.h"

class idPlayer;
class idActor;
class idVec3;

namespace jkx {

bool LaunchNPCWeaponJK3MP( idPlayer &caster, idActor &owner, int slot, int count, const idVec3 &velocity );

constexpr int RecoverySlotJK3MP( weapon_t weapon ) {
	for ( int i = 0; i < 16; ++i ) {
		if ( DroppableWeapon( i, true ) && ArenaWeapon( i, true ) == weapon ) {
			return i;
		}
	}
	return -1;
}

// CheckItemCanBePickedUpByNPC uses s.time, not trTime. LaunchItem
// leaves both s.time and activator zero even when tossed by client 0.
constexpr bool RecoverDropJK3MP( bool dropped, bool clientZeroActivator, bool unarmed, bool enemy, bool forced,
								 int pain, int surrender, int stamp, int now ) {
	return dropped && !clientZeroActivator && unarmed && enemy && !forced && pain < now && surrender < now &&
		   now - stamp >= 3000;
}

constexpr bool SurrenderJK3MP( bool armed, bool moved, bool reverse, bool busy, bool prone ) {
	// All affirmative NPC_CheckSurrender branches were commented out.
	// Only BSFlee can call NPC_Surrender on this server.
	return !armed && ( !moved || reverse ) && !busy && !prone;
}

constexpr bool SurrenderCueJK3MP( int previous, int now ) {
	return previous < now - 5000;
}

constexpr int RecoveryRadiusJK3MP( int halfWidth ) {
	return int( halfWidth * 0.75f );
}

} // namespace jkx
