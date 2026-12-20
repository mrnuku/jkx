#include "DeathDrops.h"
#include "DamagePolicy.h"
#include "../weapon/WeaponThermal.h"

namespace jkx {

static void DropThermal( idActor &actor, rvWeapon *weapon ) {
	idVec3 origin;
	idMat3 axis;
	actor.GetViewPos( origin, axis );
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
	idDict args;
	args.Set( "classname", "thermal_projectile" );
	args.SetVector( "origin", origin );
	idEntity *spawned = NULL;
	if ( !gameLocal.SpawnEntityDef( args, &spawned ) || !spawned || !spawned->IsType( idProjectile::Type ) ) {
		gameLocal.Error( "Invalid thermal_projectile for %s", actor.GetName( ) );
		return;
	}
	idProjectile &projectile = *static_cast<idProjectile *>( spawned );
	projectile.Create( &actor, origin, axis[ 0 ] );
	projectile.Launch( origin, axis[ 0 ], vec3_origin );
	// WP_DropThermal always releases primary with only one Raven frame
	// of charge. FinishProjectile skips the living thrower's upward kick.
	jkxWeaponFire::FinishProjectile( projectile, weapon_t::WP_THERMAL, 100 );
	if ( developer.GetBool( ) ) {
		gameLocal.Printf( "JKX_SP_DROP actor=%s item=thermal_projectile speed=%.1f\n", actor.GetName( ),
						  projectile.GetPhysics( )->GetLinearVelocity( ).Length( ) );
	}
}

static void DropDeathSaber( idActor &actor, rvWeapon *weapon, hitLoc_t hit, const char *damage ) {
	const bool academy = actor.GetGameTitle( ) == GAME_JK3;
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

void TossClientItems( idActor &actor, idEntity *inflictor, hitLoc_t hit, const char *damageDefName ) {
	const bool academy = actor.GetGameTitle( ) == GAME_JK3;
	const char *kind = actor.spawnArgs.GetString( "npc_class" );
	if ( gameLocal.isMultiplayer || actor.GetGameTitle( ) == TITLE_UNSET ||
		 !idStr::Icmp( kind, "seeker" ) || !idStr::Icmp( kind, "remote" ) ||
		 ( academy && ( !idStr::Icmp( kind, "vehicle" ) || !idStr::Icmp( kind, "atst" ) ||
						!idStr::Icmp( kind, "saber_droid" ) ) ) ) {
		return;
	}
	const bool player = actor.IsType( idPlayer::Type );
	rvWeapon *held = player ? static_cast<idPlayer &>( actor ).weapon : NULL;
	const weapon_t weapon = jkxWeaponFire::Equipped( actor );
	if ( weapon == weapon_t::WP_SABER ) {
		DropDeathSaber( actor, held, hit, damageDefName );
		return;
	}
	if ( !idStr::Icmp( kind, "galakmech" ) || !idStr::Icmp( kind, "galak_mech" ) ||
		 actor.sniperDamage ||
		 ( inflictor && inflictor->IsType( idTrigger_Hurt::Type ) && inflictor->spawnArgs.GetBool( "nodrop" ) ) ) {
		return;
	}
	// The Imperial pistol currently shares the Bryar attack binding.
	if ( !player && weapon == weapon_t::WP_BRYAR_PISTOL &&
		 !idStr::Icmp( actor.spawnArgs.GetString( "def_attack_bryar" ), "bryar_imperial_projectile" ) ) {
		return;
	}
	const int count = DeathDropCount( weapon, academy, player );
	if ( count < 0 ) {
		return;
	}
	if ( weapon == weapon_t::WP_THERMAL ) {
		const idAnimBlend *torso = actor.GetAnimator( )->CurrentAnim( ANIMCHANNEL_TORSO );
		if ( ( held && held->IsType( jkxWeaponThermal::Type ) &&
			   static_cast<jkxWeaponThermal *>( held )->NetworkChargeStart( ) >= 0 ) ||
			 ( !player && !idStr::Icmp( torso->AnimFullName( ), "BOTH_ATTACK10" ) ) ) {
			DropThermal( actor, held );
			return;
		}
	}

	const char *name = jkxWeaponFire::DefinitionName( weapon );
	idStr pickup = idStr( name ) + "_pickup";
	if ( weapon == weapon_t::WP_BLASTER ) {
		pickup = "item_e11";
	} else if ( weapon == weapon_t::WP_DEMP2 ) {
		pickup = "item_demp2";
	} else if ( weapon == weapon_t::WP_THERMAL && !academy ) {
		pickup = "ammo_thermal";
	}
	const idDict *definition = gameLocal.FindEntityDefDict( pickup, false );
	if ( !definition ) {
		gameLocal.Warning( "Missing drop %s for %s", pickup.c_str( ), actor.GetName( ) );
		return;
	}
	idDict args;
	args.Set( "classname", pickup );
	args.Set( "spawnclass", "idMoveableItem" );
	args.SetBool( "weapon_physics", true );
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
		args.Set( "target", actor.spawnArgs.GetString( "opentarget" ) );
	}
	args.SetVector( "origin", actor.GetPhysics( )->GetAbsBounds( ).GetCenter( ) );
	idEntity *item = NULL;
	if ( gameLocal.SpawnEntityDef( args, &item ) && item ) {
		idVec3 origin;
		idMat3 axis;
		actor.GetViewPos( origin, axis );
		idVec3 velocity = idAngles( 0, axis[ 0 ].ToYaw( ), 0 ).ToForward( ) * 150.0f;
		velocity.z = 200.0f + gameLocal.random.CRandomFloat( ) * 50.0f;
		item->GetPhysics( )->SetLinearVelocity( velocity );
		if ( developer.GetBool( ) ) {
			gameLocal.Printf( "JKX_SP_DROP actor=%s item=%s count=%d\n", actor.GetName( ), pickup.c_str( ), count );
		}
	}
}

}
