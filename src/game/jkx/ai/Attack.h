// Copyright (C) 2026 JKX
#pragma once

#include "../jk3sp/ai/Infantry.h"
#include "../weapon/JK2CombatPolicy.h"

namespace jkx {

// NPC_EnemyTooFar exempts a saber when choosing whom to chase. Once
// actually shooting, the blade must reach across the wielder's hull.
constexpr float NPCWeaponRange( weapon_t weapon, bool academyCampaign, bool alternate, float maximum, float blade,
								float halfWidth ) {
	if ( maximum > 0 ) {
		return maximum;
	}
	if ( weapon == weapon_t::WP_SABER ) {
		return blade > 0 ? blade + 1.5f * halfWidth : 48.0f;
	}
	const bool sniper = weapon == weapon_t::WP_DISRUPTOR || ( academyCampaign && weapon == weapon_t::WP_TUSKEN_RIFLE );
	return sniper && alternate ? 4096.0f : 1024.0f;
}

constexpr bool NPCCheckAttack( float aggression, float scale, float roll, int now, int shotTime ) {
	return aggression * ( scale == 0 ? 1.0f : scale ) >= roll * 4.0f && shotTime <= now;
}

constexpr bool SecondPistolJK3( bool reborn, int rank, bool matching, bool primary ) {
	return reborn && rank >= jk2::RANK_LT_COMM && primary && !matching;
}

constexpr int ShotSpacingSP( weapon_t weapon, bool academy, bool alternate, int skill, bool saboteur,
							 bool dual = false ) {
	if ( !academy && weapon == weapon_t::WP_THERMAL ) {
		return 3000 - skill * 500;
	}
	if ( academy && weapon == weapon_t::WP_BLASTER_PISTOL && dual ) {
		return skill == 0 ? 600 : skill == 1 ? 400 : 250;
	}
	if ( academy && weapon == weapon_t::WP_BLASTER_PISTOL && saboteur ) {
		return skill == 0 ? 900 : skill == 1 ? 600 : 400;
	}
	if ( weapon == weapon_t::WP_MELEE || ( academy && weapon == weapon_t::WP_TUSKEN_STAFF ) ) {
		return 1000;
	}
	return CinematicBurstSpacing( weapon, alternate, skill );
}

// ShootThink sets two deadlines. The first gates the next input. The
// second tells other actors how long to regard this one as attacking.
constexpr int NPCShotDelaySP( bool academy, int spacing, int burstCount, int jitter ) {
	return burstCount > 0 ? 0 : spacing + ( academy ? jitter : 0 );
}

constexpr int NPCDebounceSP( weapon_t weapon, bool academy, int spacing, int skill, int jitter ) {
	return weapon == weapon_t::WP_BOT_LASER ? 2000 - 500 * skill : spacing + ( academy ? jitter : 0 );
}

}
