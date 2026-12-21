#pragma once

#include "DamagePolicy.h"
#include "../combat/HitLocation.h"
#include "../force/Powers.h"
#include "../weapon/Blaster.h"
#include "../weapon/JK2CombatPolicy.h"

namespace jkx {

inline int CheckArmorNPC( idActor &target, const idDict &damageDef, int damage ) {
	const int armor = target.spawnArgs.GetInt( "npc_shield" );
	if ( armor <= 0 || damage <= 0 || damageDef.GetBool( "noArmor" ) ) {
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
