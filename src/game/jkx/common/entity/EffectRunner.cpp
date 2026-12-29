// Copyright (C) 2026 JKX
#include "../../../Game_local.h"
#include "../../../Target.h"
#include "EffectRunner.h"
#include "EffectPolicy.h"

static const idEventDef EV_EffectLink( "<jkxEffectLink>" );
static const idEventDef EV_EffectFire( "<jkxEffectFire>" );
static const idEventDef EV_EffectPortalify( "<jkxEffectPortalify>" );

CLASS_DECLARATION( idEntity, jkxEffectRunner )
EVENT( EV_StartNamedRoff, jkxEffectRunner::Event_StartPropRoff )
EVENT( EV_Activate, jkxEffectRunner::Event_Activate )
EVENT( EV_EffectLink, jkxEffectRunner::Event_Link )
EVENT( EV_EffectFire, jkxEffectRunner::Event_Fire )
EVENT( EV_EffectPortalify, jkxEffectRunner::Event_Portalify )
END_CLASS

void jkxEffectRunner::Spawn( ) {
	presentationRandom.SetSeed( entityNumber );
	const jkx::gameVariant_t		variant = jkx::GameVariant( GetGameTitle( ), gameLocal.isMultiplayer );
	const jkx::effectRunnerPolicy_t policy	= jkx::EffectRunnerPolicy( variant );
	if ( !gameLocal.isMultiplayer && TargetExcludedOnSkill( spawnArgs ) ) {
		PostEventMS( &EV_Remove, 0 );
		return;
	}
	if ( !policy.link || !*spawnArgs.GetString( "fxFile" ) ) {
		if ( !gameLocal.isClient ) {
			gameLocal.Warning( "Invalid fx_runner '%s' or missing fxFile", GetName( ) );
			PostEventMS( &EV_Remove, 0 );
		}
		return;
	}
	// SP G_SpawnAngleHack distinguishes an explicit zero yaw from an
	// absent angle. MP uses the zero vector itself as the default sentinel.
	idAngles angles = spawnArgs.GetAngles( "source_angles", "-90 0 0" );
	if ( gameLocal.isMultiplayer && angles == ang_zero ) {
		angles.pitch = -90.0f;
	}
	SetAxis( angles.ToMat3( ) );
	// No draw model or physical hull. Network visibility still needs the
	// original FX_ENT_RADIUS on the client and the authority.
	renderEntity.bounds = idBounds( vec3_origin ).Expand( policy.radius );
	ClearPVSAreas( );
	if ( gameLocal.isClient ) {
		return;
	}
	if ( jkx::CampaignEffectRunner( variant ) || variant == jkx::gameVariant_t::JK3MP ) {
		if ( !spawnArgs.FindKey( "splashRadius" ) ) {
			spawnArgs.SetInt( "splashRadius", 16 );
		}
		if ( !spawnArgs.FindKey( "splashDamage" ) ) {
			spawnArgs.SetInt( "splashDamage", 5 );
		}
		if ( GetGameTitle( ) == jkx::GAME_JK3 && spawnArgs.FindKey( "source_skyportal" ) ) {
			PostEventMS( &EV_EffectPortalify, 1050 );
		}
	}
	// Give the other map entities time to spawn before resolving the aim.
	nextThink = gameLocal.time + policy.link;
	PostEventMS( &EV_EffectLink, policy.link );
}

void jkxEffectRunner::Save( idSaveGame *savefile ) const {
	savefile->WriteBool( linked );
	savefile->WriteInt( nextThink );
	savefile->WriteBool( loopPlaying );
	savefile->WriteBool( broadcast );
	savefile->WriteInt( presentationRandom.GetSeed( ) );
}

void jkxEffectRunner::Restore( idRestoreGame *savefile ) {
	// Native events and sound emitters resume the pending link, pulse and
	// active bmodel loop. Replaying a pulse here could fire target2 twice.
	savefile->ReadBool( linked );
	savefile->ReadInt( nextThink );
	savefile->ReadBool( loopPlaying );
	savefile->ReadBool( broadcast );
	int seed;
	savefile->ReadInt( seed );
	presentationRandom.SetSeed( seed );
}

void jkxEffectRunner::StartCampaignLoop( ) {
	UpdateLoopSound( *spawnArgs.GetString( "soundSet" ) != 0 );
}

void jkxEffectRunner::UpdateLoopSound( bool enabled ) {
	if ( !enabled && !loopPlaying ) {
		return;
	}
	// A live bmodel can keep the same loop state while its sound binding
	// changes. Keep the playing identity with the saved entity, independently
	// of the next requested sample.
	const char					 *requested = spawnArgs.GetString( "snd_mid" );
	const jkx::runnerLoopChange_t change	= jkx::RunnerLoopChange(
		loopPlaying, enabled, *requested != 0, !idStr::Icmp( requested, spawnArgs.GetString( "jkx_runner_loop" ) ) );
	if ( change.stop ) {
		StopSound( SND_CHANNEL_AMBIENT, false );
		loopPlaying = false;
		spawnArgs.Delete( "jkx_runner_loop" );
	}
	if ( change.start ) {
		loopPlaying = StartSound( "snd_mid", SND_CHANNEL_AMBIENT, SSF_LOOPING, false, NULL );
		if ( loopPlaying ) {
			spawnArgs.Set( "jkx_runner_loop", spawnArgs.GetString( "snd_mid" ) );
		}
	}
}

void jkxEffectRunner::Event_Portalify( ) {
	// G_PortalifyEntities samples once from the original sky portal, not
	// from the player's current view or a moving camera.
	const idVec3	  sky	  = spawnArgs.GetVector( "source_skyportal" );
	const idVec3	  point	  = GetPhysics( )->GetOrigin( );
	const pvsHandle_t pvs	  = gameLocal.pvs.SetupCurrentPVS( sky );
	const bool		  visible = gameLocal.pvs.InCurrentPVS( pvs, point );
	gameLocal.pvs.FreeCurrentPVS( pvs );
	if ( visible ) {
		trace_t trace;
		gameLocal.TracePoint( this, trace, sky, point, CONTENTS_SOLID, NULL );
		if ( trace.fraction == 1.0f || trace.c.entityNum == entityNumber ) {
			spawnArgs.SetBool( "isPortalEnt", true );
		}
	}
}

void jkxEffectRunner::Schedule( int deadline ) {
	CancelEvents( &EV_EffectFire );
	nextThink = deadline;
	if ( deadline > 0 ) {
		// Native events can service zero-delay requests in the same frame.
		// G_RunThink visits even a past-due runner only once per server tick.
		PostEventMS( &EV_EffectFire, Max( 1, deadline - gameLocal.time ) );
	}
}

void jkxEffectRunner::Retire( ) {
	// Q3_RemoveEnt replaces the runner's think with G_FreeEntity. A pending
	// pulse must not damage anyone during the 100 ms before the entity is freed.
	CancelEvents( &EV_EffectLink );
	CancelEvents( &EV_EffectPortalify );
	Schedule( -1 );
	linked = false;
}

void jkxEffectRunner::Event_Link( ) {
	const jkx::gameVariant_t		variant	 = jkx::GameVariant( GetGameTitle( ), gameLocal.isMultiplayer );
	const jkx::effectRunnerPolicy_t policy	 = jkx::EffectRunnerPolicy( variant );
	const char					   *aim		 = spawnArgs.GetString( policy.aim );
	const char					   *fire	 = spawnArgs.GetString( policy.fire );
	bool							found	 = false;
	bool							receiver = false;
	idVec3							point;
	// G_Find chooses the first matching point, without G_PickTarget's draw.
	for ( int i = 0; i < ENTITYNUM_MAX_NORMAL && ( ( *aim && !found ) || ( *fire && !receiver ) ); ++i ) {
		idEntity *other = gameLocal.entities[ i ];
		if ( !other || other->GetInstance( ) != GetInstance( ) ) {
			continue;
		}
		const char *alias = other->spawnArgs.GetString( "source_targetname" );
		if ( !found && *aim && !idStr::Icmp( aim, alias ) ) {
			// Campaign fx_runner_link reads s.origin once. Non-client
			// trajectories change currentOrigin without moving this point.
			if ( gameLocal.isMultiplayer || other->IsType( idActor::Type ) ||
				 !other->spawnArgs.GetVector( "origin", "0 0 0", point ) ) {
				point = other->GetPhysics( )->GetOrigin( );
			}
			found = true;
		}
		receiver |= *fire && !idStr::Icmp( fire, alias );
	}
	if ( *aim ) {
		if ( found || spawnArgs.GetVector( "aim_origin", "0 0 0", point ) ) {
			idVec3 origin = GetPhysics( )->GetOrigin( );
			if ( !gameLocal.isMultiplayer && spawnArgs.FindKey( "origin" ) ) {
				origin = spawnArgs.GetVector( "origin" );
			}
			idVec3 direction = point - origin;
			// Even coincident points go through vectoangles (pitch -270).
			direction.Normalize( );
			SetAxis( direction.ToAngles( ).ToMat3( ) );
		} else {
			gameLocal.Warning( "fx_runner '%s' missing aim '%s'", GetName( ), aim );
		}
	}
	if ( *fire && !receiver ) {
		gameLocal.Warning( "fx_runner '%s' missing target '%s'", GetName( ), fire );
	}
	linked = true;
	if ( !jkx::EffectStarts( spawnArgs.GetInt( "spawnflags" ) ) ) {
		Schedule( -1 );
		return;
	}
	if ( !gameLocal.isMultiplayer ) {
		StartCampaignLoop( );
	} else if ( variant == jkx::gameVariant_t::JK3MP && *spawnArgs.GetString( "soundSet" ) ) {
		loopActive = true;
		PresentEffect( false, false );
	}
	Schedule( gameLocal.time + policy.first );
}

bool jkxEffectRunner::FireTargets( const char *key ) {
	const char			 *target = spawnArgs.GetString( key );
	idEntityPtr<idEntity> self( this );
	if ( *target ) {
		ActivateNamedTargets( target, GetName( ), this );
	}
	return self.GetEntity( ) != NULL;
}

void jkxEffectRunner::Event_Fire( ) {
	const jkx::gameVariant_t		variant = jkx::GameVariant( GetGameTitle( ), gameLocal.isMultiplayer );
	const jkx::effectRunnerPolicy_t policy	= jkx::EffectRunnerPolicy( variant );
	const int						flags	= spawnArgs.GetInt( "spawnflags" );
	const bool						academy = variant == jkx::gameVariant_t::JK3MP;
	if ( academy ) {
		effectState = jkx::FX_STATE_CONTINUOUS;
	} else {
		// Both campaigns and Outcast MP present each pulse. Academy MP
		// publishes a persistent state with a separate clock on each client.
		PresentEffect( false, true );
	}
	const int delay = spawnArgs.FindKey( "delay" ) ? spawnArgs.GetInt( "delay" ) : policy.delay;
	// The pinned SP random() and both MP macros include the upper
	// endpoint. OpenJK's Q_flrand replacement differs here.
	const float draw = float( gameLocal.random.RandomInt( ) ) / idRandom::MAX_RAND;
	Schedule( jkx::EffectDeadline( gameLocal.time, delay, spawnArgs.GetFloat( "random" ), draw ) );
	if ( jkx::EffectDamage( variant, flags ) ) {
		idEntityPtr<idEntity> self( this );
		gameLocal.ExplosionDamage( *this, this, this, spawnArgs.GetString( "def_splash" ),
								   GetPhysics( )->GetOrigin( ) );
		if ( !self.GetEntity( ) ) {
			return;
		}
	}
	if ( !FireTargets( policy.fire ) || ( flags & 2 ) ) {
		return;
	}
	if ( !gameLocal.isMultiplayer ) {
		StartCampaignLoop( );
		return;
	}
	if ( !academy ) {
		return;
	}
	if ( *spawnArgs.GetString( "soundSet" ) ) {
		loopActive = true;
	}
	PresentEffect( false, false );
}

void jkxEffectRunner::Event_Activate( idEntity *activator ) {
	const jkx::gameVariant_t variant = jkx::GameVariant( GetGameTitle( ), gameLocal.isMultiplayer );
	if ( gameLocal.isClient || IsUseInactive( ) || spawnArgs.GetBool( "use_disabled" ) ||
		 !jkx::EffectUseReady( variant, *spawnArgs.GetString( "source_targetname" ) != 0, linked ) ) {
		return;
	}
	// Only Outcast MP installs use at spawn. An early use there
	// replaces even the pending link callback.
	CancelEvents( &EV_EffectLink );
	const bool academy = variant == jkx::gameVariant_t::JK3MP;
	if ( GetGameTitle( ) == jkx::GAME_JK3 && spawnArgs.GetBool( "isPortalEnt" ) ) {
		broadcast = true;
	}
	const bool			  sound = ( academy || !gameLocal.isMultiplayer ) && *spawnArgs.GetString( "soundSet" );
	idEntityPtr<idEntity> self( this );
	if ( spawnArgs.GetInt( "spawnflags" ) & 2 ) {
		const int shot = jkx::EffectShotState( effectState );
		Event_Fire( );
		if ( !self.GetEntity( ) ) {
			return;
		}
		Schedule( -1 );
		if ( academy ) {
			effectState = shot;
			PresentEffect( false, true );
		}
		// Both games fire the same group again in the ONESHOT use path,
		// after the think callback already fired it once.
		if ( !FireTargets( jkx::EffectRunnerPolicy( variant ).fire ) ) {
			return;
		}
	} else if ( nextThink == -1 ) {
		// Enabling fires immediately. The pulse itself schedules the repeat.
		Event_Fire( );
		if ( !self.GetEntity( ) ) {
			return;
		}
	} else {
		Schedule( -1 );
		if ( academy ) {
			effectState = jkx::FX_STATE_OFF;
			loopActive	= false;
			PresentEffect( true, false );
		} else if ( !gameLocal.isMultiplayer && loopPlaying ) {
			UpdateLoopSound( false );
		}
		if ( sound && *spawnArgs.GetString( "snd_end" ) ) {
			StartSound( "snd_end", SND_CHANNEL_ANY, 0, gameLocal.isMultiplayer, NULL );
		}
		return;
	}
	if ( sound && *spawnArgs.GetString( "snd_start" ) ) {
		StartSound( "snd_start", SND_CHANNEL_ANY, 0, gameLocal.isMultiplayer, NULL );
	}
}
