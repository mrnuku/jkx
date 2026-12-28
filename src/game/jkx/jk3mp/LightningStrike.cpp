// Copyright (C) 2026 JKX
#include "../../Game_local.h"
#include "LightningStrike.h"
#include "../jk3/entity/Lightning.h"
#include "../entity/Hazard.h"
#include "../../mp/match/MatchDeadline.h"

CLASS_DECLARATION( idTrigger, jkxLightningStrike )
EVENT( EV_Activate, jkxLightningStrike::Event_Use )
END_CLASS

void jkxLightningStrike::Spawn( ) {
	if ( gameLocal.isClient ||
		 jkx::GameVariant( GetGameTitle( ), gameLocal.isMultiplayer ) != jkx::gameVariant_t::JK3MP ) {
		return;
	}
	if ( !spawnArgs.GetString( "lightningfx" )[ 0 ] && !spawnArgs.GetString( "fx_strike" )[ 0 ] ) {
		gameLocal.Error( "%s: trigger_lightningstrike requires lightningfx", GetName( ) );
		return;
	}
	const int damage = spawnArgs.GetInt( "dmg" );
	spawnArgs.SetInt( "splashDamage", damage ? damage : 50 );
	spawnArgs.SetFloat( "splashRadius", spawnArgs.GetFloat( "radius" ) );
	disabled   = ( spawnArgs.GetInt( "spawnflags" ) & 1 ) != 0;
	nextStrike = gameLocal.time + 500;
	if ( !disabled ) {
		BecomeActive( TH_THINK );
	}
}

void jkxLightningStrike::Event_Use( idEntity *activator ) {
	if ( gameLocal.isClient || gameLocal.GameVariant( ) != jkx::gameVariant_t::JK3MP ) {
		return;
	}
	disabled = !disabled;
	if ( disabled ) {
		BecomeInactive( TH_THINK );
	} else {
		nextStrike = gameLocal.time;
		BecomeActive( TH_THINK );
	}
}

void jkxLightningStrike::ThinkMatchPaused( int deltaMsec ) {
	idTrigger::ThinkMatchPaused( deltaMsec );
	mpMatchShiftTimeOrigin( nextStrike, deltaMsec );
}

void jkxLightningStrike::Think( ) {
	if ( disabled || gameLocal.time < nextStrike ) {
		return;
	}
	// Despite the editor's "seconds" label, Think_Strike adds raw milliseconds.
	const int variance = spawnArgs.GetInt( "random" );
	const int draw	   = gameLocal.random.RandomInt( 1 + Max( 0, variance ? variance : 2000 ) );
	nextStrike		   = gameLocal.time + jkx::StrikeDelayJK3MP( spawnArgs.GetInt( "wait" ), draw );
	DoStrike( );
}

void jkxLightningStrike::DoStrike( ) {
	const idBounds &bounds = GetPhysics( )->GetAbsBounds( );
	idVec3			from   = bounds[ 0 ];
	for ( int i = 0; i < 2; ++i ) {
		from[ i ] += gameLocal.random.RandomFloat( ) * ( bounds[ 1 ][ i ] - bounds[ 0 ][ i ] );
	}
	from.z	  = bounds[ 1 ].z - 4.0f;
	idVec3 to = from;
	to.z	  = bounds[ 0 ].z;
	if ( gameLocal.Contents( this, from, NULL, mat3_identity, MASK_PLAYERSOLID, this ) ) {
		// Starting inside a solid is a bad pick. Retry next frame.
		nextStrike = gameLocal.time;
		return;
	}
	trace_t trace;
	gameLocal.TracePoint( this, trace, from, to, MASK_PLAYERSOLID, this );
	if ( spawnArgs.GetFloat( "splashRadius" ) != 0 ) {
		gameLocal.ExplosionDamage( *this, this, this, spawnArgs.GetString( "def_splash" ), trace.endpos );
	} else if ( trace.fraction < 1 ) {
		idEntity *hit = gameLocal.entities[ trace.c.entityNum ];
		if ( hit && hit->CanTakeDamage( ) ) {
			hit->Damage( this, this, vec3_origin, spawnArgs.GetString( "def_damage" ),
						 spawnArgs.GetFloat( "splashDamage" ), INVALID_JOINT );
		}
	}
	if ( spawnArgs.GetString( "fx_impact" )[ 0 ] ) {
		jkx::HugeLightningJK3( *this, from, entityNumber );
	} else {
		gameLocal.PlayEffect( spawnArgs, "fx_strike", from, idAngles( 90, 0, 0 ).ToMat3( ), false, vec3_origin, true );
	}
}
