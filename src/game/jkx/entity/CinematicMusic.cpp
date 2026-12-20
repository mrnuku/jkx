#include "../../Game_local.h"
#include "../../Target.h"
#include "../sp/script/Score.h"
#include "CinematicMusic.h"
#include "MusicTarget.h"

CLASS_DECLARATION( idEntity, jkxCinematicMusic )
EVENT( EV_Activate, jkxCinematicMusic::Event_Activate )
END_CLASS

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
		jkxScore *score = gameLocal.isMultiplayer ? NULL : FindScore( );
		if ( score ) {
			const bool restart = !spawnArgs.FindKey( "music" ) &&
								 !idStr::Icmp( spawnArgs.GetString( "source_targetname" ), "restart_music02" );
			score->SetCinematicCue( shader, restart );
		} else if ( !gameLocal.isMultiplayer || gameLocal.isClient || gameLocal.isListenServer ) {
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
