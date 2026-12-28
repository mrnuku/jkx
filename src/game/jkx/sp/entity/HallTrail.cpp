// Copyright (C) 2026 JKX
#include "../../../Game_local.h"
#include "HallTrail.h"
#include "HallTrailPulse.h"

static const idEventDef EV_HallTrailLink( "<jkxHallTrailLink>" );

CLASS_DECLARATION( idTarget, jkxHallTrail )
EVENT( EV_HallTrailLink, jkxHallTrail::Event_Link )
EVENT( EV_Activate, jkxHallTrail::Event_Activate )
END_CLASS

void jkxHallTrail::Spawn( ) {
	const jkx::gameVariant_t variant = jkx::GameVariant( GetGameTitle( ), gameLocal.isMultiplayer );
	if ( !jkx::ExplosionTrail( variant, *spawnArgs.GetString( "source_targetname" ) != '\0' ) ) {
		PostEventMS( &EV_Remove, 0 );
		return;
	}
	// Wait for other entities to spawn before resolving the launch direction.
	PostEventMS( &EV_HallTrailLink, jkx::TRAIL_LINK_DELAY );
}

void jkxHallTrail::Event_Link( ) {
	idVec3		aim;
	bool		found  = spawnArgs.GetVector( "trail_aim", NULL, aim );
	const char *target = spawnArgs.GetString( "source_target" );
	if ( *target ) {
		// G_Find chooses the first match once, even if the target later moves.
		for ( int i = 0; i < ENTITYNUM_MAX_NORMAL; ++i ) {
			const idEntity *other = gameLocal.entities[ i ];
			if ( other && other->GetInstance( ) == GetInstance( ) &&
				 !idStr::Icmp( target, other->spawnArgs.GetString( "source_targetname" ) ) ) {
				aim	  = other->GetPhysics( )->GetOrigin( );
				found = true;
				break;
			}
		}
		if ( !found ) {
			gameLocal.Warning( "fx_explosion_trail '%s' could not find target '%s'", GetName( ), target );
			PostEventMS( &EV_Remove, 0 );
			return;
		}
	}
	idVec3 direction;
	if ( found ) {
		direction = aim - GetPhysics( )->GetOrigin( );
		direction.Normalize( );
	} else {
		direction = spawnArgs.GetAngles( "source_angles" ).ToForward( );
	}
	// Raven's currentAngles holds an orientation vector, not Euler angles.
	// Keep it in the native transform so it survives a save between uses.
	if ( direction != vec3_origin ) {
		SetAxis( direction.ToMat3( ) );
	} else {
		spawnArgs.SetBool( "trail_zero_direction", true );
	}
}

void jkxHallTrail::Event_Activate( idEntity *activator ) {
	if ( gameLocal.isMultiplayer || GetGameTitle( ) == jkx::TITLE_UNSET || IsUseInactive( ) ||
		 EventIsPosted( &EV_HallTrailLink ) || EventIsPosted( &EV_Remove ) ) {
		return;
	}
	const idVec3 origin	   = GetPhysics( )->GetOrigin( );
	const idVec3 direction = spawnArgs.GetBool( "trail_zero_direction" ) ? vec3_origin : GetPhysics( )->GetAxis( )[ 0 ];
	idDict		 args;
	args.Set( "classname", "explosion_trail_pulse" );
	args.SetVector( "origin", origin );
	args.Set( "model", spawnArgs.GetString( "trail_model" ) );
	// Each independent pulse has a moving blast and a separate, optional
	// impact blast. ExplosionDamage reads the active pair from the pulse.
	args.SetInt( "splashDamage", spawnArgs.GetInt( "damage", "128" ) );
	args.Set( "splashRadius",
			  spawnArgs.GetFloat( "radius", "128" ) < 1.0f ? "1" : spawnArgs.GetString( "radius", "128" ) );
	args.SetInt( "impact_damage", spawnArgs.GetInt( "splashDamage" ) );
	args.SetInt( "impact_radius", spawnArgs.GetInt( "splashRadius" ) );
	static const char *const keys[] = { "fx_trail_pulse", "fx_trail_impact", "snd_move",
										"snd_end",		  "speed",			 "spawnflags" };
	for ( const char *key : keys ) {
		const idKeyValue *entry = spawnArgs.FindKey( key );
		if ( entry ) {
			args.Set( key, entry->GetValue( ) );
		}
	}
	idEntity *spawned = NULL;
	if ( !gameLocal.SpawnEntityDef( args, &spawned ) || !spawned || !spawned->IsType( jkxHallTrailPulse::Type ) ) {
		if ( spawned ) {
			spawned->PostEventMS( &EV_Remove, 0 );
		}
		gameLocal.Warning( "fx_explosion_trail '%s' could not spawn a pulse", GetName( ) );
		return;
	}
	StartSound( "snd_start", SND_CHANNEL_BODY, 0, false, NULL );
	static_cast<jkxHallTrailPulse *>( spawned )->Start( this, origin, direction );
}
