// Copyright (C) 2026 JKX
#pragma once

#include "DamagePolicy.h"
#include "../jk3sp/ai/Mechanical.h"
#include "../combat/HitLocation.h"
#include "../force/Powers.h"
#include "../weapon/Blaster.h"
#include "../weapon/JK2CombatPolicy.h"

namespace jkx {

inline int CheckArmorNPC( idActor &target, const idDict &damageDef, int damage ) {
	const int armor = target.spawnArgs.GetInt( "npc_shield" );
	if ( damage <= 0 || damageDef.GetBool( "noArmor" ) ) {
		return damage;
	}
	if ( target.GetGameTitle( ) == GAME_JK3 && ForceClass( target, "assassin_droid" ) ) {
		// Academy checks these immunities even at zero armor. Mark rockets
		// and bolts use MOD_ENERGY, unlike handheld blasters and repeaters.
		const char		 *name		= damageDef.GetString( "classname" );
		const char *const ignored[] = {
			"damage_openq4_slime",	 "damage_openq4_lava", "damage_openq4_drown",  "damage_noair",
			"damage_boba_flame",	 "damage_force_grip",  "damage_force_drain",   "damage_impact",
			"damage_vehicle_impact", "noghri_gas_damage",  "academy_melee_damage", "academy_heavy_melee_damage",
			"damage_kick",			 "damage_grab_sp",	   "damage_beast_melee",   "damage_bryar_player",
			"damage_bryar_imperial", "damage_e11_player",  "damage_e11_guard",	   "disruptor_alt_damage" };
		bool immune = !idStr::Icmpn( name, "bowcaster_damage", 16 ) ||
					  !idStr::Icmpn( name, "repeater_primary_damage", 23 ) ||
					  !idStr::Icmpn( name, "repeater_alt_damage", 19 );
		for ( const char *entry : ignored ) {
			if ( !idStr::Icmp( name, entry ) ) {
				immune = true;
				break;
			}
		}
		const bool saber = !idStr::Icmpn( name, "damage_saber_", 13 ) || !idStr::Icmp( name, "damage_academy_saber" );
		const bool shieldOnly = !idStr::Icmpn( name, "flechette_", 10 ) || !idStr::Icmp( name, "disruptor_damage" );
		int		   remaining  = Max( 0, armor );
		const int  take = BubbleArmorJK3( damage, remaining, target.spawnArgs.GetBool( "bubbleShield" ), immune, saber,
										  shieldOnly, damageDef.GetBool( "demp" ) );
		if ( remaining != armor ) {
			target.spawnArgs.SetInt( "npc_shield", remaining );
		}
		return take;
	}
	if ( armor <= 0 ) {
		return damage;
	}
	// Both SP games spend a point even when a one-point hit also reaches health.
	const shieldDamage_t split = SplitShieldDamage( damage, armor, target.spawnArgs.GetInt( "health" ) );
	target.spawnArgs.SetInt( "npc_shield", armor - split.shieldSpent );
	return split.healthDamage;
}

inline int LocationDamage( idActor &target, idEntity *inflictor, const idDict &damageDef, int damage, int location,
						   const idVec3 *point = NULL, int quarters = -1 ) {
	if ( damage <= 0 ) {
		return damage;
	}
	// Scoped disruptor fire still reports the struck joint for reactions
	// and weak points, but both campaigns set DAMAGE_NO_HIT_LOC.
	const char *name = damageDef.GetString( "classname" );
	if ( idStr::Icmp( name, "disruptor_alt_damage" ) && !NonLocationSpecificDamage( target.GetGameTitle( ), name ) ) {
		if ( quarters >= 0 ) {
			damage = RegionDamage( damage, quarters );
		} else if ( jk2::UsesBlasterImpact( inflictor ) ) {
			damage = static_cast<jkxBoltProjectile *>( inflictor )
						 ->BlasterDamage( damage, *target.GetAnimator( ), location );
		} else {
			const hitLoc_t region = GetHitLocation( target, location, point );
			damage				  = RegionDamage( damage, HitWeight( region ).damageQuarters );
		}
	}
	// G_Damage applies the Rage divisor before armor, then checks survival
	// against the final take. A head hit must not bypass that second check.
	if ( damage >= target.health && target.GetGameTitle( ) == GAME_JK3 ) {
		return RageHealthDamageJK3( target.health, damage, ActiveRank( target, campaignPower_t::Rage ) != 0,
									damageDef.GetBool( "noProtection" ) || damageDef.GetBool( "noGod" ),
									damageDef.GetBool( "die_on_impact" ) );
	}
	return damage;
}

} // namespace jkx
