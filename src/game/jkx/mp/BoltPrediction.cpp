// Copyright (C) 2026 JKX
#include "../../Game_local.h"
#include "../../Projectile.h"
#include "../weapon/WeaponFire.h"
#include "BoltPrediction.h"
#include "Charge.h"
#include "MissileLaunch.inl"

jkxBoltPrediction::~jkxBoltPrediction( ) {
	Clear( );
}

void jkxBoltPrediction::Clear( ) {
	for ( shot_t &shot : shots ) {
		shot.visual.Clear( );
		shot.pending		  = false;
		shot.awaitingSnapshot = false;
	}
	startTime = -1;
}

void jkxBoltPrediction::Start( idPlayer &player, const idDict &projectile, const idVec3 &muzzle, const idMat3 &aim,
							   int count, int power ) {
	if ( count < 1 || count > 5 || !projectile.GetString( "def_bolt" )[ 0 ] || projectile.GetString( "model" )[ 0 ] ) {
		return;
	}
	Clear( );
	// WP_DEMP2_AltFire traces to the endpoint immediately. The server
	// sends the shell effect, so there is no travelling bolt to predict.
	if ( projectile.GetBool( "demp2_alt" ) ) {
		return;
	}
	profile			= projectile.GetString( "def_bolt" );
	charge			= idMath::ClampInt( 1, 5, power );
	materialProfile = charge > 1 && projectile.GetString( "def_bolt_charged" )[ 0 ]
						  ? projectile.GetString( "def_bolt_charged" )
						  : profile.c_str( );
	speed			= idProjectile::GetVelocity( &projectile ).Length( );
	radius			= 0.0f;
	if ( !profile.Icmp( "bolt_bryar" ) ) {
		if ( projectile.GetString( "def_bolt_charged" )[ 0 ] ) {
			radius = jkx::PistolRadiusMP( charge );
		}
		speed = jkx::pistolSpeedMP;
	}
	start			= muzzle;
	start.SnapInt( );
	startTime		= gameLocal.time;
	for ( int i = 0; i < count; ++i ) {
		shots[ i ].pending			= true;
		shots[ i ].awaitingSnapshot = true;
		// Only Bowcaster fan directions are deterministic. Leave random spread to the server.
		shots[ i ].direction =
			count > 1 ? jkxWeaponFire::BowcasterDirection( aim, false, i, count, 0.0f, true ) : aim[ 0 ];
	}
	Update( player );
}

void jkxBoltPrediction::Update( idPlayer &player ) {
	if ( startTime < 0 ) {
		return;
	}
	const int elapsed = gameLocal.time - startTime;
	// Do not expire an unacknowledged shot while the server clock is still behind its launch.
	// Retain the short rejection timeout once snapshots catch up, bounded by Q4's replay horizon.
	const bool expired = elapsed > 250 && ( gameLocal.clientSnapshotTime >= startTime ||
											elapsed > cvarSystem->GetCVarInteger( "net_clientMaxPrediction" ) );
	if ( player.health <= 0 || player.spectating || elapsed < 0 || expired ) {
		Clear( );
		return;
	}
	// Present the same first movement tick as the authoritative projectile. No projectile
	// entity, impact, damage or random draws are created during command replay.
	const bool	blaster = !profile.Icmp( "bolt_bryar" ) || !profile.Icmp( "bolt_e11" );
	const float travel	= MS2SEC( elapsed + gameLocal.GetMSec( ) );
	for ( shot_t &shot : shots ) {
		if ( !shot.pending ) {
			shot.visual.Clear( );
			continue;
		}
		trace_t trace;
		const idVec3 end = start + travel * jkx::MissileVelocityMP( shot.direction, speed );
		if ( radius > 0.0f ) {
			gameLocal.TraceBounds( &player, trace, start, end, idBounds( vec3_origin ).Expand( radius ),
								   MASK_SHOT_BOUNDINGBOX, &player );
		} else {
			gameLocal.TracePoint( &player, trace, start, end, MASK_SHOT_BOUNDINGBOX, &player );
		}
		jkxBoltProjectile::Present( shot.visual, player.entityNumber, materialProfile.c_str( ), charge, blaster,
									elapsed, trace.endpos, shot.direction );
		if ( trace.fraction < 1.0f ) {
			shot.pending = false;
		}
	}
}

void jkxBoltPrediction::Confirm( const char *name, int launchTime, const idVec3 &direction ) {
	if ( startTime < 0 || launchTime < startTime - gameLocal.GetMSec( ) || profile.Icmp( name ) ) {
		return;
	}
	shot_t *best = NULL;
	for ( shot_t &shot : shots ) {
		if ( shot.awaitingSnapshot && ( !best || shot.direction * direction > best->direction * direction ) ) {
			best = &shot;
		}
	}
	if ( !best ) {
		return;
	}
	if ( cvarSystem->GetCVarBool( "d_predictionLog" ) ) {
		gameLocal.Printf( "JKX_BOLT_HANDOFF profile=%s charge=%d\n", name, charge );
	}
	best->visual.Clear( );
	best->pending		   = false;
	best->awaitingSnapshot = false;
}
