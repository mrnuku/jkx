#include "Damage.h"
#include "../mp/Damage.h"

void jkxMount::RechargeShields( ) {
	const int charge = spawnArgs.GetInt( "vehShields" );
	if ( jkx::RechargeShieldJK3( gameLocal.time, spawnArgs.GetInt( "veh_shieldRechargeMS" ), charge,
								 spawnArgs.GetInt( "veh_shields" ) ) ) {
		spawnArgs.SetInt( "vehShields", charge + 1 );
	}
}

int jkxMount::ApplyHullDamage( int damage, const idDict &damageDef, idEntity *inflictor ) {
	const int charge = spawnArgs.GetInt( "vehShields" );
	if ( damage <= 0 || spawnArgs.GetBool( "legacy_walker" ) ) {
		return damage;
	}
	jkx::shieldDamage_t split;
	if ( gameLocal.isMultiplayer ) {
		// CheckArmor bypasses the whole bank while an ion hit disables the craft.
		if ( spawnArgs.GetInt( "electrifyTime" ) > gameLocal.time || damageDef.GetBool( "noShields" ) ||
			 damageDef.GetBool( "noArmor" ) ) {
			return damage;
		}
		const jkx::damageFlagsMP_t flags = jkx::DamageFlagsMP( damageDef, inflictor );
		split							 = jkx::CheckArmorMP( damage, charge, flags.halfAbsorb, flags.halfReduction );
	} else {
		// Unlike infantry, campaign vehicles still consult shields on no-armor hits.
		split = jkx::SplitShieldDamage( damage, charge, healthMax );
		if ( Fighter( ) && split.healthDamage >= health && !( vfl.godmode && !damageDef.GetBool( "noGod" ) ) &&
			 !damageDef.GetBool( "nonLethal" ) && !( g_forceUndying.GetBool( ) && HasDrivers( ) ) ) {
			const int remaining	  = health > 0 ? healthMax : spawnArgs.GetInt( "vehFighterHealth" );
			const int actorHealth = jkx::FighterHealthJK3SP( remaining, health, split.healthDamage );
			spawnArgs.SetInt( "vehFighterHealth", actorHealth );
			if ( health <= 0 ) {
				// The hull already has a deadline. Only the spiral can change now.
				fl.takedamage	   = actorHealth > 0;
				split.healthDamage = 0;
			}
		}
	}
	spawnArgs.SetInt( "vehShields", charge - split.shieldSpent );
	return split.healthDamage;
}

void jkxMount::StartDeathDelay( int delayOverride, idEntity *inflictor, idEntity *attacker, int damage,
								const idVec3 &dir, int location ) {
	if ( vfl.dead || EventIsPosted( &EV_MountDeathUpdate ) ) {
		return;
	}
	const int delay = jkx::VehicleDeathDelayJK3( delayOverride, spawnArgs.GetInt( "veh_explosionDelay" ) );
	if ( delay <= 0 ) {
		Event_DeathUpdate( inflictor, attacker, damage, dir, location );
		return;
	}
	const bool burning = gameLocal.isMultiplayer ? spawnArgs.GetBool( "veh_flammable" )
												 : health <= 0 && *spawnArgs.GetString( "veh_armorGoneFX" );
	if ( burning && spawnArgs.FindKey( "snd_vehicleFire" ) ) {
		StartSound( "snd_vehicleFire", SND_CHANNEL_BODY3, 0, false, NULL );
	}
	// Q4 serializes the queued event, deadline and generation-checked references together.
	PostEventMS( &EV_MountDeathUpdate, delay, inflictor, attacker, damage, dir, location );
	if ( spawnArgs.GetBool( "trace_vehicle" ) ) {
		gameLocal.Printf( "mount %d %s destruction deadline=%d\n", gameLocal.time, GetName( ), gameLocal.time + delay );
	}
}

void jkxMount::DamageAtContactJK3MP( idEntity *inflictor, idEntity *attacker, const idVec3 &dir,
									 const char *damageDefName, float scale, int location, const idVec3 &point ) {
	const int before = health;
	Damage( inflictor, attacker, dir, damageDefName, scale, location );
	if ( !gameLocal.isServer || before <= health || health <= 0 || !Fighter( ) || GetModelDefHandle( ) < 0 ) {
		return;
	}
	// The native hull hit supplies the ray, never a guessed ship region.
	// Restrict the ray to this hull even for a distant splash origin.
	idVec3 axis = dir;
	if ( !axis.Normalize( ) ) {
		return;
	}
	const idBounds bounds  = physicsObj.GetAbsBounds( );
	const idVec3   center  = bounds.GetCenter( );
	const idVec3   nearest = point + axis * ( ( center - point ) * axis );
	const idVec3   span	   = axis * bounds.GetRadius( center );
	modelTrace_t   hit;
	if ( gameRenderWorld->ModelTrace( hit, GetModelDefHandle( ), nearest - span, nearest + span, 0 ) ) {
		DamageSurfaceJK3MP( hit.surfaceName, before - health );
	}
}
