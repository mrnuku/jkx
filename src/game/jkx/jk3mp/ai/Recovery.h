// Copyright (C) 2026 JKX
#pragma once

#include "../../ai/NPCLoadout.h"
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

// Touch_Item excludes these classes even on an ALLOWNPC pickup. This
// is independent of which behavior dispatcher currently owns the NPC.
constexpr bool ItemClassJK3MP( const char *kind ) {
	const char *const excluded[] = { "atst", "gonk",   "mark1",	 "mark2",  "mouse", "probe",	"protocol", "r2d2",
									 "r5d2", "seeker", "remote", "rancor", "wampa", "ugnaught", "sentry" };
	for ( const char *name : excluded ) {
		if ( NPCNameMatch( kind, name ) ) {
			return false;
		}
	}
	return true;
}

constexpr bool ItemPermissionJK3MP( int flags, bool recovery ) {
	// ITMSF_ALLOWNPC permits contact independently of the old-drop
	// exception. ITMSF_NOPLAYER is defined but never tested in MP.
	return ( flags & 4 ) || recovery;
}

constexpr bool TakeHoldableJK3MP( int tag, int owned ) {
	return tag > 0 && tag <= 11 && !( owned & ( 1 << tag ) );
}

constexpr bool ItemActiveJK3MP( int until, int now ) {
	// G_RunFrame expires NPC powerups strictly after the deadline.
	return until > 0 && until >= now;
}

constexpr bool TakePowerupJK3MP( int tag, int seconds, int now, int &boon, int &ysalamiri ) {
	// WP_InitForcePowers returns before assigning ET_NPC a Force side.
	// Neither Enlightenment passes Touch_Item, even for a Jedi.
	if ( tag == 15 ) {
		boon	  = 0;
		ysalamiri = PowerupDeadlineMP( now, ysalamiri, seconds );
		return true;
	}
	if ( tag != 14 || ItemActiveJK3MP( ysalamiri, now ) ) {
		return false;
	}
	boon = PowerupDeadlineMP( now, boon, seconds );
	return true;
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
