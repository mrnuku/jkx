#include "Game_local.h"
#include "Score.h"


/*
	JK2 score behavior reference: Raven Jedi Outcast 85f58467344d3ccbc6e2501a9af573ff4488a898,
	code/game/g_main.cpp and code/client/snd_music.cpp. Uses the native game sound world.
*/
const char *const JKX_SCORE_NAME = "jkx_music_controller";
const int		  JKX_SCORE_POLL = 100;
const int		  JKX_SCORE_FADE = 1000;


const char *const JKX_SCORE_STATES[] = { "start",	"explore",	"action", "transition",
										 "silence", "override", "death",  "dead_silence" };

idJKXScore *FindJKXScore( ) {
	idEntity *entity = gameLocal.FindEntity( JKX_SCORE_NAME );
	return entity != NULL && entity->IsType( idJKXScore::GetClassType( ) ) ? static_cast<idJKXScore *>( entity ) : NULL;
}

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
