// Copyright (C) 2026 JKX
#include "../../Game_local.h"
#include "../../Target.h"
#include "../sp/script/Score.h"
#include "CinematicMusic.h"
#include "MusicTarget.h"

CLASS_DECLARATION( idEntity, jkxCinematicMusic )
EVENT( EV_Activate, jkxCinematicMusic::Event_Activate )
END_CLASS

static void PlayArenaMusic( const idSoundShader &sound ) {
	if ( !gameLocal.isClient && !gameLocal.isListenServer ) {
		return;
	}
	// CS_MUSIC belongs to the whole map, including duel instances whose
	// listeners cannot hear the instance-zero world entity. The generated
	// shader owns the intro and loop on a single local game-world channel.
	soundSystem->PlayShaderDirectly( SOUNDWORLD_GAME, sound.GetName( ), SND_CHANNEL_AMBIENT );
	if ( cvarSystem->GetCVarBool( "d_predictionLog" ) ) {
		gameLocal.Printf( "JKX_LEVEL_MUSIC shader=%s\n", sound.GetName( ) );
	}
}

void jkxCinematicMusic::StartLevelMusic( ) {
	if ( !gameLocal.world ) {
		return;
	}
	idDict &world = gameLocal.world->spawnArgs;
	// A target may already have selected a replacement at startup. Never
	// overwrite it with the original level track on a late notification.
	if ( !jkx::ArenaLevelMusic( gameLocal.GameVariant( ), world.FindKey( "target_music" ) != NULL ) ) {
		return;
	}
	const char *shader = world.GetString( "snd_level_music" );
	if ( !*shader ) {
		return;
	}
	const idSoundShader *sound = declManager->FindSound( shader, false );
	if ( !sound ) {
		gameLocal.Warning( "JKX level music has no sound shader '%s'", shader );
		return;
	}
	// The dedicated server also needs the baseline for repeated uses.
	world.Set( "target_music", world.GetString( "music", shader ) );
	world.Set( "target_music_shader", sound->GetName( ) );
	PlayArenaMusic( *sound );
}

void jkxCinematicMusic::ResumeLevelMusic( ) {
	// Restarting another tournament arena stops the host's game sound
	// world but keeps worldspawn and its current music selection alive.
	if ( !gameLocal.world || !gameLocal.isListenServer || !jkx::ArenaLevelMusic( gameLocal.GameVariant( ), false ) ) {
		return;
	}
	const char			*shader = gameLocal.world->spawnArgs.GetString( "target_music_shader" );
	const idSoundShader *sound	= *shader ? declManager->FindSound( shader, false ) : NULL;
	if ( sound ) {
		PlayArenaMusic( *sound );
	}
}

void jkxCinematicMusic::Spawn( ) {
	if ( !gameLocal.isMultiplayer && TargetExcludedOnSkill( spawnArgs ) ) {
		PostEventMS( &EV_Remove, 0 );
		return;
	}
	if ( jkx::MusicTarget( jkx::GameVariant( GetGameTitle( ), gameLocal.isMultiplayer ) ) &&
		 !spawnArgs.FindKey( "music" ) && !*spawnArgs.GetString( "s_shader" ) ) {
		gameLocal.Error( "target_play_music without a music key at %s", GetPhysics( )->GetOrigin( ).ToString( ) );
	}
}

void jkxCinematicMusic::Event_Activate( idEntity * ) {
	if ( gameLocal.isClient || !gameLocal.world || IsUseInactive( ) ||
		 !jkx::MusicTarget( jkx::GameVariant( GetGameTitle( ), gameLocal.isMultiplayer ) ) ) {
		return;
	}
	const idStr callback = spawnArgs.GetString( "function" );
	if ( !callback.IsEmpty( ) ) {
		idEntityPtr<idEntity> self( this );
		const function_t	 *function = FindTargetScript( callback, *this );
		if ( function ) {
			RunTargetScript( function, this, callback, *this );
		}
		if ( !self.GetEntity( ) ) {
			return;
		}
	}
	if ( SelectMusic( ) && gameLocal.isMultiplayer ) {
		ServerSendEvent( EVENT_MUSIC, NULL, false, -1 );
	}
}

bool jkxCinematicMusic::SelectMusic( ) {
	const jkx::gameVariant_t variant = jkx::GameVariant( GetGameTitle( ), gameLocal.isMultiplayer );
	const char				*shader	 = spawnArgs.GetString( "s_shader" );
	const char				*music	 = spawnArgs.GetString( "music", shader );
	idDict					&world	 = gameLocal.world->spawnArgs;
	if ( !jkx::ChangeTargetMusic( variant, !idStr::Cmp( world.GetString( "target_music" ), music ) ) ) {
		return false;
	}
	// A dynamic set names an entire score profile. Keep older converted
	// Kejim restart targets working with their original cue-only binding.
	bool selected = false;
	if ( !gameLocal.isMultiplayer && spawnArgs.GetBool( "music_dynamic" ) ) {
		idStr profile = variant == jkx::gameVariant_t::JK3SP ? "music_jk3_" : "music_";
		profile += spawnArgs.GetString( "music_profile", music );
		selected = jkxScore::StartProfile( profile ) != NULL;
		if ( selected ) {
			gameLocal.world->StopSound( SND_CHANNEL_AMBIENT, false );
		}
	}
	if ( !selected ) {
		const idSoundShader *sound = *shader ? declManager->FindSound( shader, false ) : NULL;
		if ( !sound ) {
			gameLocal.Warning( "JKX cinematic music target '%s' has no sound shader '%s'", GetName( ), shader );
			return false;
		}
		const bool literal = spawnArgs.FindKey( "music" ) != NULL;
		jkxScore  *score   = gameLocal.isMultiplayer ? NULL : literal ? jkxScore::EnsureController( ) : FindScore( );
		if ( !gameLocal.isMultiplayer && literal && !score ) {
			return false;
		}
		if ( score ) {
			const bool restart = !spawnArgs.FindKey( "music" ) &&
								 !idStr::Icmp( spawnArgs.GetString( "source_targetname" ), "restart_music02" );
			score->SetCinematicCue( shader, restart, literal );
		} else if ( gameLocal.isMultiplayer ) {
			PlayArenaMusic( *sound );
		} else {
			// A single world channel replaces the previous target even when
			// the activating entity goes away. The shader owns leadin + loop.
			gameLocal.world->StartSoundShader( sound, SND_CHANNEL_AMBIENT,
											   SSF_GLOBAL | SSF_MUSIC | SSF_NO_OCCLUSION | SSF_NO_RANDOMSTART, false,
											   NULL );
		}
	}
	world.Set( "target_music", music );
	if ( gameLocal.isMultiplayer ) {
		world.SetInt( "target_music_source", gameLocal.GetSpawnId( this ) );
		world.Set( "target_music_shader", shader );
	}
	return true;
}

bool jkxCinematicMusic::ClientReceiveEvent( int event, int time, const idBitMsg &msg ) {
	if ( event != EVENT_MUSIC ) {
		return idEntity::ClientReceiveEvent( event, time, msg );
	}
	if ( gameLocal.world && gameLocal.isMultiplayer ) {
		SelectMusic( );
	}
	return true;
}

void jkxCinematicMusic::WriteInitialState( const idMessageSender &sender ) {
	if ( !gameLocal.world || !gameLocal.isMultiplayer || gameLocal.gameTitle != jkx::GAME_JK3 ) {
		return;
	}
	idEntityPtr<idEntity> source;
	source.SetSpawnId( gameLocal.world->spawnArgs.GetInt( "target_music_source" ) );
	if ( !source.GetEntity( ) || !source->IsType( jkxCinematicMusic::Type ) ) {
		return;
	}
	// The native reliable entity-event path has no saved-event list.
	// Send only the current configstring equivalent to joining clients.
	byte	 buffer[ 32 ];
	idBitMsg msg;
	msg.Init( buffer, sizeof( buffer ) );
	msg.BeginWriting( );
	msg.WriteByte( GAME_RELIABLE_MESSAGE_EVENT );
	msg.WriteBits( source.GetSpawnId( ), 32 );
	msg.WriteByte( EVENT_MUSIC );
	msg.WriteLong( gameLocal.time );
	msg.WriteBits( 0, idMath::BitsForInteger( MAX_EVENT_PARAM_SIZE ) );
	sender.Send( msg );
}
