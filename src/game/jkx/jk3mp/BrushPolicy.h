// Copyright (C) 2026 JKX
#pragma once

namespace jkx {
enum class hullBurstJK3MP_t {
	OTHER,
	SURFACE,
	DEATH
};

// G_FlyVehicleDestroySurface credits the ship. DeathUpdate passes NULL
// (world) for the final explosion. Both means resolve to MOD_SUICIDE.
constexpr hullBurstJK3MP_t HullBurstJK3MP( bool vehicle, bool surface, bool death ) {
	return !vehicle	 ? hullBurstJK3MP_t::OTHER
		   : surface ? hullBurstJK3MP_t::SURFACE
		   : death	 ? hullBurstJK3MP_t::DEATH
					 : hullBurstJK3MP_t::OTHER;
}

// NPC_Begin can assign TEAM_FREE even when a spawner had a team.
// Only actors without a session team retain their authored side.
constexpr int ObjectiveTeamJK3MP( bool hasSession, int session, int authored ) {
	return hasSession ? session : authored;
}

// Raven's vehicle slide impact uses MOD_MELEE, as do the creature
// contact traces and player kicks. A vehicle projectile uses MOD_VEHICLE.
template<class Matches> constexpr bool BrushMeleeJK3MP( Matches matches ) {
	return matches( "damage_arena_punch" ) || matches( "damage_kick" ) || matches( "damage_kick_flip_mp" ) ||
		   matches( "academy_melee_damage" );
}

// G_Damage accepts MOD_ROCKET, MOD_ROCKET_HOMING and MOD_REPEATER_ALT,
// but none of their splash means. Other explosives have separate rules.
constexpr bool HeavyBrushHitMP( bool heavy, bool directOnly, bool detonated ) {
	return !heavy || !directOnly || !detonated;
}

constexpr bool BrushTeamProtected( bool protectedMode, bool friendlyFire, int protectedTeam, int attackingTeam,
								   int operatorTeam = 0 ) {
	return protectedMode && !friendlyFire && protectedTeam != 0 && protectedTeam == attackingTeam &&
		   ( !operatorTeam || protectedTeam == operatorTeam );
}
}
