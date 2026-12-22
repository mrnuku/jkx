#include "../../../Game_local.h"
#include "Score.h"
#include "../../ai/AlertEvents.h"


/*
	JK2 score behavior reference: Raven Jedi Outcast 85f58467344d3ccbc6e2501a9af573ff4488a898,
	code/game/g_main.cpp and code/client/snd_music.cpp. Uses the native game sound world.
*/
const char *const SCORE_NAME = "music_controller";
const int		  SCORE_POLL = 100;
const int		  SCORE_FADE = 1000;


const char *const SCORE_STATES[] = { "start",	 "explore", "action",		"transition", "silence",
									 "override", "death",	"dead_silence", "boss" };

jkxScore *FindScore( ) {
	idEntity *entity = gameLocal.FindEntity( SCORE_NAME );
	return entity != NULL && entity->IsType( jkxScore::GetClassType( ) ) ? static_cast<jkxScore *>( entity ) : NULL;
}

void StartMapScore( ) {
	if ( gameLocal.world == NULL || gameLocal.CampaignTitle( ) == jkx::TITLE_UNSET ||
		 gameLocal.FindEntity( SCORE_NAME ) != NULL ) {
		return;
	}
	idDict &world = gameLocal.world->spawnArgs;
	if ( world.FindKey( "target_music" ) ) {
		// A target already changed CS_MUSIC. Never restart its loop during
		// a delayed startup callback or after restoring the native emitter.
		return;
	}
	const idStr music  = world.GetString( "music" );
	const idStr shader = world.GetString( "snd_level_music" );
	const idStr prefix = gameLocal.CampaignTitle( ) == jkx::GAME_JK3 ? "music_jk3_" : "music_";
	world.Set( "target_music", music );

	// Music_DynamicDataAvailable uses the server level name for an empty
	// music string. This is how both Yavin maps select their dynamic score.
	if ( music.IsEmpty( ) && shader.IsEmpty( ) ) {
		idStr map = world.GetString( "score_map" );
		if ( map.IsEmpty( ) ) {
			map = gameLocal.GetMapName( );
			map.StripPath( );
			map.StripFileExtension( );
			map.StripLeading( "campaign_" );
		}
		jkxScore::StartProfile( prefix + map );
		return;
	}

	// A literal file takes precedence over the map's dynamic set. For an
	// authored dynamic label the converter also supplies an explore loop
	// for levels without a complete transition profile.
	if ( world.GetBool( "music_dynamic" ) ) {
		idStr profile = world.GetString( "music_profile", music );
		profile.StripPath( );
		if ( !profile.IsEmpty( ) && jkxScore::StartProfile( prefix + profile ) ) {
			return;
		}
	}
	const idSoundShader *track = shader.IsEmpty( ) ? NULL : declManager->FindSound( shader, false );
	if ( !track ) {
		gameLocal.Warning( "No level music binding for '%s' (shader '%s')", music.c_str( ), shader.c_str( ) );
		return;
	}
	// Literal maps still need a controller for ICARUS SET_MUSIC_STATE.
	if ( jkxScore *score = jkxScore::EnsureController( ) ) {
		score->SetCinematicCue( shader, false, true );
	}
}

jkxScore *jkxScore::StartProfile( const idStr &profile ) {
	if ( gameLocal.FindEntityDefDict( profile, false ) == NULL ) {
		return NULL;
	}
	if ( jkxScore *score = EnsureController( ) ) {
		score->spawnArgs.Set( "music_profile", profile );
		// target_play_music changes CS_MUSIC independently of the current
		// CS_DYNAMIC_MUSIC_STATE, even if its use script just set that state.
		score->SetCinematicCue( "", false );
		score->warnedBoss = false;
		score->state	  = SCORE_START;
		score->dmBeatTime = 0;
		return score;
	}
	return NULL;
}

jkxScore *jkxScore::EnsureController( ) {
	if ( gameLocal.CampaignTitle( ) == jkx::TITLE_UNSET ) {
		return NULL;
	}
	if ( jkxScore *score = FindScore( ) ) {
		return score;
	}
	if ( gameLocal.FindEntity( SCORE_NAME ) != NULL ) {
		return NULL;
	}

	idDict args;
	args.Set( "classname", "score_runtime" );
	args.Set( "spawnclass", "jkxScore" );
	args.Set( "name", SCORE_NAME );
	args.Set( "music_request", "dm_auto" );
	args.Set( "cinematic", "1" );
	args.Set( "noclipmodel", "1" );
	idEntity *controller = NULL;
	if ( !gameLocal.SpawnEntityDef( args, &controller, false ) || controller == NULL ) {
		gameLocal.Warning( "Could not start JKX score controller" );
		return NULL;
	}
	return static_cast<jkxScore *>( controller );
}


CLASS_DECLARATION( idEntity, jkxScore )
END_CLASS

jkxScore::~jkxScore( ) {
	FreeSoundEmitter( true );
}

void jkxScore::Spawn( ) {
	BecomeActive( TH_THINK );
}

void jkxScore::Save( idSaveGame *savefile ) const {
	savefile->WriteInt( int( state ) );
	savefile->WriteInt( nextCheck );
	savefile->WriteInt( dmBeatTime );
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

void jkxScore::Restore( idRestoreGame *savefile ) {
	int savedState;
	savefile->ReadInt( savedState );
	if ( savedState < SCORE_START || savedState > SCORE_BOSS ) {
		savefile->Error( "Invalid saved JKX score state" );
		return;
	}
	state = scoreState_t( savedState );
	savefile->ReadInt( nextCheck );
	savefile->ReadInt( dmBeatTime );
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

s_channelType jkxScore::Channel( int index ) {
	return index == 0 ? SND_CHANNEL_BODY : SND_CHANNEL_BODY2;
}

void jkxScore::FadeCurrent( ) {
	idSoundEmitter *emitter = soundSystem->EmitterForIndex( SOUNDWORLD_GAME, GetSoundEmitter( ) );
	if ( emitter != NULL && emitter->CurrentlyPlaying( Channel( channel ) ) ) {
		emitter->FadeSound( Channel( channel ), -60.0f, 1.0f );
		stopTimes[ channel ] = gameLocal.time + SCORE_FADE;
	}
}

bool jkxScore::Play( const char *name, int duration, int offset ) {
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
	spawnArgs.Set( "music_playing", name );
	if ( cvarSystem->GetCVarBool( "developer" ) ) {
		gameLocal.Printf( "JKX_MUSIC_CUE %s length=%d offset=%d gain=%.3f\n", name, length, offset,
						  shader->GetParms( )->volume );
	}
	return true;
}

bool jkxScore::PlayLoop( const char *cue, int duration, int offset, scoreState_t nextState ) {
	if ( !Play( cue, duration, offset ) ) {
		return false;
	}
	state		  = nextState;
	phaseStart	  = gameLocal.time;
	phaseDuration = duration;
	phaseOffset	  = offset;
	return true;
}

bool jkxScore::HostileThreat( const idPlayer &player ) const {
	const idVec3 center = player.GetPhysics( )->GetOrigin( );
	for ( idEntity *entity = gameLocal.spawnedEntities.Next( ); entity != NULL; entity = entity->spawnNode.Next( ) ) {
		if ( !entity->IsType( idAI::GetClassType( ) ) || entity->health <= 0 || entity->IsHidden( ) ||
			 entity->spawnArgs.GetInt( "team" ) != 1 || entity->spawnArgs.GetBool( "cinematic" ) ||
			 entity->spawnArgs.GetBool( "no_npc_shots" ) || entity->spawnArgs.GetBool( "no_ranged_fire" ) ||
			 ( entity->GetPhysics( )->GetOrigin( ) - center ).LengthSqr( ) > 2048.0f * 2048.0f ||
			 !gameLocal.InPlayerPVS( entity ) ) {
			continue;
		}
		const idEntity *enemy = static_cast<const idAI *>( entity )->GetEnemy( );
		if ( enemy != NULL && ( enemy == &player || enemy->spawnArgs.GetInt( "team" ) == 2 ) ) {
			return true;
		}
	}
	return jkx::DangerMusicJK2( player );
}

int jkxScore::PassedExit( const idDict &profile, const char *track ) const {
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

void jkxScore::SetCinematicCue( const char *cue, bool restart, bool literalTarget ) {
	overrideCue = restart ? "" : cue;
	spawnArgs.SetBool( "music_literal_target", literalTarget );
	if ( restart ) {
		spawnArgs.Set( "music_request", "dm_auto" );
	}
	nextCheck = gameLocal.time;
}

void jkxScore::UpdateOverride( bool silence ) {
	const bool started = state != SCORE_OVERRIDE || overrideCue != spawnArgs.GetString( "music_playing" );
	if ( started ) {
		if ( !Play( overrideCue, 0, 0 ) ) {
			return;
		}
		state = SCORE_OVERRIDE;
	}
	const bool				muted = spawnArgs.GetBool( "music_target_muted" );
	const jkx::targetFade_t fade  = jkx::TargetMusicFade( started, muted, silence );
	if ( fade != jkx::targetFade_t::KEEP ) {
		idSoundEmitter *emitter = soundSystem->EmitterForIndex( SOUNDWORLD_GAME, GetSoundEmitter( ) );
		if ( !emitter ) {
			return;
		}
		emitter->FadeSound( Channel( channel ), fade == jkx::targetFade_t::MUTE ? -60.0f : 0.0f, 1.0f );
	}
	if ( started || fade != jkx::targetFade_t::KEEP ) {
		spawnArgs.SetBool( "music_target_muted", silence );
	}
}

void jkxScore::DynamicMusicUpdate( const idDict &profile, const idPlayer &player ) {
	idStr request = spawnArgs.GetString( "music_request", "dm_auto" );
	request.ToLower( );
	if ( request.Icmpn( "dm_", 3 ) == 0 ) {
		request.StripLeading( "dm_" );
	}
	if ( player.health <= 0 ) {
		request = "death";
	}
	if ( state == SCORE_DEAD_SILENCE ) {
		return;
	}
	if ( state == SCORE_DEATH ) {
		if ( gameLocal.time >= finishTime ) {
			FadeCurrent( );
			state = SCORE_DEAD_SILENCE;
		}
		return;
	}
	if ( state == SCORE_BOSS && overrideCue.IsEmpty( ) &&
		 !jkx::BossMusicCanYield( request == "death", request == "silence" ) ) {
		return;
	}
	if ( request == "death" ) {
		if ( Play( profile.GetString( "death" ), 0, 0 ) ) {
			state	   = SCORE_DEATH;
			finishTime = gameLocal.time + profile.GetInt( "death_ms" );
		}
		return;
	}
	if ( !overrideCue.IsEmpty( ) ) {
		UpdateOverride( false );
		return;
	}
	if ( request == "boss" ) {
		const char		  *boss = profile.GetString( "boss" );
		const scoreState_t next = jkx::BossMusicState( state, *boss != '\0' );
		if ( next == SCORE_BOSS ) {
			if ( state != SCORE_BOSS ) {
				PlayLoop( boss, profile.GetInt( "boss_ms" ), 0, SCORE_BOSS );
			}
			return;
		}
		if ( !warnedBoss ) {
			gameLocal.Warning( "JKX score profile has no boss cue" );
			warnedBoss = true;
		}
		if ( next != SCORE_EXPLORE && next != SCORE_TRANSITION ) {
			return;
		}
		// Let an in-flight transition finish rather than freezing its timer.
		request = "explore";
	} else if ( request != "explore" && request != "action" && request != "silence" && request != "auto" ) {
		gameLocal.Warning( "Invalid JKX score state '%s'", request.c_str( ) );
		spawnArgs.Set( "music_request", "dm_auto" );
		request = "auto";
	}
	if ( request == "auto" ) {
		if ( gameLocal.time >= dmBeatTime ) {
			dmBeatTime = gameLocal.time + 1000;
			threat	   = HostileThreat( player );
		}
		request = threat ? "action" : "explore";
	}

	if ( request == "action" ) {
		if ( state != SCORE_ACTION ) {
			PlayLoop( profile.GetString( "action" ), profile.GetInt( "action_ms" ), 0, SCORE_ACTION );
		}
		return;
	}
	if ( state == SCORE_TRANSITION ) {
		if ( gameLocal.time >= finishTime ) {
			if ( destination.IsEmpty( ) ) {
				FadeCurrent( );
				state = SCORE_SILENCE;
			} else {
				PlayLoop( destination, profile.GetInt( "explore_ms" ), entryOffset, SCORE_EXPLORE );
			}
		}
		return;
	}
	if ( state == SCORE_ACTION || ( state == SCORE_EXPLORE && request == "silence" ) ) {
		const char *track  = SCORE_STATES[ state ];
		const int	marker = PassedExit( profile, track );
		if ( marker >= 0 ) {
			const idStr cue = profile.GetString( va( "%s_cue%d", track, marker ) );
			if ( Play( cue, 0, 0 ) ) {
				destination = profile.GetString( va( "%s_entry%d", track, marker ) );
				entryOffset = profile.GetInt( va( "%s_offset%d", track, marker ) );
				finishTime	= gameLocal.time + profile.GetInt( va( "%s_cue_ms%d", track, marker ) );
				state		= SCORE_TRANSITION;
			}
			return;
		}
		if ( profile.GetInt( va( "%s_exits", track ) ) > 0 ) {
			return;
		}
	}
	if ( request == "silence" ) {
		if ( state != SCORE_SILENCE ) {
			FadeCurrent( );
			state = SCORE_SILENCE;
		}
	} else if ( state != SCORE_EXPLORE ) {
		PlayLoop( profile.GetString( "explore" ), profile.GetInt( "explore_ms" ), 0, SCORE_EXPLORE );
	}
}

void jkxScore::Publish( ) {
	spawnArgs.Set( "music_state", SCORE_STATES[ state ] );
	spawnArgs.SetBool( "music_threat", threat );
	idSoundEmitter *emitter = soundSystem->EmitterForIndex( SOUNDWORLD_GAME, GetSoundEmitter( ) );
	const bool		muted	= state == SCORE_OVERRIDE && spawnArgs.GetBool( "music_target_muted" );
	spawnArgs.SetBool( "music_audible", !muted && emitter != NULL && emitter->CurrentlyPlaying( Channel( channel ) ) );
}

void jkxScore::Think( ) {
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
	nextCheck				= gameLocal.time + SCORE_POLL;
	if ( !overrideCue.IsEmpty( ) && spawnArgs.GetBool( "music_literal_target" ) ) {
		const char *request = spawnArgs.GetString( "music_request" );
		UpdateOverride( !idStr::Icmp( request, "dm_silence" ) || !idStr::Icmp( request, "silence" ) );
		Publish( );
		return;
	}
	const idPlayer *player	= gameLocal.GetLocalPlayer( );
	const idDict   *profile = gameLocal.FindEntityDefDict( spawnArgs.GetString( "music_profile" ), false );
	if ( player != NULL && profile != NULL ) {
		DynamicMusicUpdate( *profile, *player );
		Publish( );
	}
}
