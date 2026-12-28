// Copyright (C) 2026 JKX
#pragma once

#include "../../weapon/JK2CombatPolicy.h"

class jkxNPC;

namespace jk2 {
struct squad_t;
}

namespace jkx {
void ClearSquadsJK3MP( );
void ShiftSquadsJK3MP( int msec );
void RefreshSquadsJK3MP( );
jk2::squad_t *CurrentSquadJK3MP( const jkxNPC &self );
jk2::squad_t *CombatSquadJK3MP( jkxNPC &self );
jkxNPC *GroupMemberJK3MP( const jk2::squad_t &group, int index );
void SetSquadStateJK3MP( jkxNPC &self, int state );
void CommandSquadJK3MP( jkxNPC &self );
void SquadContactJK3MP( jkxNPC &self, bool inPVS, bool visible, bool clearShot );
void SquadMemberKilledJK3MP( jkxNPC &self );
void InvestigationSpeechJK3MP( jkxNPC &actor, const char *key, int count );

enum class squadContactMP_t {
	None,
	Personal,
	Visible,
	ClearShot
};

constexpr squadContactMP_t SquadContactKindJK3MP( bool inPVS, bool visible, bool clearShot ) {
	if ( visible ) {
		return clearShot ? squadContactMP_t::ClearShot : squadContactMP_t::Visible;
	}
	return inPVS ? squadContactMP_t::Personal : squadContactMP_t::None;
}

// Unlike both campaigns, AI_ValidateGroupMember allows melee but
// excludes the stun baton. Emplaced and turret users are separate actors.
constexpr bool SquadWeaponJK3MP( weapon_t weapon ) {
	return weapon != weapon_t::WP_SABER && weapon != weapon_t::WP_THERMAL && weapon != weapon_t::WP_DISRUPTOR &&
		   weapon != weapon_t::WP_STUN_BATON;
}

// codemp's WP_BRYAR_PISTOL is the starting blaster pistol. The
// optional WP_BRYAR_OLD does not carry its morale modifier.
constexpr weapon_t SquadMoraleWeaponJK3MP( weapon_t weapon ) {
	return weapon == weapon_t::WP_BLASTER_PISTOL ? weapon_t::WP_BRYAR_PISTOL
		   : weapon == weapon_t::WP_BRYAR_PISTOL ? weapon_t::WP_NONE
												 : weapon;
}

constexpr bool SquadGoalJK3MP( bool shared, bool otherEnemy, bool inPVS ) {
	return shared || ( !otherEnemy && inPVS );
}

constexpr bool IdleSquadJK3MP( float distanceSquared, bool inPVS ) {
	return distanceSquared <= 384 * 384 && inPVS;
}

constexpr bool RecentSquadEnemyJK3MP( int now, int seen ) {
	return now - seen <= 7000;
}

constexpr bool MergeSquadsJK3MP( int count, int otherCount ) {
	return count + otherCount < 31;
}

// An ensign's death affects morale. Only a higher surviving officer
// prevents a panic, and only lower ranks can run for cover.
constexpr bool SteadyOfficerJK3MP( int rank ) {
	return rank > jk2::RANK_ENSIGN;
}

constexpr bool SquadPanicJK3MP( int rank, bool nearby, int roll ) {
	return rank < jk2::RANK_ENSIGN && ( nearby || roll > rank );
}
} // namespace jkx
