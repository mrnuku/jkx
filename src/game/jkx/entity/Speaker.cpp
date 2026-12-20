#include "../../Game_local.h"
#include "Speaker.h"
#include "SpeakerPolicy.h"
#include "../OutcastRandom.h"

CLASS_DECLARATION( idEntity, jkxSpeaker )
EVENT( EV_Activate, jkxSpeaker::Event_Activate )
END_CLASS

void jkxSpeaker::Spawn( ) {
	if ( GetGameTitle( ) == jkx::TITLE_UNSET ) {
		return;
	}
	const int flags = spawnArgs.GetInt( "spawnflags" );
	if ( !gameLocal.isClient && ( flags & 1 ) ) {
		// Even an activator speaker starts on the map point. It is the
		// later use, not the initial loop, that can select another owner.
		spawnArgs.SetBool( "speaker_loop", true );
	}
	if ( ( flags & 1 ) || jkx::SpeakerTenths( spawnArgs.GetFloat( "random" ) ) ) {
		BecomeActive( TH_THINK );
	}
}

void jkxSpeaker::Save( idSaveGame *savefile ) const {
	savefile->WriteBool( loopPlaying );
}

void jkxSpeaker::Restore( idRestoreGame *savefile ) {
	// Native sound emitters resume with the sound world. Do not replay
	// an already started loop or draw a new repeat deadline here.
	savefile->ReadBool( loopPlaying );
}

const idSoundShader *jkxSpeaker::Noise( int index, const idEntity *actor ) const {
	const char *voice  = spawnArgs.GetString( "speaker_voice" );
	const char *sample = voice[ 0 ] && actor
							 ? actor->spawnArgs.GetString( voice )
							 : spawnArgs.GetString( index > 0 ? va( "snd_noise%d", index ) : "snd_noise" );
	return sample[ 0 ] ? declManager->FindSound( sample, false ) : NULL;
}

void jkxSpeaker::PresentSpeaker( ) {
	if ( !gameLocal.isNewFrame || ( gameLocal.isMultiplayer && !gameLocal.isClient && !gameLocal.isListenServer ) ) {
		return;
	}
	const bool loop = spawnArgs.GetBool( "speaker_loop" );
	// The last sample precached at spawn is also the fixed ET_SPEAKER
	// eventParm. An explicit use can select a different numbered sample.
	const int index = spawnArgs.GetInt( "sounds" );
	if ( loop != loopPlaying ) {
		if ( loop ) {
			StartSoundShader( Noise( index, NULL ), SND_CHANNEL_AMBIENT, SSF_LOOPING, false, NULL );
		} else {
			StopSound( SND_CHANNEL_AMBIENT, false );
		}
		loopPlaying = loop;
	}
	const float random = spawnArgs.GetFloat( "random" );
	if ( !jkx::SpeakerTenths( random ) ) {
		BecomeInactive( TH_THINK );
		return;
	}
	if ( gameLocal.time < spawnArgs.GetInt( "speaker_repeat" ) ||
		 ( !gameLocal.isClient && !( spawnArgs.GetInt( "spawnflags" ) & 4 ) && !gameLocal.InPlayerPVS( this ) ) ) {
		return;
	}
	StartSoundShader( Noise( index, NULL ), SND_CHANNEL_ITEM, 0, false, NULL );
	spawnArgs.SetInt( "speaker_repeat", jkx::SpeakerRepeatTime( gameLocal.time, spawnArgs.GetFloat( "wait" ), random,
																gameLocal.random.CRandomFloat( ) ) );
}

void jkxSpeaker::Think( ) {
	PresentSpeaker( );
	idEntity::Think( );
}

void jkxSpeaker::ClientPredictionThink( ) {
	PresentSpeaker( );
	idEntity::ClientPredictionThink( );
}

bool jkxSpeaker::ClientStale( ) {
	if ( loopPlaying ) {
		StopSound( SND_CHANNEL_AMBIENT, false );
		loopPlaying = false;
	}
	return idEntity::ClientStale( );
}

void jkxSpeaker::ClientUnstale( ) {
	idEntity::ClientUnstale( );
	if ( spawnArgs.GetBool( "speaker_loop" ) ) {
		BecomeActive( TH_THINK );
	}
}

void jkxSpeaker::WriteToSnapshot( idBitMsgDelta &msg ) const {
	msg.WriteBits( spawnArgs.GetBool( "speaker_loop" ), 1 );
}

void jkxSpeaker::ReadFromSnapshot( const idBitMsgDelta &msg ) {
	const bool loop = msg.ReadBits( 1 ) != 0;
	spawnArgs.SetBool( "speaker_loop", loop );
	if ( loop != loopPlaying ) {
		BecomeActive( TH_THINK );
	}
}

void jkxSpeaker::PlayGlobal( ) {
	// Native sound start events carry a shader and channel, but no flags.
	// Use a speaker-only event for Raven's full-volume global sound.
	StartSoundShader( Noise( 0, NULL ), SND_CHANNEL_ANY, SSF_GLOBAL, false, NULL );
}

bool jkxSpeaker::ClientReceiveEvent( int event, int time, const idBitMsg &msg ) {
	if ( event == EVENT_GLOBAL ) {
		if ( time >= gameLocal.clientSnapshotTime - 300 ) {
			PlayGlobal( );
		}
		return true;
	}
	return idEntity::ClientReceiveEvent( event, time, msg );
}

void jkxSpeaker::Event_Activate( idEntity *activator ) {
	const bool mp = gameLocal.isMultiplayer;
	if ( gameLocal.isClient || GetGameTitle( ) == jkx::TITLE_UNSET || IsUseInactive( ) ||
		 spawnArgs.GetBool( "use_disabled" ) ||
		 !jkx::SpeakerReady( mp, gameLocal.time, spawnArgs.GetInt( "speaker_ready" ) ) ) {
		return;
	}
	const char *callback = spawnArgs.GetString( "function" );
	if ( callback[ 0 ] && ( !mp || GetGameTitle( ) == jkx::GAME_JK3 ) ) {
		const function_t *function = FindTargetScript( callback, *this );
		if ( function ) {
			RunTargetScript( function, this, callback, *this );
		}
	}
	const int				   count  = mp ? 0 : spawnArgs.GetInt( "sounds" );
	const int				   index  = count > 0 ? 1 + jk2::RandomInteger( gameLocal.random, count ) : 0;
	const int				   flags  = spawnArgs.GetInt( "spawnflags" );
	const jkx::speakerAction_t action = jkx::SpeakerAction( mp, flags );
	if ( action == jkx::speakerAction_t::Loop || action == jkx::speakerAction_t::ActorLoop ) {
		idEntity *owner = action == jkx::speakerAction_t::Loop ? this : activator;
		if ( owner ) {
			bool playing = owner->spawnArgs.GetBool( "speaker_loop" );
			if ( !mp && !playing ) {
				const idSoundEmitter *emitter =
					soundSystem->EmitterForIndex( SOUNDWORLD_GAME, owner->GetSoundEmitter( ) );
				playing = emitter && emitter->CurrentlyPlaying( SND_CHANNEL_AMBIENT );
			}
			owner->spawnArgs.SetBool( "speaker_loop", !playing );
			if ( playing ) {
				owner->StopSound( SND_CHANNEL_AMBIENT, false );
			} else {
				owner->StartSoundShader( Noise( index, owner ), SND_CHANNEL_AMBIENT, SSF_LOOPING, false, NULL );
			}
			if ( owner == this ) {
				loopPlaying = !playing;
			}
		}
	} else if ( action == jkx::speakerAction_t::Global ) {
		if ( mp ) {
			ServerSendInstanceEvent( EVENT_GLOBAL, NULL, false, -1 );
			PlayGlobal( );
		} else {
			StartSoundShader( Noise( index, NULL ), SND_CHANNEL_ANY, SSF_GLOBAL, false, NULL );
		}
	} else {
		idEntity *owner = action == jkx::speakerAction_t::Actor ? activator : this;
		if ( owner ) {
			const s_channelType channel = mp && GetGameTitle( ) == jkx::GAME_JK2 ? SND_CHANNEL_VOICE : SND_CHANNEL_ANY;
			owner->StartSoundShader( Noise( index, owner ), channel, 0, mp, NULL );
		}
	}
	if ( !mp ) {
		const float wait = spawnArgs.GetFloat( "wait" );
		if ( wait < 0.0f ) {
			spawnArgs.SetBool( "use_disabled", true );
		} else {
			spawnArgs.SetInt( "speaker_ready", jkx::SpeakerDeadline( gameLocal.time, wait ) );
		}
	}
}
