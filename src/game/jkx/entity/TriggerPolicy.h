// Copyright (C) 2026 JKX
#pragma once

class idEntity;

namespace jkx {

bool TriggerActorSP( const idEntity &trigger, const idEntity &other );
bool TriggerFacingSP( const idEntity &trigger, const idEntity &other );

constexpr bool TriggerSideSP( int required, bool player, bool enemy, bool neutral ) {
	return !required || ( required == 1 && player ) || ( required == 2 && enemy ) || ( required == 3 && neutral );
}

// Only SP_trigger_multiple reads max_pilots. Trigger_once shares
// Touch_Multi but keeps its zero-initialized limit. Use_Multi bypasses it.
constexpr bool PilotQuotaJK3SP( bool touch, int flags, bool once, int active, int maximum ) {
	return !touch || !( flags & 32 ) || active < ( once ? 0 : maximum );
}

constexpr bool ConcealedByTrigger( float radius, bool eyesInside, bool firing ) {
	return radius != 0 && eyesInside && !firing;
}

// MULTIPLE lets another actor use the same frame. The player's aim stamp
// still excludes a second use by a player in that frame.
constexpr bool MultiTriggerReady( bool outcastMP, int flags, int now, int nextThink, int painDebounceTime, bool player,
								  int aimDebounceTime ) {
	if ( nextThink > now && ( outcastMP || !( flags & 2048 ) || ( painDebounceTime && painDebounceTime != now ) ) ) {
		return false;
	}
	return outcastMP || !player || aimDebounceTime != now;
}

constexpr bool TriggerTeamJK2MP( int flags, int side, int protectedTeam, bool friendlyFire ) {
	return ( !protectedTeam || protectedTeam != side || friendlyFire ) && ( !( flags & 2 ) || side == 1 ) &&
		   ( !( flags & 4 ) || side == 2 );
}

constexpr int NewTriggerOwnerJK3MP( int owner, int team1, int team2 ) {
	// A tie (including an empty volume) leaves the last owner in control.
	const int majority = team1 == team2 ? 0 : ( team1 > team2 ? 1 : 2 );
	return majority == owner ? 0 : majority;
}

constexpr bool TriggerTeamJK3MP( bool touch, bool siege, int allowed, int side ) {
	// Touch_Multi always checks alliedTeam. Direct use only checks clients
	// in Siege and may also arrive from another world entity.
	return !allowed || ( !touch && ( !siege || !side ) ) || allowed == side;
}

constexpr bool RetireTrigger( bool outcastMP, float wait ) {
	return wait < 0 || ( outcastMP && wait == 0 );
}

} // namespace jkx
