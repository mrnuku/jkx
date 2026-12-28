// Copyright (C) 2026 JKX
#pragma once

#include "../../GameVariant.h"
#include "../../weapon/WeaponIdentity.h"

namespace jkx {
// NPC_Begin matches even in a cinematic. ClientThink only follows later
// changes outside the camera, until a script takes over this actor's weapon.
constexpr bool MatchPlayerWeaponSP( gameVariant_t variant, bool kyle, bool player ) {
	return variant == gameVariant_t::JK2SP ? kyle : variant == gameVariant_t::JK3SP && player;
}

constexpr weapon_t MatchedWeaponSP( gameVariant_t variant, weapon_t weapon, bool initial, bool camera,
									bool emplaced = false ) {
	if ( ( !initial && camera ) || ( !emplaced && weapon == weapon_t::WP_NONE ) ) {
		return weapon_t::WP_NONE;
	}
	// The internal enum puts the old Bryar before the det pack. In
	// Academy it is an NPC weapon *after* the concussion rifle.
	if ( variant == gameVariant_t::JK3SP ) {
		if ( !emplaced && ( weapon == weapon_t::WP_CONCUSSION || weapon == weapon_t::WP_BLASTER_PISTOL ) ) {
			return weapon;
		}
		return emplaced || weapon > weapon_t::WP_DET_PACK || weapon == weapon_t::WP_BRYAR_PISTOL
				   ? weapon_t::WP_BLASTER_PISTOL
				   : weapon;
	}
	if ( variant == gameVariant_t::JK2SP ) {
		return emplaced || weapon > weapon_t::WP_DET_PACK ? weapon_t::WP_BRYAR_PISTOL : weapon;
	}
	return weapon_t::WP_NONE;
}

enum class followerCombat_t {
	WATCH,
	SHOOT,
	HUNT
};

constexpr followerCombat_t FollowLeaderAttackJK3( bool armed, bool saber, bool healRosh, bool temporary ) {
	if ( !armed || healRosh ) {
		return followerCombat_t::WATCH;
	}
	return saber && !temporary ? followerCombat_t::HUNT : followerCombat_t::SHOOT;
}

// NPC_BSDefault filters the last alert only in Outcast. Its follower
// remembers even a friendly alert before validating the owner.
enum class alertResponse_t {
	SKIP_REPEAT,
	INSPECT,
	REMEMBER
};

constexpr alertResponse_t CompanionAlert( gameVariant_t variant, bool following, bool repeated ) {
	if ( variant == gameVariant_t::JK3SP ) {
		return alertResponse_t::INSPECT;
	}
	if ( following ) {
		return alertResponse_t::REMEMBER;
	}
	return repeated ? alertResponse_t::SKIP_REPEAT : alertResponse_t::INSPECT;
}

constexpr float LeaderDistance( bool academy, float authored ) {
	return authored > 0.0f ? authored : ( academy ? 110.0f : 96.0f );
}

// Academy tests the evade radius before the authored steering radius.
// A suspended follower must neither pursue nor back away.
constexpr float FollowBackupJK3( bool grounded, bool blocked ) {
	return grounded && !blocked ? 65.0f : 0.0f;
}

constexpr bool CloseOnLeaderJK3( float distance, float followDist, bool grounded, bool blocked ) {
	return grounded && !blocked && distance >= 65.0f && distance >= followDist;
}

constexpr bool WithinBackupRangeJK2( float horizontalSquared, float followDist ) {
	return horizontalSquared <= followDist * 0.5f * ( followDist * 0.5f );
}

// Both ordinary SP behavior loops run at FRAMETIME. A saber specialist
// schedules its own combat decisions outside this default scan.
constexpr bool DefaultScanDue( int now, int lastCheck, bool hasEnemy, bool ignoreEnemies ) {
	return !hasEnemy && !ignoreEnemies && now - lastCheck >= 100;
}

constexpr bool ReleaseLeaderJK3( bool following, bool assigned, int health ) {
	return following && ( !assigned || health <= 0 );
}

constexpr bool SurrenderEnabled( bool enabled, bool academy, bool fearfulCivilian ) {
	return enabled || ( academy && fearfulCivilian );
}

constexpr bool SurrenderRoleJK3( bool saber, bool boss, bool subboss, bool roshDark, bool healer ) {
	return !saber && !boss && !subboss && !roshDark && !healer;
}

constexpr bool WeaponSearchJK3( bool recent, bool prisoner, int rank, int civilianRank ) {
	return recent && !prisoner && rank > civilianRank;
}

constexpr int WeaponRetryJK3( int delay, bool accepted ) {
	return accepted ? 10 * delay : delay;
}

constexpr bool EscapePointJK3( float actorDistanceSquared, float threatDistanceSquared, bool cover ) {
	return cover && actorDistanceSquared < 512.0f * 512.0f && threatDistanceSquared >= 128.0f * 128.0f;
}

constexpr bool EscapeNodeJK3( float currentDistanceSquared, float candidateDistanceSquared, float bestSquared ) {
	return candidateDistanceSquared > currentDistanceSquared && candidateDistanceSquared > bestSquared;
}

constexpr bool WanderPathJK3( int draw ) {
	return draw < 9;
}

constexpr bool FleeThreatRecentJK3( int now, int seen ) {
	return seen > 0 && now - seen < 3000;
}
} // namespace jkx
