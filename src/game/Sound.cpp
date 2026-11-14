



#include "Game_local.h"
#include "awakening/PrisonAlarms.h"

/*
===============================================================================

  SOUND

===============================================================================
*/

/*
	JK2 score behavior reference: Raven Jedi Outcast 85f58467344d3ccbc6e2501a9af573ff4488a898,
	code/game/g_main.cpp and code/client/snd_music.cpp. Uses the native game sound world.
*/
namespace {
const char *const JKX_SCORE_NAME = "jkx_music_controller";
const int		  JKX_SCORE_POLL = 100;
const int		  JKX_SCORE_FADE = 1000;

enum jkxScoreState_t {
	JKX_SCORE_START,
	JKX_SCORE_EXPLORE,
	JKX_SCORE_ACTION,
	JKX_SCORE_TRANSITION,
	JKX_SCORE_SILENCE,
	JKX_SCORE_OVERRIDE,
	JKX_SCORE_DEATH,
	JKX_SCORE_DEAD_SILENCE
};

const char *const JKX_SCORE_STATES[] = { "start",	"explore",	"action", "transition",
										 "silence", "override", "death",  "dead_silence" };

class idJKXScore : public idEntity {
public:
	CLASS_PROTOTYPE( idJKXScore );

	~idJKXScore( ) override;
	void Spawn( );
	void Think( ) override;
	void Save( idSaveGame *savefile ) const;
	void Restore( idRestoreGame *savefile );
	void SetCinematicCue( const char *cue, bool restart );

private:
	jkxScoreState_t state		   = JKX_SCORE_START;
	int				nextCheck	   = 0;
	int				nextThreat	   = 0;
	int				phaseStart	   = 0;
	int				phaseOffset	   = 0;
	int				phaseDuration  = 0;
	int				finishTime	   = 0;
	int				entryOffset	   = 0;
	int				channel		   = 0;
	int				stopTimes[ 2 ] = { };
	bool			threat		   = false;
	bool			warnedBoss	   = false;
	idStr			destination;
	idStr			overrideCue;

	static s_channelType Channel( int index );
	void FadeCurrent( );
	bool Play( const char *name, int duration, int offset );
	bool PlayLoop( const char *cue, int duration, int offset, jkxScoreState_t nextState );
	bool HostileThreat( const idPlayer &player ) const;
	int PassedExit( const idDict &profile, const char *track ) const;
	void ChooseScore( const idDict &profile, const idPlayer &player );
	void Publish( );
};

CLASS_DECLARATION( idEntity, idJKXScore )
END_CLASS

idJKXScore::~idJKXScore( ) {
	FreeSoundEmitter( true );
}

void idJKXScore::Spawn( ) {
	BecomeActive( TH_THINK );
}

void idJKXScore::Save( idSaveGame *savefile ) const {
	savefile->WriteInt( int( state ) );
	savefile->WriteInt( nextCheck );
	savefile->WriteInt( nextThreat );
	savefile->WriteInt( phaseStart );
	savefile->WriteInt( phaseOffset );
	savefile->WriteInt( phaseDuration );
	savefile->WriteInt( finishTime );
	savefile->WriteInt( entryOffset );
	savefile->WriteInt( channel );
	for ( int i = 0; i < 2; ++i ) {
		savefile->WriteInt( stopTimes[ i ] );
	}
	savefile->WriteBool( threat );
	savefile->WriteBool( warnedBoss );
	savefile->WriteString( destination );
	savefile->WriteString( overrideCue );
}

void idJKXScore::Restore( idRestoreGame *savefile ) {
	int savedState;
	savefile->ReadInt( savedState );
	if ( savedState < JKX_SCORE_START || savedState > JKX_SCORE_DEAD_SILENCE ) {
		savefile->Error( "Invalid saved JKX score state" );
		return;
	}
	state = jkxScoreState_t( savedState );
	savefile->ReadInt( nextCheck );
	savefile->ReadInt( nextThreat );
	savefile->ReadInt( phaseStart );
	savefile->ReadInt( phaseOffset );
	savefile->ReadInt( phaseDuration );
	savefile->ReadInt( finishTime );
	savefile->ReadInt( entryOffset );
	savefile->ReadInt( channel );
	if ( channel < 0 || channel > 1 ) {
		savefile->Error( "Invalid saved JKX score channel" );
		return;
	}
	for ( int i = 0; i < 2; ++i ) {
		savefile->ReadInt( stopTimes[ i ] );
	}
	savefile->ReadBool( threat );
	savefile->ReadBool( warnedBoss );
	savefile->ReadString( destination );
	savefile->ReadString( overrideCue );
	BecomeActive( TH_THINK );
}

s_channelType idJKXScore::Channel( int index ) {
	return index == 0 ? SND_CHANNEL_BODY : SND_CHANNEL_BODY2;
}

void idJKXScore::FadeCurrent( ) {
	idSoundEmitter *emitter = soundSystem->EmitterForIndex( SOUNDWORLD_GAME, GetSoundEmitter( ) );
	if ( emitter != NULL && emitter->CurrentlyPlaying( Channel( channel ) ) ) {
		emitter->FadeSound( Channel( channel ), -60.0f, 1.0f );
		stopTimes[ channel ] = gameLocal.time + JKX_SCORE_FADE;
	}
}

bool idJKXScore::Play( const char *name, int duration, int offset ) {
	const idSoundShader *shader = name[ 0 ] == '\0' ? NULL : declManager->FindSound( name, false );
	if ( shader == NULL || shader->GetParms( )->volume <= 0.0f ) {
		gameLocal.Warning( "JKX score cue is missing or silent: '%s'", name );
		nextCheck = gameLocal.time + 1000;
		return false;
	}
	const int nextChannel = 1 - channel;
	StopSound( Channel( nextChannel ), false );
	stopTimes[ nextChannel ] = 0;

	// The exported loop has one sample. Native looping sound diversity selects its
	// starting playback offset. Use the middle of the millisecond rounding interval.
	const float oldDiversity = refSound.diversity;
	const bool	seek		 = offset > 0 && offset < duration;
	refSound.diversity		 = seek ? ( float( offset ) + 0.5f ) / float( duration ) : 0.0f;
	int flags				 = SSF_GLOBAL | SSF_MUSIC | SSF_NO_OCCLUSION;
	if ( !seek ) {
		flags |= SSF_NO_RANDOMSTART;
	}
	int		   length  = 0;
	const bool started = StartSoundShader( shader, Channel( nextChannel ), flags, false, &length );
	refSound.diversity = oldDiversity;
	if ( !started || length <= 0 ) {
		StopSound( Channel( nextChannel ), false );
		nextCheck = gameLocal.time + 1000;
		return false;
	}

	FadeCurrent( );
	channel					= nextChannel;
	idSoundEmitter *emitter = soundSystem->EmitterForIndex( SOUNDWORLD_GAME, GetSoundEmitter( ) );
	if ( emitter != NULL ) {
		emitter->FadeSound( Channel( channel ), -60.0f, 0.0f );
		emitter->FadeSound( Channel( channel ), 0.0f, 1.0f );
	}
	spawnArgs.Set( "jkx_music_playing", name );
	if ( cvarSystem->GetCVarBool( "developer" ) ) {
		gameLocal.Printf( "JKX_MUSIC_CUE %s length=%d offset=%d gain=%.3f\n", name, length, offset,
						  shader->GetParms( )->volume );
	}
	return true;
}

bool idJKXScore::PlayLoop( const char *cue, int duration, int offset, jkxScoreState_t nextState ) {
	if ( !Play( cue, duration, offset ) ) {
		return false;
	}
	state		  = nextState;
	phaseStart	  = gameLocal.time;
	phaseDuration = duration;
	phaseOffset	  = offset;
	return true;
}

bool idJKXScore::HostileThreat( const idPlayer &player ) const {
	const idVec3 position = player.GetPhysics( )->GetOrigin( );
	for ( idEntity *entity = gameLocal.spawnedEntities.Next( ); entity != NULL; entity = entity->spawnNode.Next( ) ) {
		if ( !entity->IsType( idAI::GetClassType( ) ) || entity->health <= 0 || entity->IsHidden( ) ||
			 entity->spawnArgs.GetInt( "team" ) != 1 || entity->spawnArgs.GetBool( "cinematic" ) ||
			 entity->spawnArgs.GetBool( "jkx_no_npc_shots" ) || entity->spawnArgs.GetBool( "jkx_no_ranged_fire" ) ||
			 ( entity->GetPhysics( )->GetOrigin( ) - position ).LengthSqr( ) > 2048.0f * 2048.0f ||
			 !gameLocal.InPlayerPVS( entity ) ) {
			continue;
		}
		const idEntity *enemy = static_cast<const idAI *>( entity )->GetEnemy( );
		if ( enemy != NULL && ( enemy == &player || enemy->spawnArgs.GetInt( "team" ) == 2 ) ) {
			return true;
		}
	}
	return false;
}

int idJKXScore::PassedExit( const idDict &profile, const char *track ) const {
	if ( phaseDuration <= 0 ) {
		return -1;
	}
	const int elapsed = gameLocal.time - phaseStart + phaseOffset;
	const int phase	  = elapsed % phaseDuration;
	const int count	  = idMath::ClampInt( 0, 512, profile.GetInt( va( "%s_exits", track ) ) );
	int		  closest = -1;
	int		  age	  = 301;
	for ( int index = 0; index < count; ++index ) {
		const int marker = profile.GetInt( va( "%s_exit%d", track, index ), "-1" );
		if ( marker < 0 || marker >= phaseDuration ) {
			continue;
		}
		const int markerAge = ( phase + phaseDuration - marker ) % phaseDuration;
		if ( markerAge <= elapsed && markerAge < age ) {
			age		= markerAge;
			closest = index;
		}
	}
	return closest;
}

void idJKXScore::SetCinematicCue( const char *cue, bool restart ) {
	overrideCue = restart ? "" : cue;
	if ( restart ) {
		spawnArgs.Set( "jkx_music_request", "dm_auto" );
	}
	nextCheck = gameLocal.time;
}

void idJKXScore::ChooseScore( const idDict &profile, const idPlayer &player ) {
	idStr request = spawnArgs.GetString( "jkx_music_request", "dm_auto" );
	request.ToLower( );
	if ( request.Icmpn( "dm_", 3 ) == 0 ) {
		request.StripLeading( "dm_" );
	}
	if ( player.health <= 0 ) {
		request = "death";
	}
	if ( state == JKX_SCORE_DEAD_SILENCE ) {
		return;
	}
	if ( state == JKX_SCORE_DEATH ) {
		if ( gameLocal.time >= finishTime ) {
			FadeCurrent( );
			state = JKX_SCORE_DEAD_SILENCE;
		}
		return;
	}
	if ( request == "death" ) {
		if ( Play( profile.GetString( "death" ), 0, 0 ) ) {
			state	   = JKX_SCORE_DEATH;
			finishTime = gameLocal.time + profile.GetInt( "death_ms" );
		}
		return;
	}
	if ( !overrideCue.IsEmpty( ) ) {
		if ( state != JKX_SCORE_OVERRIDE || overrideCue != spawnArgs.GetString( "jkx_music_playing" ) ) {
			if ( Play( overrideCue, 0, 0 ) ) {
				state = JKX_SCORE_OVERRIDE;
			}
		}
		return;
	}
	if ( request == "boss" ) {
		if ( !warnedBoss ) {
			gameLocal.Warning( "JKX score profile has no boss cue" );
			warnedBoss = true;
		}
		request = "explore";
	} else if ( request != "explore" && request != "action" && request != "silence" && request != "auto" ) {
		gameLocal.Warning( "Invalid JKX score state '%s'", request.c_str( ) );
		spawnArgs.Set( "jkx_music_request", "dm_auto" );
		request = "auto";
	}
	if ( request == "auto" ) {
		if ( gameLocal.time >= nextThreat ) {
			nextThreat = gameLocal.time + 1000;
			threat	   = HostileThreat( player );
		}
		request = threat ? "action" : "explore";
	}

	if ( request == "action" ) {
		if ( state != JKX_SCORE_ACTION ) {
			PlayLoop( profile.GetString( "action" ), profile.GetInt( "action_ms" ), 0, JKX_SCORE_ACTION );
		}
		return;
	}
	if ( state == JKX_SCORE_TRANSITION ) {
		if ( gameLocal.time >= finishTime ) {
			if ( destination.IsEmpty( ) ) {
				FadeCurrent( );
				state = JKX_SCORE_SILENCE;
			} else {
				PlayLoop( destination, profile.GetInt( "explore_ms" ), entryOffset, JKX_SCORE_EXPLORE );
			}
		}
		return;
	}
	if ( state == JKX_SCORE_ACTION || ( state == JKX_SCORE_EXPLORE && request == "silence" ) ) {
		const char *track  = JKX_SCORE_STATES[ state ];
		const int	marker = PassedExit( profile, track );
		if ( marker >= 0 ) {
			const idStr cue = profile.GetString( va( "%s_cue%d", track, marker ) );
			if ( Play( cue, 0, 0 ) ) {
				destination = profile.GetString( va( "%s_entry%d", track, marker ) );
				entryOffset = profile.GetInt( va( "%s_offset%d", track, marker ) );
				finishTime	= gameLocal.time + profile.GetInt( va( "%s_cue_ms%d", track, marker ) );
				state		= JKX_SCORE_TRANSITION;
			}
			return;
		}
		if ( profile.GetInt( va( "%s_exits", track ) ) > 0 ) {
			return;
		}
	}
	if ( request == "silence" ) {
		if ( state != JKX_SCORE_SILENCE ) {
			FadeCurrent( );
			state = JKX_SCORE_SILENCE;
		}
	} else if ( state != JKX_SCORE_EXPLORE ) {
		PlayLoop( profile.GetString( "explore" ), profile.GetInt( "explore_ms" ), 0, JKX_SCORE_EXPLORE );
	}
}

void idJKXScore::Publish( ) {
	spawnArgs.Set( "jkx_music_state", JKX_SCORE_STATES[ state ] );
	spawnArgs.SetBool( "jkx_music_threat", threat );
	idSoundEmitter *emitter = soundSystem->EmitterForIndex( SOUNDWORLD_GAME, GetSoundEmitter( ) );
	spawnArgs.SetBool( "jkx_music_audible", emitter != NULL && emitter->CurrentlyPlaying( Channel( channel ) ) );
}

void idJKXScore::Think( ) {
	if ( !gameLocal.isNewFrame ) {
		return;
	}
	for ( int i = 0; i < 2; ++i ) {
		if ( stopTimes[ i ] != 0 && gameLocal.time >= stopTimes[ i ] ) {
			StopSound( Channel( i ), false );
			stopTimes[ i ] = 0;
		}
	}
	if ( gameLocal.time < nextCheck ) {
		return;
	}
	nextCheck				= gameLocal.time + JKX_SCORE_POLL;
	const idPlayer *player	= gameLocal.GetLocalPlayer( );
	const idDict   *profile = gameLocal.FindEntityDefDict( spawnArgs.GetString( "jkx_music_profile" ), false );
	if ( player != NULL && profile != NULL ) {
		ChooseScore( *profile, *player );
		Publish( );
	}
}

idJKXScore *FindJKXScore( ) {
	idEntity *entity = gameLocal.FindEntity( JKX_SCORE_NAME );
	return entity != NULL && entity->IsType( idJKXScore::GetClassType( ) ) ? static_cast<idJKXScore *>( entity ) : NULL;
}
} // namespace

void JKXStartMapScore( ) {
	if ( gameLocal.isMultiplayer || gameLocal.world == NULL ||
		 idStr::Icmp( gameLocal.world->spawnArgs.GetString( "jkx_title" ), "jk2" ) != 0 ||
		 gameLocal.FindEntity( JKX_SCORE_NAME ) != NULL ) {
		return;
	}
	idStr map = gameLocal.world->spawnArgs.GetString( "jkx_score_map" );
	if ( map.IsEmpty( ) ) {
		map = gameLocal.GetMapName( );
		map.StripPath( );
		map.StripFileExtension( );
		map.StripLeading( "jkx_campaign_" );
	}
	if ( map != "kejim_post" && map != "kejim_base" ) {
		return;
	}
	const idStr profile = "jkx_music_" + map;
	if ( gameLocal.FindEntityDefDict( profile, false ) == NULL ) {
		return;
	}

	idDict args;
	args.Set( "classname", "jkx_score_runtime" );
	args.Set( "spawnclass", "idJKXScore" );
	args.Set( "name", JKX_SCORE_NAME );
	args.Set( "jkx_music_profile", profile );
	args.Set( "jkx_music_request", "dm_auto" );
	args.Set( "cinematic", "1" );
	args.Set( "noclipmodel", "1" );
	idEntity *controller = NULL;
	if ( !gameLocal.SpawnEntityDef( args, &controller, false ) || controller == NULL ) {
		gameLocal.Warning( "Could not start JKX score profile '%s'", profile.c_str( ) );
	}
}

CLASS_DECLARATION( idEntity, idJKXCinematicMusic )
EVENT( EV_Activate, idJKXCinematicMusic::Event_Activate )
END_CLASS

void idJKXCinematicMusic::Event_Activate( idEntity * ) {
	if ( gameLocal.isMultiplayer || gameLocal.world == NULL ||
		 idStr::Icmp( gameLocal.world->spawnArgs.GetString( "jkx_title" ), "jk2" ) != 0 ) {
		return;
	}
	const char *shaderName = spawnArgs.GetString( "s_shader" );
	if ( shaderName[ 0 ] == '\0' || declManager->FindSound( shaderName, false ) == NULL ) {
		gameLocal.Warning( "JKX cinematic music target '%s' has no sound shader '%s'", name.c_str( ), shaderName );
		return;
	}
	if ( idJKXScore *score = FindJKXScore( ) ) {
		const bool restart = idStr::Icmp( spawnArgs.GetString( "jkx_source_targetname" ), "restart_music02" ) == 0;
		score->SetCinematicCue( shaderName, restart );
		return;
	}
	// Use the same exclusive sound-world channel as sys.music so the restart replaces the cinematic loop.
	soundSystem->PlayShaderDirectly( SOUNDWORLD_GAME, shaderName );
}

const idEventDef EV_Speaker_On( "On", NULL );
const idEventDef EV_Speaker_Off( "Off", NULL );
const idEventDef EV_Speaker_Timer( "<timer>", NULL );

CLASS_DECLARATION( idEntity, idSound )
	EVENT( EV_Activate,				idSound::Event_Trigger )
	EVENT( EV_Speaker_On,			idSound::Event_On )
	EVENT( EV_Speaker_Off,			idSound::Event_Off )
	EVENT( EV_Speaker_Timer,		idSound::Event_Timer )
END_CLASS


/*
================
idSound::idSound
================
*/
idSound::idSound( void ) {
	lastSoundVol = 0.0f;
	soundVol = 0.0f;
	shakeTranslate.Zero();
	shakeRotate.Zero();
	random = 0.0f;
	wait = 0.0f;
	timerOn = false;
	playingUntilTime = 0;
}

idSound::~idSound( ) {
	if ( spawnArgs.GetBool( "jkx_cinematic_speaker_loop" ) && refSound.referenceSoundHandle >= 0 ) {
		// A non-immediate emitter release waits for playback to finish. These loops never finish.
		FreeSoundEmitter( true );
	}
}

/*
================
idSound::Save
================
*/
void idSound::Save( idSaveGame *savefile ) const {
	savefile->WriteFloat( lastSoundVol );
	savefile->WriteFloat( soundVol );
	savefile->WriteFloat( random );
	savefile->WriteFloat( wait );
	savefile->WriteBool( timerOn );
	savefile->WriteVec3( shakeTranslate );
	savefile->WriteAngles( shakeRotate );
	savefile->WriteInt( playingUntilTime );
}

/*
================
idSound::Restore
================
*/
void idSound::Restore( idRestoreGame *savefile ) {
	savefile->ReadFloat( lastSoundVol );
	savefile->ReadFloat( soundVol );
	savefile->ReadFloat( random );
	savefile->ReadFloat( wait );
	savefile->ReadBool( timerOn );
	savefile->ReadVec3( shakeTranslate );
	savefile->ReadAngles( shakeRotate );
	savefile->ReadInt( playingUntilTime );

	// Old prison saves carry the global looping emitter. Migrate its args and
	// emitter together, preserving whether the security console already silenced
	// it. Revised saves retain their serialized timer (including quiet gaps).
	if ( Awakening_RepairPrisonAlarm( spawnArgs ) ) {
		idSoundEmitter *emitter = soundSystem->EmitterForIndex( SOUNDWORLD_GAME, refSound.referenceSoundHandle );
		const bool wasOn = timerOn || ( emitter && emitter->CurrentlyPlaying() );
		CancelEvents( &EV_Speaker_Timer );
		FreeSoundEmitter( true );
		gameEdit->ParseSpawnArgsToRefSound( &spawnArgs, &refSound );
		refSound.listenerId = entityNumber + 1;
		spawnArgs.GetFloat( "wait", "0", wait );
		spawnArgs.GetFloat( "random", "0", random );
		timerOn = false;
		playingUntilTime = 0;
		if ( wasOn ) {
			PostEventMS( &EV_Speaker_On, 0 );
		}
	}
}

/*
================
idSound::Spawn
================
*/
void idSound::Spawn( void ) {
	spawnArgs.GetVector( "move", "0 0 0", shakeTranslate );
	spawnArgs.GetAngles( "rotate", "0 0 0", shakeRotate );
	spawnArgs.GetFloat( "random", "0", random );
	spawnArgs.GetFloat( "wait", "0", wait );

	if ( ( wait > 0.0f ) && ( random >= wait ) ) {
		random = wait - 0.001;
		gameLocal.Warning( "speaker '%s' at (%s) has random >= wait", name.c_str(), GetPhysics()->GetOrigin().ToString(0) );
	}

	soundVol		= 0.0f;
	lastSoundVol	= 0.0f;

	if ( ( shakeRotate != ang_zero ) || ( shakeTranslate != vec3_zero ) ) {
		BecomeActive( TH_THINK );
	}

	if ( !refSound.waitfortrigger && ( wait > 0.0f ) ) {
		timerOn = true;
		PostEventSec( &EV_Speaker_Timer, wait + gameLocal.random.CRandomFloat() * random );
	} else {
		timerOn = false;
	}

}

/*
================
idSound::Event_Trigger

this will toggle the idle idSound on and off
================
*/
void idSound::Event_Trigger( idEntity *activator ) {
	if ( spawnArgs.GetBool( "jkx_speaker_on_activator" ) && !gameLocal.isMultiplayer && gameLocal.world != NULL &&
		 idStr::Icmp( gameLocal.world->spawnArgs.GetString( "jkx_title" ), "jk2" ) == 0 ) {
		if ( !spawnArgs.GetBool( "s_looping" ) ) {
			if ( activator != NULL && activator != this && activator != gameLocal.world ) {
				activator->StartSoundShader( refSound.shader, SND_CHANNEL_ANY, 0, false, NULL );
			}
			return;
		}
		idSoundEmitter *emitter = soundSystem->EmitterForIndex( SOUNDWORLD_GAME, refSound.referenceSoundHandle );
		if ( emitter != NULL && emitter->CurrentlyPlaying( ) ) {
			DoSound( false );
			Unbind( );
			return;
		}
		if ( activator == NULL || activator == this || activator == gameLocal.world ) {
			gameLocal.Warning( "JKX cinematic speaker '%s' requires an entity activator", name.c_str( ) );
			return;
		}
		Unbind( );
		SetOrigin( activator->GetPhysics( )->GetOrigin( ) );
		Bind( activator, false );
		DoSound( true );
		return;
	}
	if ( wait > 0.0f ) {
		if ( timerOn ) {
			timerOn = false;
			CancelEvents( &EV_Speaker_Timer );
		} else {
			timerOn = true;
			DoSound( true );
			PostEventSec( &EV_Speaker_Timer, wait + gameLocal.random.CRandomFloat() * random );
		}
	} else {
		if ( gameLocal.isMultiplayer ) {
// RAVEN BEGIN
			idSoundEmitter* emitter = NULL;
			emitter = soundSystem->EmitterForIndex(SOUNDWORLD_GAME, refSound.referenceSoundHandle);
			if ( emitter && ( gameLocal.time < playingUntilTime ) ) {
// RAVEN END
				DoSound( false );
			} else {
				DoSound( true );
			}
		} else {
// RAVEN BEGIN
			idSoundEmitter* emitter = NULL;
			emitter = soundSystem->EmitterForIndex(SOUNDWORLD_GAME, refSound.referenceSoundHandle);
			if ( emitter && emitter->CurrentlyPlaying() ) {
// RAVEN END
				DoSound( false );
			} else {
				DoSound( true );
			}
		}
	}
}

/*
================
idSound::Event_Timer
================
*/
void idSound::Event_Timer( void ) {
	DoSound( true );
	PostEventSec( &EV_Speaker_Timer, wait + gameLocal.random.CRandomFloat() * random );
}

/*
================
idSound::Think
================
*/
void idSound::Think( void ) {
	idAngles	ang;

	// run physics
	RunPhysics();

	// clear out our update visuals think flag since we never call Present
	BecomeInactive( TH_UPDATEVISUALS );
}

/*
===============
idSound::UpdateChangableSpawnArgs
===============
*/
void idSound::UpdateChangeableSpawnArgs( const idDict *source ) {

	idEntity::UpdateChangeableSpawnArgs( source );

	if ( source ) {
		FreeSoundEmitter( true );
		refSound.referenceSoundHandle = soundSystem->AllocSoundEmitter( SOUNDWORLD_GAME );

		spawnArgs.Copy( *source );
		gameEdit->ParseSpawnArgsToRefSound( &spawnArgs, &refSound );

		idVec3 origin;
		idMat3 axis;

		if ( GetPhysicsToSoundTransform( origin, axis ) ) {
			refSound.origin = GetPhysics()->GetOrigin() + origin * axis;
		} else {
			refSound.origin = GetPhysics()->GetOrigin();
		}

		spawnArgs.GetFloat( "random", "0", random );
		spawnArgs.GetFloat( "wait", "0", wait );

		if ( ( wait > 0.0f ) && ( random >= wait ) ) {
			random = wait - 0.001;
			gameLocal.Warning( "speaker '%s' at (%s) has random >= wait", name.c_str(), GetPhysics()->GetOrigin().ToString(0) );
		}

		if ( !refSound.waitfortrigger && ( wait > 0.0f ) ) {
			timerOn = true;
			DoSound( false );
			CancelEvents( &EV_Speaker_Timer );
			PostEventSec( &EV_Speaker_Timer, wait + gameLocal.random.CRandomFloat() * random );
// RAVEN BEGIN
		} else  if ( !refSound.waitfortrigger ) {

			idSoundEmitter *emitter = soundSystem->EmitterForIndex( SOUNDWORLD_GAME, refSound.referenceSoundHandle );
			if( !( emitter && emitter->CurrentlyPlaying() ) ) {
// RAVEN END
				// start it if it isn't already playing, and we aren't waitForTrigger
				DoSound( true );
				timerOn = false;
			}
		}
	}
}

/*
===============
idSound::SetSound
===============
*/
void idSound::SetSound( const char *sound, int channel ) {
	const idSoundShader *shader = declManager->FindSound( sound );
	if ( shader != refSound.shader ) {
		FreeSoundEmitter( true );
	}
	gameEdit->ParseSpawnArgsToRefSound(&spawnArgs, &refSound);
	refSound.shader = shader;
// RAVEN BEGIN
	// start it if it isn't already playing, and we aren't waitForTrigger
	idSoundEmitter *emitter = soundSystem->EmitterForIndex( SOUNDWORLD_GAME, refSound.referenceSoundHandle );
    if ( !refSound.waitfortrigger && !( emitter && emitter->CurrentlyPlaying() ) ) {
// RAVEN END
		DoSound( true );
	}

}

/*
================
idSound::DoSound
================
*/
void idSound::DoSound( bool play ) {
	if ( play ) {
		StartSoundShader( refSound.shader, SND_CHANNEL_ANY, refSound.parms.soundShaderFlags, true, &playingUntilTime );
		playingUntilTime += gameLocal.time;
	} else {
		StopSound( SND_CHANNEL_ANY, true );
		playingUntilTime = 0;
	}
}

/*
================
idSound::Event_On
================
*/
void idSound::Event_On( void ) {
	if ( wait > 0.0f ) {
		timerOn = true;
		PostEventSec( &EV_Speaker_Timer, wait + gameLocal.random.CRandomFloat() * random );
	}
	DoSound( true );
}

/*
================
idSound::Event_Off
================
*/
void idSound::Event_Off( void ) {
	if ( timerOn ) {
		timerOn = false;
		CancelEvents( &EV_Speaker_Timer );
	}
	DoSound( false );
}

// RAVEN BEGIN
// abahr: so we only set the referenceSounds on our targets once
/*
================
idSound::FindTargets
================
*/
void idSound::FindTargets() {
	idEntity::FindTargets();

	if( !targets.Num() ) {// I don't think we ever get in here unless we have targets
		return;
	}

	idSoundEmitter *emitter = soundSystem->EmitterForIndex( SOUNDWORLD_GAME, refSound.referenceSoundHandle );
	if ( !emitter ) { 
		// if we have targets lets get an emitter
		refSound.referenceSoundHandle = soundSystem->AllocSoundEmitter( SOUNDWORLD_GAME );
	}

	SetTargetSoundHandles();
}
// RAVEN END

/*
===============
idSound::ShowEditingDialog
===============
*/
void idSound::ShowEditingDialog( void ) {
	common->InitTool( EDITOR_SOUND, &spawnArgs );
}

// RAVEN BEGIN
// jshepard: Allow speakers to target lights and have those lights use this speaker's refSound
/*
===============
idSound::SetSoundHandles
===============
*/
void idSound::SetTargetSoundHandles( void ) {
//this code is mostly boosted from a similar function in light.cpp
	int i;
	idEntity *targetEnt;

	//is this check really necessary? We are a speaker after all...
	if ( !soundSystem->EmitterForIndex( SOUNDWORLD_GAME, refSound.referenceSoundHandle ) ) {
		return;
	}
	
	for ( i = 0; i < targets.Num(); i++ ) {
		targetEnt = targets[ i ].GetEntity();
// RAVEN BEGIN
// jnewquist: Use accessor for static class type 
		if ( targetEnt && targetEnt->IsType( idLight::GetClassType() ) ) {
// RAVEN END
			idLight	*light = static_cast<idLight*>(targetEnt);

			//no need to make this speaker a lightparent....
			//light->lightParent = this;

			// explicitly delete any sounds on the entity
			light->FreeSoundEmitter( true );

			// manually set the refSound to this light's refSound
			light->SetRefSound(refSound.referenceSoundHandle);

			// update the renderEntity to the renderer
			light->UpdateVisuals();
		}
	}	
}

// abahr:
/*
================
idSound::GetPhysicsToSoundTransform
================
*/
bool idSound::GetPhysicsToSoundTransform( idVec3 &origin, idMat3 &axis ) {
	origin = shakeTranslate.Random( spawnArgs.GetVector("move_random_delta"), gameLocal.random );
	axis = shakeRotate.Random( spawnArgs.GetVector("shake_random_delta"), gameLocal.random ).ToMat3();
	return true;
}
// RAVEN END
