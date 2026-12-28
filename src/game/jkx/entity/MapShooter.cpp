// Copyright (C) 2026 JKX
#include "../../Game_local.h"
#include "../../Projectile.h"
#include "../weapon/WeaponFire.h"
#include "MapShooter.h"
#include "MapShooterPolicy.h"
#include "TargetPolicy.inl"

static const idEventDef EV_MapShooterFinish( "<jkxMapShooterFinish>" );

CLASS_DECLARATION( idEntity, jkxMapShooter )
EVENT( EV_Activate, jkxMapShooter::Event_Use )
EVENT( EV_MapShooterFinish, jkxMapShooter::Event_Finish )
END_CLASS

void jkxMapShooter::Spawn( ) {
	if ( gameLocal.isClient || GetGameTitle( ) == jkx::TITLE_UNSET || !*spawnArgs.GetString( "source_target" ) ) {
		return;
	}
	const char *type = spawnArgs.GetString( "source_class" );
	if ( gameLocal.isMultiplayer ) {
		if ( !idStr::Icmp( type, "shooter_blaster" ) ) {
			PostEventMS( &EV_MapShooterFinish, jkx::SHOOTER_LINK_DELAY_MP );
		}
	} else if ( !idStr::Icmp( type, "shooter_plasma" ) ) {
		// SP InitShooter draws immediately, but the disabled projectile
		// path never reads the chosen enemy. Only MP needs a weak reference.
		jkx::PickTarget( *this, spawnArgs.GetString( "source_target" ) );
	}
}

void jkxMapShooter::Event_Finish( ) {
	// InitShooter selects once. A moving target supplies a fresh position
	// at each shot, so caching the direction here would miss its movement.
	enemy = jkx::PickTarget( *this, spawnArgs.GetString( "source_target" ) );
}

void jkxMapShooter::Event_Use( idEntity *activator ) {
	if ( gameLocal.isClient || GetGameTitle( ) == jkx::TITLE_UNSET || IsUseInactive( ) ) {
		return;
	}
	const char *type = spawnArgs.GetString( "source_class" );
	if ( gameLocal.isMultiplayer ) {
		if ( !idStr::Icmp( type, "shooter_blaster" ) ) {
			FireBlaster( );
		}
		return;
	}
	// Both campaign Use_Shooter implementations retain BSET_USE alone.
	// The plasma projectile body is disabled, as are the rocket/grenade spawns.
	if ( !idStr::Icmp( type, "shooter_plasma" ) ) {
		const idStr callback = spawnArgs.GetString( "function" );
		if ( !callback.IsEmpty( ) ) {
			const function_t *function = FindTargetScript( callback, *this );
			if ( function ) {
				RunTargetScript( function, this, callback, *this );
			}
		}
	}
}

void jkxMapShooter::FireBlaster( ) {
	const idVec3 origin = GetPhysics( )->GetOrigin( );
	idEntity	*target = enemy.GetEntity( );
	idVec3		 dir;
	if ( target && target->GetInstance( ) == GetInstance( ) ) {
		dir = target->GetPhysics( )->GetOrigin( ) - origin;
		if ( !dir.Normalize( ) ) {
			return;
		}
	} else {
		const idAngles angles	= spawnArgs.GetAngles( "source_angles" );
		const int	   vertical = jkx::ShooterVertical( angles.pitch, angles.yaw, angles.roll );
		dir						= vertical ? idVec3( 0, 0, vertical ) : angles.ToForward( );
	}

	const int axis		= jkx::ShooterAxis( idMath::Fabs( dir.x ), idMath::Fabs( dir.y ), idMath::Fabs( dir.z ) );
	idVec3	  up		= vec3_origin;
	up[ axis ]			= 1.0f;
	const float inverse = 1.0f / dir.LengthSqr( );
	up -= ( dir * inverse ) * ( dir[ axis ] * inverse );
	up.Normalize( );
	const idVec3 right	= up.Cross( dir );
	const float	 spread = idMath::Sin( DEG2RAD( jkx::ShooterDeviation( spawnArgs.GetFloat( "random" ) ) ) );
	dir += up * ( gameLocal.random.CRandomFloat( ) * spread );
	dir += right * ( gameLocal.random.CRandomFloat( ) * spread );
	dir.Normalize( );

	// Both MP games call WP_FireBlasterMissile directly. This point
	// shooter has neither player spread nor the Ghoul2 turret flash bolts.
	const idDict *weapon = jkxWeaponFire::Definition( jkx::weapon_t::WP_BLASTER );
	idDict		  args;
	args.SetInt( "instance", GetInstance( ) );
	idEntity *entity = weapon ? gameLocal.SpawnEntityDef( weapon->GetString( "def_projectile" ), &args ) : NULL;
	if ( !entity || !entity->IsType( idProjectile::Type ) ) {
		if ( entity ) {
			entity->PostEventMS( &EV_Remove, 0 );
		}
		gameLocal.Warning( "shooter_blaster %s missing blaster projectile", GetName( ) );
		return;
	}
	idProjectile *projectile = static_cast<idProjectile *>( entity );
	projectile->Create( this, origin, dir );
	projectile->Launch( origin, dir, vec3_origin );
}
