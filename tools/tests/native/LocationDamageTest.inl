// Copyright (C) 2026 JKX
#include "../../../src/game/jkx/sp/DamagePolicy.h"

static_assert( jkx::RegionDamage( 7, 1 ) == 2 );
static_assert( jkx::RegionDamage( 7, 2 ) == 4 );
static_assert( jkx::RegionDamage( 7, 3 ) == 6 );
static_assert( jkx::RegionDamage( 7, 4 ) == 7 );
static_assert( jkx::RegionDamage( 7, 8 ) == 14 );
static_assert( jkx::RegionDamage( 0, 8 ) == 0 );
// A 39 point head hit on a hazard trooper is reduced to 3 before doubling.
static_assert( jkx::RegionDamage( jkx::HazardDamageJK3( 39, true, false, false ), 8 ) == 6 );
static_assert( jkx::RageHealthDamageJK3( 9, jkx::RegionDamage( 7, 8 ), true, false, false ) == 8 );
static_assert( jkx::RageHealthDamageJK3( 1, 100, true, false, false ) == 0 );
static_assert( jkx::RageHealthDamageJK3( 0, 100, true, false, false ) == 100 );
static_assert( jkx::RageHealthDamageJK3( 9, 14, false, false, false ) == 14 );
static_assert( jkx::RageHealthDamageJK3( 9, 14, true, true, false ) == 14 );
static_assert( jkx::RageHealthDamageJK3( 9, 14, true, false, true ) == 14 );

static bool CheckLocationBypass( ) {
	const jkx::gameTitle_t titles[] = { jkx::GAME_JK2, jkx::GAME_JK3 };
	for ( const jkx::gameTitle_t title : titles ) {
		if ( !jkx::NonLocationSpecificDamage( title, "repeater_alt_damage_npc_hard" ) ||
			 !jkx::NonLocationSpecificDamage( title, "rocket_damage_npc_easy" ) ||
			 !jkx::NonLocationSpecificDamage( title, "damage_force_grip" ) ||
			 jkx::NonLocationSpecificDamage( title, "repeater_primary_damage" ) ||
			 jkx::NonLocationSpecificDamage( title, "damage_saber_1" ) ||
			 jkx::NonLocationSpecificDamage( title, "flechette_pellet_damage" ) ) {
			return false;
		}
	}
	return jkx::NonLocationSpecificDamage( jkx::GAME_JK3, "concussion_damage" ) &&
		   !jkx::NonLocationSpecificDamage( jkx::GAME_JK3, "concussion_alt_damage" );
}

static_assert( !jkx::CanKillFromCommand( 6999, 2000 ) );
static_assert( jkx::CanKillFromCommand( 7000, 2000 ) );

#include "../../../src/game/jkx/combat/Overcharge.h"

static_assert( jkx::ElapsedPulses( 512, 1511, 512 ) == 0 );
static_assert( jkx::ElapsedPulses( 1511, 1512, 512 ) == 1 );
static_assert( jkx::ElapsedPulses( 1512, 3513, 512 ) == 2 );
static_assert( jkx::DecayExcess( 101, 100, 2 ) == 100 );
static_assert( jkx::DecayExcess( 90, 100, 2 ) == 90 );
static_assert( jkx::DecayExcess( 125, 100, 2 ) == 123 );
static_assert( jkx::MultiplayerDecay( jkx::gameVariant_t::JK2MP ) );
static_assert( jkx::MultiplayerDecay( jkx::gameVariant_t::JK3MP ) );
static_assert( !jkx::MultiplayerDecay( jkx::gameVariant_t::JK3SP ) );
