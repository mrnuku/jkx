// Copyright (C) 2026 JKX
#include "../jk3/vehicle/Damage.h"
#include "../mp/Damage.h"
#include "../jk3mp/vehicle/Damage.h"

void jkxMount::Damage( idEntity *inflictor, idEntity *attacker, const idVec3 &dir, const char *damageDefName,
					   float damageScale, int location ) {
	if ( gameLocal.isClient ) {
		return;
	}
	// Both arena DEMP2 attacks pass the same damage type. Shock precedes
	// CheckArmor so the initiating hit already bypasses the vehicle shield.
	// The pulse uses its owner as inflictor, the direct hit uses the missile.
	if ( gameLocal.isMultiplayer && fl.takedamage && !idStr::Icmp( damageDefName, "demp2_damage" ) ) {
		DempShockJK3MP( inflictor == attacker );
	}
	const int  before		 = health;
	const int  shields		 = spawnArgs.GetInt( "vehShields" );
	const bool previousSaber = walkerSaberHit;
	walkerSaberHit =
		gameLocal.isMultiplayer && ConfiguredWalker( ) && !idStr::Icmpn( damageDefName, "damage_saber_", 13 );
	rvVehicleAnimated::Damage( inflictor, attacker, dir, damageDefName, damageScale, location );
	walkerSaberHit = previousSaber;
	if ( gameLocal.isMultiplayer && attacker && attacker != this &&
		 ( before > health || shields > spawnArgs.GetInt( "vehShields" ) ) ) {
		// Remember the last attacker even when only the shields took damage.
		spawnArgs.SetInt( "vehOtherKiller", gameLocal.GetSpawnId( attacker ) );
		spawnArgs.SetInt( "vehOtherKillerTime", gameLocal.time + 25000 );
	}
	if ( !spawnArgs.GetBool( "legacy_walker" ) || health <= 0 || before <= health || location < 0 ) {
		return;
	}
	DamageWalkerArmsSP( before, location );
}

void jkxMount::SetDempDeadlineJK3MP( const char *phase, int before, int until ) {
	if ( before != until ) {
		spawnArgs.SetInt( "electrifyTime", until );
	}
	if ( cvarSystem->GetCVarBool( "d_predictionLog" ) ) {
		gameLocal.Printf( "JKX_VEHICLE_DEMP actor=%d type=%s phase=%s now=%d before=%d until=%d name=%s\n",
						  entityNumber, spawnArgs.GetString( "veh_type" ), phase, gameLocal.time, before, until,
						  GetName( ) );
	}
}

void jkxMount::DempShockJK3MP( bool pulse ) {
	if ( !gameLocal.isServer || gameLocal.GameVariant( ) != jkx::gameVariant_t::JK3MP ||
		 GetGameTitle( ) != jkx::GAME_JK3 || ( !ArenaGroundMount( ) && !ConfiguredWalker( ) ) ) {
		return;
	}
	const int  now		= gameLocal.time;
	const int  before	= spawnArgs.GetInt( "electrifyTime" );
	const bool extended = ConfiguredWalker( ) || !idStr::Icmp( spawnArgs.GetString( "veh_type" ), "VH_SPEEDER" );
	const int  draw		= before < now ? gameLocal.random.RandomInt( extended ? 1001 : 501 ) : 0;
	const int  duration = jkx::DempDurationJK3MP( now, before, Fighter( ), extended, draw );
	SetDempDeadlineJK3MP( pulse ? "pulse" : "damage", before, duration ? now + duration : before );
}

void jkxMount::DempImpactJK3MP( ) {
	if ( !gameLocal.isServer || !ArenaGroundMount( ) ) {
		return;
	}
	const bool speeder = !idStr::Icmp( spawnArgs.GetString( "veh_type" ), "VH_SPEEDER" );
	const bool valid =
		jkx::FighterGroundJK3( spawnArgs.GetFloat( "vehLandFraction", "1" ), spawnArgs.GetFloat( "vehLandNormalZ" ) );
	const bool landed	 = jkx::FighterLandedJK3( valid, speed );
	const bool suspended = ( spawnArgs.GetInt( "q3_spawnflags" ) & 2 ) != 0;
	if ( !speeder || landed || suspended ) {
		return;
	}
	const int before = spawnArgs.GetInt( "electrifyTime" );
	const int extra	 = 200 + gameLocal.random.RandomInt( 301 );
	SetDempDeadlineJK3MP( "impact", before,
						  jkx::DempImpactJK3MP( gameLocal.time, before, speeder, landed, suspended, extra ) );
}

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
		// G_Damage sends asave, before the sniper's reduced armor cost.
		ShieldHitJK3MP( damage - split.healthDamage );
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
	// Both firing modes call DamageAtContactMP. Only the missile carries
	// the extra G_MissileImpact effect after the common damage call.
	const bool directDemp = fl.takedamage && gameLocal.isServer && inflictor &&
							inflictor->IsType( idProjectile::Type ) && !idStr::Icmp( damageDefName, "demp2_damage" );
	const int  before	  = health;
	Damage( inflictor, attacker, dir, damageDefName, scale, location );
	if ( directDemp ) {
		DempImpactJK3MP( );
	}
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
