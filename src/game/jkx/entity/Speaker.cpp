// Copyright (C) 2026 JKX
#include "../../Game_local.h"
#include "Speaker.h"
#include "SpeakerPolicy.h"
#include "../ai/NPC.h"
#include "../OutcastRandom.h"

CLASS_DECLARATION( idEntity, jkxSpeaker )
EVENT( EV_Activate, jkxSpeaker::Event_Activate )
END_CLASS

bool jkxSpeaker::Broadcast( ) const {
	return jkx::SpeakerBroadcast( spawnArgs.GetInt( "spawnflags" ), useSet );
}

bool jkxSpeaker::PermanentSet( ) const {
	return gameLocal.isMultiplayer && useSet;
}

void jkxSpeaker::Spawn( ) {
	if ( GetGameTitle( ) == jkx::TITLE_UNSET ) {
		return;
	}
	InitLocalSet( );
	if ( useSet ) {
		if ( !gameLocal.isMultiplayer || gameLocal.isClient || gameLocal.isListenServer ) {
			BecomeActive( TH_THINK );
		}
		return;
	}
	if ( gameLocal.isMultiplayer ) {
		// CG_Speaker owns the repeat draw. A listen host must not spend
		// authoritative random numbers just because it has a local mixer.
		setRandom.SetSeed( gameLocal.GetSpawnId( this ) );
		refSound.diversity = 0.0f;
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
	if ( useSet ) {
		savefile->WriteInt( setTime );
		savefile->WriteInt( setRandom.GetSeed( ) );
	}
}

void jkxSpeaker::Restore( idRestoreGame *savefile ) {
	// Native sound emitters resume with the sound world. Do not replay
	// an already started loop or draw a new repeat deadline here.
	savefile->ReadBool( loopPlaying );
	InitLocalSet( );
	if ( useSet ) {
		int seed;
		savefile->ReadInt( setTime );
		savefile->ReadInt( seed );
		setRandom.SetSeed( seed );
	}
}

const idSoundShader *jkxSpeaker::Noise( int index, const idEntity *actor ) const {
	const char *voice	  = spawnArgs.GetString( "speaker_voice" );
	const bool	academyMP = gameLocal.isMultiplayer && GetGameTitle( ) == jkx::GAME_JK3;
	const bool	player	  = *voice && actor && actor->IsType( idPlayer::Type );
	const bool	duelBank  = !idStr::Cmpn( voice, "snd_duel_", 9 );
	const bool	npcOnly	  = !idStr::Cmpn( voice, "npc_snd_", 8 );
	if ( *voice && academyMP && actor && actor->entityNumber >= MAX_CLIENTS && actor->IsType( jkxNPC::Type ) ) {
		if ( !jkx::NPCVoiceBankJK3( gameLocal.gameType == GAME_DUEL, duelBank,
									!idStr::Cmpn( voice, "snd_team_", 9 ) ) ) {
			return NULL;
		}
		// Preserve the player keys in existing maps. NPC banks use the
		// original tokens, including the health threshold on pain sounds.
		const char *key = npcOnly ? voice + 4 : duelBank ? va( "snd_%s", voice + 9 ) : voice;

		struct alias_t {
			const char *player;
			const char *npc;
		};

		static const alias_t aliases[] = { { "snd_jump", "snd_jump1" },			{ "snd_falling", "snd_falling1" },
										   { "snd_land", "snd_land1" },			{ "snd_pain_small", "snd_pain25" },
										   { "snd_pain_medium", "snd_pain50" }, { "snd_pain_large", "snd_pain75" },
										   { "snd_pain_huge", "snd_pain100" } };
		for ( const alias_t &alias : aliases ) {
			if ( !idStr::Cmp( key, alias.player ) ) {
				key = alias.npc;
				break;
			}
		}
		const char *sample = actor->spawnArgs.GetString( key );
		return *sample ? declManager->FindSound( sample, false ) : NULL;
	}
	if ( npcOnly ) {
		return NULL;
	}
	if ( *voice && academyMP && !jkx::SpeakerVoiceClientJK3( actor ? actor->entityNumber : -1, MAX_CLIENTS, player ) ) {
		return NULL;
	}
	if ( duelBank || !idStr::Cmpn( voice, "snd_team_", 9 ) ) {
		if ( !jkx::SpeakerVoiceBank( academyMP, player, duelBank, gameLocal.gameType == GAME_DUEL,
									 gameLocal.IsTeamGame( ) ) ) {
			return NULL;
		}
		// A roster change can leave optional keys from the previous model
		// in spawnArgs. Resolve against the active voice directory instead.
		idStr sample = actor->spawnArgs.GetString( "snd_death" );
		if ( sample.Last( '/' ) <= 0 || !voice[ 9 ] ) {
			return NULL;
		}
		sample.StripFilename( );
		sample.AppendPath( voice + 9 );
		return declManager->FindSound( sample, false );
	}
	if ( *voice && actor && gameLocal.isMultiplayer && GetGameTitle( ) == jkx::GAME_JK2 ) {
		// Outcast CG_CustomSound falls back to slot zero for a non-client.
		// Keep the activating entity itself as the sound emitter.
		actor = gameLocal.entities[ jkx::SpeakerVoiceClientJK2( actor->entityNumber, MAX_CLIENTS ) ];
		if ( !actor || !actor->IsType( idPlayer::Type ) ) {
			return NULL;
		}
	}
	const char *sample = voice[ 0 ] && actor
							 ? actor->spawnArgs.GetString( voice )
							 : spawnArgs.GetString( index > 0 ? va( "snd_noise%d", index ) : "snd_noise" );
	return sample[ 0 ] ? declManager->FindSound( sample, false ) : NULL;
}

void jkxSpeaker::InitLocalSet( ) {
	useSet = spawnArgs.GetBool( "speaker_set" ) && ( !gameLocal.isMultiplayer || GetGameTitle( ) == jkx::GAME_JK3 );
	if ( !useSet ) {
		return;
	}
	localSet.radius		 = spawnArgs.GetInt( "set_radius", "250" );
	localSet.timeStart	 = idMath::ClampInt( 0, 600, spawnArgs.GetInt( "set_wait_min", "10" ) );
	localSet.timeEnd	 = idMath::ClampInt( 0, 600, spawnArgs.GetInt( "set_wait_max", "25" ) );
	localSet.volumeStart = idMath::ClampInt( 0, 255, spawnArgs.GetInt( "set_volume_min", "255" ) );
	localSet.volumeEnd	 = idMath::ClampInt( 0, 255, spawnArgs.GetInt( "set_volume_max", "255" ) );
	localSet.count		 = jkx::LocalSetCount( spawnArgs.GetInt( "set_count" ) );
	// Each slot is already a single sample. Neither shader diversity nor
	// ambient timing should advance the authoritative gameplay stream.
	refSound.diversity = 0.0f;
	setRandom.SetSeed( gameLocal.GetSpawnId( this ) );
}

namespace {
struct ambientDraw_t {
	idRandom &random;

	int operator( )( int low, int high ) {
		return low + jk2::RandomInteger( random, high - low + 1 );
	}
};
}

bool jkxSpeaker::StartLocalSample( const char *key, s_channelType channel, int flags, int volume ) {
	const char *name = spawnArgs.GetString( key );
	if ( !*name || volume <= 0 ) {
		return false;
	}
	const idSoundShader *sample = declManager->FindSound( name, false );
	if ( !sample ) {
		return false;
	}
	if ( gameLocal.isMultiplayer ) {
		flags |= SSF_MP_AMBIENT;
	}
	SetSoundVolume( volume / 255.0f );
	const bool started = StartSoundShader( sample, channel, flags, false, NULL );
	SetSoundVolume( 0.0f );
	return started;
}

void jkxSpeaker::PresentLocalSet( ) {
	idPlayer *listener = gameLocal.GetLocalPlayer( );
	// CG_Speaker's permanent-entity cull follows the snapshot player.
	// S_AddLocalSet measures the sound from the rendered camera instead.
	if ( gameLocal.isMultiplayer && listener && listener->spectating &&
		 listener->spectator != listener->entityNumber ) {
		const int slot	 = listener->spectator;
		idEntity *follow = slot >= 0 && slot < MAX_CLIENTS ? gameLocal.entities[ slot ] : NULL;
		listener		 = follow && follow->IsType( idPlayer::Type ) && !follow->fl.networkStale &&
								   follow->GetInstance( ) == listener->GetInstance( )
							   ? static_cast<idPlayer *>( follow )
							   : NULL;
	}
	const renderView_t *view	 = listener ? listener->GetRenderView( ) : NULL;
	if ( !view || ( gameLocal.isMultiplayer
						? listener->GetInstance( ) != GetInstance( ) ||
							  !jkx::PermanentSpeakerInRange(
								  ( listener->GetPhysics( )->GetOrigin( ) - GetPhysics( )->GetOrigin( ) ).LengthSqr( ) )
						: !gameLocal.InPlayerPVS( this ) ) ) {
		if ( loopPlaying ) {
			StopSound( SND_CHANNEL_AMBIENT, false );
			loopPlaying = false;
		}
		return;
	}
	const float distance = ( view->vieworg - GetPhysics( )->GetOrigin( ) ).Length( );
	// Academy MP passes the current client time on every call and ignores
	// the result. Campaign speakers keep setTime across evaluations.
	ambientDraw_t				 draw  = { setRandom };
	const jkx::localSoundFrame_t frame = jkx::PlayLocalSet( localSet, distance, gameLocal.time,
															gameLocal.isMultiplayer ? gameLocal.time : setTime, draw );
	setTime							   = frame.lastTime;
	idSoundEmitter *emitter			   = soundSystem->EmitterForIndex( SOUNDWORLD_GAME, GetSoundEmitter( ) );
	if ( loopPlaying && ( !emitter || !emitter->CurrentlyPlaying( SND_CHANNEL_AMBIENT ) ) ) {
		loopPlaying = false;
	}
	if ( frame.loopVolume == 0 ) {
		if ( loopPlaying ) {
			StopSound( SND_CHANNEL_AMBIENT, false );
			loopPlaying = false;
		}
	} else if ( !loopPlaying ) {
		loopPlaying = StartLocalSample( "snd_set_loop", SND_CHANNEL_AMBIENT, SSF_LOOPING, frame.loopVolume );
	} else if ( loopVolume != frame.loopVolume ) {
		if ( emitter ) {
			soundShaderParms_t parms = { };
			parms.volume			 = frame.loopVolume / 255.0f;
			emitter->ModifySound( SND_CHANNEL_AMBIENT, &parms );
		}
	}
	loopVolume = frame.loopVolume;
	if ( frame.wave >= 0 ) {
		StartLocalSample( va( "snd_set%d", frame.wave + 1 ), SND_CHANNEL_ITEM, 0, frame.waveVolume );
	}
}

void jkxSpeaker::PresentSpeaker( ) {
	if ( !gameLocal.isNewFrame || ( gameLocal.isMultiplayer && !gameLocal.isClient && !gameLocal.isListenServer ) ) {
		return;
	}
	if ( useSet ) {
		PresentLocalSet( );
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
	idRandom &randomSource = gameLocal.isMultiplayer ? setRandom : gameLocal.random;
	spawnArgs.SetInt( "speaker_repeat", jkx::SpeakerRepeatTime( gameLocal.time, spawnArgs.GetFloat( "wait" ), random,
																randomSource.CRandomFloat( ) ) );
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
	if ( useSet || spawnArgs.GetBool( "speaker_loop" ) ) {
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
	if ( useSet || gameLocal.isClient || GetGameTitle( ) == jkx::TITLE_UNSET || IsUseInactive( ) ||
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
				owner->StartSoundShader( Noise( index, owner == this ? NULL : owner ), SND_CHANNEL_AMBIENT, SSF_LOOPING,
										 false, NULL );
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
