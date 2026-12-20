#include "../../../Game_local.h"
#include "EffectRunner.h"
#include "EffectPresentation.h"

static void PlayRunnerEffect( idEntity &runner, const idVec3 &origin, const idVec3 &direction, bool transmit,
							  idRandom &random ) {
	const idDict &args = runner.spawnArgs;
	idStr		  name = args.GetString( "fx_runner" );
	if ( name.IsEmpty( ) ) {
		return;
	}
	// Pick the EFX material combination once per pulse without drawing
	// from the server's gameplay or scheduling random streams.
	const int choices = idMath::ClampInt( 1, 18, args.GetInt( "fx_choices", "1" ) );
	const int choice  = choices > 1 ? random.RandomInt( choices ) : 0;
	if ( choice ) {
		name += va( "_%d", choice );
	}
	const idDecl *effect = declManager->FindType( DECL_EFFECT, name, false );
	if ( !effect ) {
		return;
	}
	const idVec3 forward = direction == vec3_origin ? idVec3( 0, 1, 0 ) : direction;
	// FX_ORG2_FROM_TRACE uses a solid trace, independent of any damage
	// radius. Outcast's native event already transmits the end point.
	idVec3 end = vec3_origin;
	if ( args.GetBool( "fx_trace" ) ) {
		trace_t trace;
		gameLocal.TracePoint( &runner, trace, origin,
							  origin + forward * jkx::EffectTraceDistance( gameLocal.isMultiplayer ), MASK_SOLID,
							  NULL );
		end = trace.endpos;
	}
	// Retain the authored roll while keeping a proper rotation for the
	// Outcast MP unreliable effect message, which stores a quaternion.
	const jkx::effectSide_t seed = jkx::EffectSide( forward.x, forward.y, forward.z, gameLocal.isMultiplayer );
	idVec3					side( seed.x, seed.y, seed.z );
	side -= forward * ( side * forward );
	idMat3 axis = forward.ToMat3( );
	if ( side.Normalize( ) > 0.0f ) {
		axis[ 1 ] = side;
		axis[ 2 ] = forward.Cross( side );
	}
	rvClientEffect *client = gameLocal.PlayEffect( effect, origin, axis, false, end, transmit );
	if ( client && args.GetBool( "isPortalEnt" ) ) {
		client->GetRenderEffect( )->allowSurfaceInViewID = -1; // rvCameraPortalSky
	}
}

void jkxEffectRunner::PresentEffect( bool stop, bool oneShot ) {
	if ( !gameLocal.isMultiplayer || GetGameTitle( ) == jkx::GAME_JK2 ) {
		// Both campaigns play each pulse locally. Outcast MP uses a native
		// unreliable effect message carrying its position and orientation.
		if ( !stop && oneShot ) {
			PlayRunnerEffect( *this, GetPhysics( )->GetOrigin( ), GetPhysics( )->GetAxis( )[ 0 ],
							  gameLocal.isMultiplayer, presentationRandom );
		}
		return;
	}
	// Academy transmits ET_FX state, not the server's recurring pulses.
	// The listen client runs the same clock as a remote observer.
	if ( gameLocal.isListenServer ) {
		BecomeActive( TH_THINK );
	}
}

void jkxEffectRunner::PresentClientEffect( ) {
	if ( !gameLocal.isNewFrame || !gameLocal.isMultiplayer || GetGameTitle( ) != jkx::GAME_JK3 ||
		 ( !gameLocal.isClient && !gameLocal.isListenServer ) ) {
		return;
	}
	bool visible = !fl.networkStale;
	if ( gameLocal.isListenServer ) {
		const idPlayer *player = gameLocal.GetLocalPlayer( );
		// InPlayerPVS is the union of every client's areas. A remote
		// observer must not consume a pending shot for the local viewer.
		visible = player && player->GetInstance( ) == GetInstance( );
		// The server includes sky-portal effects before the first use
		// sets the explicit broadcast flag. Listen clients see the same set.
		if ( visible && !broadcast && !spawnArgs.GetBool( "isPortalEnt" ) ) {
			const pvsHandle_t pvs = gameLocal.clientsPVS[ player->entityNumber ];
			visible				  = pvs.i >= 0 && PhysicsTeamInPVS( pvs );
		}
	}
	const bool loop = visible && loopActive && *spawnArgs.GetString( "snd_mid" );
	if ( loopPlaying != loop ) {
		if ( loop ) {
			StartSound( "snd_mid", SND_CHANNEL_AMBIENT, SSF_LOOPING, false, NULL );
		} else {
			StopSound( SND_CHANNEL_AMBIENT, false );
		}
		loopPlaying = loop;
	}
	if ( !visible || !jkx::EffectFrameDue( effectState, muzzleFlashTime, nextEffect, gameLocal.time ) ) {
		if ( !loopActive && ( effectState == jkx::FX_STATE_OFF ||
							  ( effectState < jkx::FX_STATE_ONE_SHOT_LIMIT && effectState == muzzleFlashTime ) ) ) {
			BecomeInactive( TH_THINK );
		}
		return;
	}
	if ( effectState < jkx::FX_STATE_ONE_SHOT_LIMIT ) {
		muzzleFlashTime = effectState;
	}
	// ET_FX sends random through its integer time field. Keep cosmetic
	// draws independent of damage and target scheduling on a listen server.
	const int	jitter		= static_cast<int>( spawnArgs.GetFloat( "random" ) );
	const float draw		= float( presentationRandom.RandomInt( ) ) / idRandom::MAX_RAND;
	nextEffect				= jkx::EffectDeadline( gameLocal.time, spawnArgs.GetInt( "delay", "200" ), jitter, draw );
	const idVec3 &origin	= gameLocal.isClient ? presentationOrigin : GetPhysics( )->GetOrigin( );
	const idVec3 &direction = gameLocal.isClient ? presentationDirection : GetPhysics( )->GetAxis( )[ 0 ];
	PlayRunnerEffect( *this, origin, direction, false, presentationRandom );
}

void jkxEffectRunner::Think( ) {
	PresentClientEffect( );
	idEntity::Think( );
}

void jkxEffectRunner::ClientPredictionThink( ) {
	PresentClientEffect( );
	idEntity::ClientPredictionThink( );
}

bool jkxEffectRunner::ClientStale( ) {
	if ( loopPlaying ) {
		StopSound( SND_CHANNEL_AMBIENT, false );
		loopPlaying = false;
	}
	return idEntity::ClientStale( );
}

void jkxEffectRunner::ClientUnstale( ) {
	idEntity::ClientUnstale( );
	if ( loopActive || effectState != jkx::FX_STATE_OFF ) {
		BecomeActive( TH_THINK );
	}
}

void jkxEffectRunner::WriteToSnapshot( idBitMsgDelta &msg ) const {
	if ( GetGameTitle( ) != jkx::GAME_JK3 ) {
		return;
	}
	msg.WriteBits( effectState, 5 );
	msg.WriteBits( loopActive, 1 );
	msg.WriteBits( spawnArgs.GetBool( "isPortalEnt" ), 1 );
	if ( effectState != jkx::FX_STATE_OFF ) {
		for ( int i = 0; i < 3; ++i ) {
			msg.WriteFloat( GetPhysics( )->GetOrigin( )[ i ] );
			msg.WriteFloat( GetPhysics( )->GetAxis( )[ 0 ][ i ] );
		}
	}
}

void jkxEffectRunner::ReadFromSnapshot( const idBitMsgDelta &msg ) {
	if ( GetGameTitle( ) != jkx::GAME_JK3 ) {
		return;
	}
	const int previous = effectState;
	effectState		   = msg.ReadBits( 5 );
	loopActive		   = msg.ReadBits( 1 ) != 0;
	spawnArgs.SetBool( "isPortalEnt", msg.ReadBits( 1 ) != 0 );
	if ( effectState != jkx::FX_STATE_OFF ) {
		for ( int i = 0; i < 3; ++i ) {
			presentationOrigin[ i ]	   = msg.ReadFloat( );
			presentationDirection[ i ] = msg.ReadFloat( );
		}
	}
	if ( effectState != previous || loopActive != loopPlaying ) {
		BecomeActive( TH_THINK );
	}
}
