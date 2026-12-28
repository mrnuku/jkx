// Copyright (C) 2026 JKX
#include "DeathDrops.h"
#include "DamagePolicy.h"
#include "weapon/ThermalDrop.h"
#include "../weapon/BoltProjectile.h"
#include "../weapon/SaberBlade.h"
#include "../weapon/SaberPickup.h"
#include "../jk3/weapon/SaberEquipment.h"

namespace jkx {

static void ClearCarrierSP( idEntity &carrier ) {
	carrier.spawnArgs.Delete( "message" );
	carrier.spawnArgs.Delete( "def_security_key" );
	carrier.spawnArgs.Delete( "corpseKeyItem" );
	carrier.spawnArgs.Delete( "forcevisible" );
	carrier.spawnArgs.Delete( "force_visible" );
}

void ReleaseCorpseKeySP( idEntity &key ) {
	idEntityPtr<idEntity> carrier;
	if ( carrier.SetSpawnId( key.spawnArgs.GetInt( "corpse_key" ) ) && carrier.GetEntity( ) &&
		 carrier->spawnArgs.GetInt( "corpseKeyItem" ) == gameLocal.GetSpawnId( &key ) ) {
		ClearCarrierSP( *carrier.GetEntity( ) );
	}
	key.spawnArgs.Delete( "corpse_key" );
}

void DropKeySP( idActor &actor ) {
	idDict	   &args	   = actor.spawnArgs;
	const char *definition = args.GetString( "def_security_key" );
	if ( !*definition || !gameLocal.world || gameLocal.CampaignTitle( ) == TITLE_UNSET ) {
		return;
	}
	idDict item;
	item.Set( "classname", definition );
	item.Set( "title", GameTitleName( actor.GetGameTitle( ) ) );
	if ( *args.GetString( "key_model" ) ) {
		item.Set( "model", args.GetString( "key_model" ) );
		item.Set( "snd_acquire", args.GetString( "snd_key_pickup" ) );
	}
	const char *message = args.GetString( "message" );
	if ( *message ) {
		SetKeyIdentity( item, message, !idStr::Icmp( message, "goodie" ) );
	} else {
		// Earlier Kejim officers encode the key in the pickup definition.
		const idDict *legacy = gameLocal.FindEntityDefDict( definition, false );
		if ( legacy ) {
			message = GoodieKey( *legacy ) ? "goodie" : SecurityKeyName( *legacy );
		}
	}
	item.Set( "message", message );
	if ( actor.sniperDamage ) {
		// G_DropKey clears the throw velocity, not gravity. Start at the
		// original client base and let RunItem handle support and bounces.
		item.SetBool( "dropped", true );
		item.SetVector( "origin", OutcastActorOrigin( actor ) );
		item.Set( "source_target", args.GetString( "opentarget" ) );
	} else {
		// NPC_Touch leaves ownership on the body until a successful claim.
		item.SetInt( "corpse_key", gameLocal.GetSpawnId( &actor ) );
		item.SetBool( "nodrop", true );
		item.SetVector( "origin", actor.GetPhysics( )->GetOrigin( ) + idVec3( 0, 0, 8 ) );
	}
	idEntity *key = NULL;
	if ( !gameLocal.SpawnEntityDef( item, &key ) || !key ) {
		gameLocal.Warning( "JKX_SECURITY_KEY_DROP_FAILED on '%s'", actor.GetName( ) );
	} else if ( actor.sniperDamage ) {
		key->GetPhysics( )->SetLinearVelocity( vec3_origin );
		if ( ExpireKeySP( GoodieKey( key->spawnArgs ), *item.GetString( "source_target" ) != 0 ) ) {
			key->PostEventMS( &EV_Remove, 30000 );
		}
		ClearCarrierSP( actor );
	} else {
		args.SetInt( "corpseKeyItem", gameLocal.GetSpawnId( key ) );
	}
}

static void DropThermal( idActor &actor, rvWeapon *weapon ) {
	// Use the last aim, before GetViewPos substitutes the death camera.
	const idVec3 forward = actor.viewAxis[ 0 ];
	idVec3		 origin	 = actor.GetEyePosition( );
	if ( weapon ) {
		idMat3 muzzle;
		weapon->GetAttackMuzzle( origin, muzzle );
	} else {
		const jointHandle_t hand = actor.GetAnimator( )->GetJointHandle( "rhand" );
		idMat3 joint;
		if ( hand != INVALID_JOINT ) {
			actor.GetJointWorldTransform( hand, gameLocal.time, origin, joint );
		}
	}
	origin = jkxBoltProjectile::TraceSetStart( actor, origin, weapon_t::WP_THERMAL, false );
	idDict args;
	args.Set( "classname", "thermal_projectile" );
	args.Set( "title", GameTitleName( actor.GetGameTitle( ) ) );
	args.SetVector( "origin", origin );
	idEntity *spawned = NULL;
	if ( !gameLocal.SpawnEntityDef( args, &spawned ) || !spawned || !spawned->IsType( idProjectile::Type ) ) {
		gameLocal.Error( "Invalid thermal_projectile for %s", actor.GetName( ) );
		return;
	}
	idProjectile &projectile = *static_cast<idProjectile *>( spawned );
	projectile.Create( &actor, origin, forward );
	projectile.Launch( origin, forward, vec3_origin );
	// WP_DropThermal always releases primary with only one Raven frame
	// of charge. FinishProjectile skips the living thrower's upward kick.
	jkxWeaponFire::FinishProjectile( projectile, weapon_t::WP_THERMAL, thermalDropChargeSP );
	idVec3 velocity = projectile.GetPhysics( )->GetLinearVelocity( );
	velocity.SnapInt( );
	projectile.GetPhysics( )->SetLinearVelocity( velocity );
	if ( developer.GetBool( ) ) {
		gameLocal.Printf( "JKX_SP_DROP actor=%s item=thermal_projectile speed=%.1f\n", actor.GetName( ),
						  projectile.GetPhysics( )->GetLinearVelocity( ).Length( ) );
	}
}

static void DropDeathSaber( idActor &actor, rvWeapon *weapon, hitLoc_t hit, const char *damage ) {
	const bool academy = actor.GetGameTitle( ) == GAME_JK3;
	if ( academy && cvarSystem->GetCVarBool( "g_saberPickuppableDroppedSabers" ) ) {
		// The separate flight object takes care of a primary already in the air.
		const bool	 airborne = actor.IsType( jkxJedi::Type ) ? static_cast<jkxJedi &>( actor ).SaberInFlight( )
															  : actor.spawnArgs.GetBool( "saber_inflight" );
		const idVec3 velocity = actor.GetPhysics( )->GetLinearVelocity( );
		for ( int slot = airborne ? 2 : 1; slot <= 2; ++slot ) {
			const jointHandle_t hand = actor.GetAnimator( )->GetJointHandle( slot == 1 ? "rhand" : "lhand" );
			idVec3				point;
			idMat3				axis;
			if ( hand != INVALID_JOINT && actor.GetJointWorldTransform( hand, gameLocal.time, point, axis ) ) {
				DropSaberItemJK3( actor, slot, point, velocity, NULL );
			}
		}
		return;
	}
	if ( academy ) {
		const idDict *hilt =
			SaberDefinition( actor.spawnArgs.GetString( actor.IsType( idPlayer::Type ) ? "sab_primary" : "saber" ) );
		if ( hilt && !hilt->GetBool( "disarmable", "1" ) ) {
			return;
		}
	}
	if ( actor.spawnArgs.GetBool( "saber_hand_finisher" ) ||
		 ( ReserveSaberForCut( academy, hit ) && idStr::FindText( damage, "saber", false ) >= 0 &&
		   actor.GetRenderEntity( )->hModel == actor.GetAnimator( )->ModelHandle( ) ) ) {
		return;
	}
	if ( !gameLocal.random.RandomInt( 2 ) && !NonLocationSpecificDamage( actor.GetGameTitle( ), damage ) &&
		 !( academy && !idStr::Icmp( damage, "concussion_alt_damage" ) ) && idStr::Icmp( damage, "thermal_direct" ) &&
		 idStr::Icmp( damage, "damage_impact" ) && idStr::Icmp( damage, "damage_fall" ) &&
		 idStr::Icmp( damage, "damage_target_fall" ) &&
		 idStr::Icmp( damage, "damage_fall_unprotected" ) && idStr::Icmp( damage, "damage_crush" ) ) {
		return;
	}
	if ( weapon && weapon->IsType( jkxWeaponSaber::Type ) ) {
		static_cast<jkxWeaponSaber *>( weapon )->LoseHeldSaber( vec3_origin, true );
	} else if ( actor.IsType( jkxJedi::Type ) ) {
		static_cast<jkxJedi &>( actor ).LoseHeldSaber( vec3_origin, "death", true );
	}
}

static idEntity *LaunchItem( idActor &actor, weapon_t weapon, int count, const idVec3 &velocity ) {
	const bool academy = actor.GetGameTitle( ) == GAME_JK3;
	const char *name = jkxWeaponFire::DefinitionName( weapon );
	idStr pickup = idStr( name ) + "_pickup";
	if ( weapon == weapon_t::WP_BLASTER ) {
		pickup = "item_e11";
	} else if ( weapon == weapon_t::WP_STUN_BATON ) {
		pickup = "item_baton";
	} else if ( weapon == weapon_t::WP_DEMP2 ) {
		pickup = "item_demp2";
	} else if ( weapon == weapon_t::WP_THERMAL && !academy ) {
		pickup = "ammo_thermal";
	}
	const idDict *definition = gameLocal.FindEntityDefDict( pickup, false );
	if ( !definition ) {
		gameLocal.Warning( "Missing drop %s for %s", pickup.c_str( ), actor.GetName( ) );
		return NULL;
	}
	idDict args;
	args.Set( "classname", pickup );
	args.Set( "spawnclass", "idMoveableItem" );
	args.Set( "title", GameTitleName( actor.GetGameTitle( ) ) );
	args.SetBool( "weapon_physics", true );
	args.SetInt( "dropOwner", gameLocal.GetSpawnId( &actor ) );
	args.SetBool( "dropped", true );
	args.SetBool( "no_respawn", true );
	args.SetInt( "npcDropTime", gameLocal.time );
	args.SetInt( "count", count );
	args.Set( "inv_weapon", name );
	const idKeyValue *ammo = definition->MatchPrefix( "inv_ammo_" );
	if ( ammo ) {
		args.SetInt( ammo->GetKey( ), count );
	} else if ( weapon == weapon_t::WP_CONCUSSION ) {
		args.SetInt( "inv_ammo_metal_bolts", count );
	}
	if ( *actor.spawnArgs.GetString( "opentarget" ) ) {
		args.Set( "source_target", actor.spawnArgs.GetString( "opentarget" ) );
	}
	// Drop_Item uses the actor base, not its bounds center or death camera.
	const idVec3 origin = OutcastActorOrigin( actor );
	args.SetVector( "origin", origin );
	idVec3 mins = definition->GetVector( "source_mins" );
	idVec3 maxs = definition->GetVector( "source_maxs" );
	if ( mins == vec3_origin && maxs == vec3_origin ) {
		mins.Set( -15, -15, -15 );
		maxs.Set( 15, 15, 15 );
	}
	args.SetVector( "mins", mins );
	args.SetVector( "maxs", maxs );
	// TossClientItems cancels the normal 30 s LaunchItem expiry for both
	// player and NPC weapons. The owner and timestamp only gate recovery.
	const bool onSide = DropOnSide( weapon, academy );
	if ( onSide ) {
		args.SetMatrix( "rotation", idAngles( 0, gameLocal.random.CRandomFloat( ) * 180.0f, 90 ).ToMat3( ) );
	}

	idEntity *item = NULL;
	if ( gameLocal.SpawnEntityDef( args, &item ) && item ) {
		item->GetPhysics( )->SetLinearVelocity( velocity );
		if ( developer.GetBool( ) ) {
			gameLocal.Printf( "JKX_SP_DROP actor=%s item=%s count=%d yaw=%.1f velocity=%s side=%d owner=%d\n",
							  actor.GetName( ), pickup.c_str( ), count, actor.viewAxis[ 0 ].ToYaw( ),
							  item->GetPhysics( )->GetLinearVelocity( ).ToString( 2 ), int( onSide ),
							  item->spawnArgs.GetInt( "dropOwner" ) );
		}
	}
	return item;
}

static idVec3 DropVelocitySP( idActor &actor, float angle ) {
	const float yaw = actor.viewAxis[ 0 ].ToYaw( ) + angle;
	idVec3 velocity = idAngles( 0, yaw, 0 ).ToForward( ) * 150.0f;
	velocity.z = 200.0f + gameLocal.random.CRandomFloat( ) * 50.0f;
	return velocity;
}

static idEntity *DropItem( idActor &actor, weapon_t weapon, int count, float angle ) {
	return LaunchItem( actor, weapon, count, DropVelocitySP( actor, angle ) );
}

static void DropMarkAmmoSP( idActor &actor, bool second ) {
	// Both TossClientItems branches choose bolts on the high roll. The
	// other pool follows the droid model, independent of remaining shots.
	const char *name =
		MarkAmmoDropSP( second, 1 + jk2::RandomInteger( gameLocal.random, 2 ), actor.GetGameTitle( ) == GAME_JK3 );
	const idVec3 velocity = DropVelocitySP( actor, 0.0f );
	const char	*target	  = actor.spawnArgs.GetString( "opentarget" );
	idDict		 args;
	args.Set( "classname", name );
	args.Set( "title", GameTitleName( actor.GetGameTitle( ) ) );
	args.SetVector( "origin", OutcastActorOrigin( actor ) );
	args.SetBool( "weapon_physics", true );
	args.SetBool( "no_respawn", true );
	args.SetBool( "dropped", true );
	args.SetInt( "npcDropTime", gameLocal.time );
	args.SetInt( "dropOwner", gameLocal.GetSpawnId( &actor ) );
	if ( *target ) {
		args.Set( "source_target", target );
	}
	idEntity *item = NULL;
	if ( gameLocal.SpawnEntityDef( args, &item ) && item ) {
		item->GetPhysics( )->SetLinearVelocity( velocity );
		if ( !*target ) {
			item->PostEventMS( &EV_Remove, 30000 );
		}
	}
}

idEntity *TossClientItems( idActor &actor, idEntity *inflictor, hitLoc_t hit, const char *damageDefName ) {
	const bool academy = actor.GetGameTitle( ) == GAME_JK3;
	const char *kind = actor.spawnArgs.GetString( "npc_class" );
	if ( gameLocal.isMultiplayer || actor.GetGameTitle( ) == TITLE_UNSET ||
		 !idStr::Icmp( kind, "seeker" ) || !idStr::Icmp( kind, "remote" ) ||
		 ( academy && ( !idStr::Icmp( kind, "vehicle" ) || !idStr::Icmp( kind, "atst" ) ||
						!idStr::Icmp( kind, "saber_droid" ) ) ) ) {
		return NULL;
	}
	const bool player = actor.IsType( idPlayer::Type );
	rvWeapon *held = player ? static_cast<idPlayer &>( actor ).weapon : NULL;
	const weapon_t weapon = jkxWeaponFire::Equipped( actor );
	if ( weapon == weapon_t::WP_SABER ) {
		DropDeathSaber( actor, held, hit, damageDefName );
		return NULL;
	}
	if ( !idStr::Icmp( kind, "galakmech" ) || !idStr::Icmp( kind, "galak_mech" ) ||
		 actor.sniperDamage ||
		 ( inflictor && inflictor->IsType( idTrigger_Hurt::Type ) && inflictor->spawnArgs.GetBool( "nodrop" ) ) ) {
		return NULL;
	}
	// The Imperial pistol currently shares the Bryar attack binding.
	if ( !player && weapon == weapon_t::WP_BRYAR_PISTOL &&
		 !idStr::Icmp( actor.spawnArgs.GetString( "def_attack_bryar" ), "bryar_imperial_projectile" ) ) {
		return NULL;
	}
	const int count = DeathDropCount( weapon, academy, player );
	if ( count < 0 ) {
		if ( !player && ( !idStr::Icmp( kind, "mark1" ) || !idStr::Icmp( kind, "mark2" ) ) ) {
			DropMarkAmmoSP( actor, !idStr::Icmp( kind, "mark2" ) );
		}
		return NULL;
	}
	if ( weapon == weapon_t::WP_THERMAL ) {
		idAnimator &rig = *actor.GetAnimator( );
		if ( PrimedThermalSP( weapon, rig.CurrentAnim( ANIMCHANNEL_TORSO )->AnimNum( ),
							  rig.GetAnim( "BOTH_ATTACK10" ) ) ) {
			DropThermal( actor, held );
			return NULL;
		}
	}

	return DropItem( actor, weapon, count, 0.0f );
}
}
