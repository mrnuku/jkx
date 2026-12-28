// Copyright (C) 2026 JKX
#pragma once

class idEntity;

namespace jkx {

enum class npcTeamMP_t {
	Free,
	Enemy,
	Player,
	Neutral
};

bool ArenaBeast( const char *kind );

// Beast defaults compare the age of a body before giving up on it.
// An entity that has gone stale or hidden must still be forgotten.
constexpr bool DropDeadEnemyJK3MP( bool dead, bool arenaBeast ) {
	return dead && !arenaBeast;
}

npcTeamMP_t ArenaNPCSide( const idEntity &actor, bool opponent = false, bool retaining = false );

// NPC_ValidEnemy treats FFA clients as player allies. The older ValidEnemy
// retention check instead switches on the session's red/blue team alone.
constexpr npcTeamMP_t PlayerTeamJK3MP( bool teamGame, bool red, bool retaining ) {
	return teamGame	   ? ( red ? npcTeamMP_t::Enemy : npcTeamMP_t::Player )
		   : retaining ? npcTeamMP_t::Neutral
					   : npcTeamMP_t::Player;
}

constexpr bool EnemyTeamJK3MP( npcTeamMP_t own, npcTeamMP_t sought, npcTeamMP_t other, bool sameClass, bool rampaging,
							   bool threatensAlly ) {
	return own != other && ( sought == other || ( sought == npcTeamMP_t::Free && !sameClass ) || rampaging ||
							 ( other == npcTeamMP_t::Free && threatensAlly ) );
}

constexpr bool RetainEnemyJK3MP( npcTeamMP_t own, npcTeamMP_t sought, npcTeamMP_t other ) {
	return own != other && ( other == npcTeamMP_t::Free || sought == npcTeamMP_t::Free || sought == other );
}

constexpr bool EnemyInRangeJK3MP( float distanceSq, float eyeDistanceSq, float sight, bool replacement,
								  float weaponRange ) {
	return replacement ? eyeDistanceSq <= sight * sight && distanceSq <= weaponRange * weaponRange
					   : distanceSq <= sight * sight;
}

constexpr bool NPCWatcherJK3MP( bool spectator, int weaponSlot ) {
	// Native slot zero is a pistol, not Raven WP_NONE.
	return !spectator && weaponSlot >= 0;
}

}
