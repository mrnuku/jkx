// Copyright (C) 2026 JKX
#include "../../../Game_local.h"
#include "Score.h"
#include "ScoreTiming.h"
#include "../../common/gamesys/MusicTokens.h"
#include "../../entity/CinematicMusic.h"
#include "../../entity/MusicTarget.h"
#include "../../ai/AlertEvents.h"
#include "../../../ai/AI_Manager.h"
#include "../../ai/CeilingTurret.h"
#include "../../ai/PortableSentry.h"
#include "../../ai/Jedi.h"
#include "../../weapon/WeaponFire.h"
#include "../../weapon/SaberBlade.h"
#include "ScoreThreat.h"


/*
	JK2 score behavior reference: Raven Jedi Outcast 85f58467344d3ccbc6e2501a9af573ff4488a898,
	code/game/g_main.cpp and code/client/snd_music.cpp. Uses the native game sound world.
*/
const char *const SCORE_NAME = "music_controller";
const int		  SCORE_POLL = 100;


const char *const SCORE_STATES[] = { "start",	 "explore", "action",		"transition", "silence",
									 "override", "death",	"dead_silence", "boss" };

jkxScore *FindScore( ) {
	idEntity *entity = gameLocal.FindEntity( SCORE_NAME );
	return entity != NULL && entity->IsType( jkxScore::GetClassType( ) ) ? static_cast<jkxScore *>( entity ) : NULL;
}

static idStr MapScoreName( const idDict &world ) {
	idStr map = world.GetString( "score_map" );
	if ( map.IsEmpty( ) ) {
		map = gameLocal.GetMapName( );
		map.StripPath( );
		map.StripFileExtension( );
		map.StripLeading( "campaign_" );
	}
	return map;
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
	const jkx::targetMusicTracks_t tracks = jkx::ParseTargetMusic( music );
	const idStr shader = world.GetString( "snd_level_music" );
	const idStr prefix = gameLocal.CampaignTitle( ) == jkx::GAME_JK3 ? "music_jk3_" : "music_";
	world.Set( "target_music", music );

	// Music_DynamicDataAvailable uses the server level name for an empty
	// music string. This is how both Yavin maps select their dynamic score.
	if ( !tracks.intro[ 0 ] && shader.IsEmpty( ) ) {
		jkxScore::StartProfile( prefix + MapScoreName( world ) );
		return;
	}

	// A literal file takes precedence over the map's dynamic set. For an
	// authored dynamic label the converter also supplies an explore loop
	// for levels without a complete transition profile.
	if ( world.GetBool( "music_dynamic" ) ) {
		idStr profile = world.GetString( "music_profile", tracks.intro );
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

static bool SameMusicFile( const char *a, const char *b ) {
	idStr first	 = a;
	idStr second = b;
	first.BackSlashesToSlashes( );
	second.BackSlashesToSlashes( );
	return !first.DefaultFileExtension( ".mp3" ).Icmp( second.DefaultFileExtension( ".mp3" ) );
}

static bool MatchesScoreBinding( const idDict &binding, const jkx::targetMusicTracks_t &requested ) {
	const jkx::targetMusicTracks_t tracks = jkx::ParseTargetMusic( binding.GetString( "music" ) );
	// Dynamic sets use the label, not a literal loop. An empty intro asks
	// Music_DynamicDataAvailable for the server's map name.
	if ( binding.GetBool( "music_dynamic" ) || !requested.intro[ 0 ] || !tracks.intro[ 0 ] ) {
		return !idStr::Icmp( tracks.intro, requested.intro );
	}
	return SameMusicFile( tracks.intro, requested.intro ) &&
		   SameMusicFile( jkx::MusicLoopTrack( tracks ), jkx::MusicLoopTrack( requested ) );
}

void jkxScore::PlayMusic_f( const idCmdArgs &args ) {
	if ( gameLocal.isMultiplayer || !gameLocal.world || !gameLocal.GetLocalPlayer( ) ||
		 gameLocal.CampaignTitle( ) == jkx::TITLE_UNSET ) {
		return;
	}
	// Both ClientCommand implementations send argv(1) as one CS_MUSIC
	// value. A lead-in and loop therefore belong in one quoted argument.
	const idStr music = args.Argv( 1 );
	idDict	   &world = gameLocal.world->spawnArgs;
	if ( !jkx::ChangeTargetMusic( gameLocal.GameVariant( ), !music.Cmp( world.GetString( "target_music" ) ) ) ) {
		return;
	}

	// Reuse the converter's exact intro/loop binding. Never activate the
	// target here: its use script belongs to the entity, not CS_MUSIC.
	const jkx::targetMusicTracks_t requested = jkx::ParseTargetMusic( music );
	const idDict *binding = NULL;
	if ( MatchesScoreBinding( world, requested ) ) {
		binding = &world;
	} else if ( requested.intro[ 0 ] ) {
		for ( idEntity *entity = gameLocal.spawnedEntities.Next( ); entity; entity = entity->spawnNode.Next( ) ) {
			if ( entity->IsType( jkxCinematicMusic::Type ) && MatchesScoreBinding( entity->spawnArgs, requested ) ) {
				binding = &entity->spawnArgs;
				break;
			}
		}
	}
	const idStr shader = binding ? binding->GetString( binding == &world ? "snd_level_music" : "s_shader" ) : "";
	if ( jkx::TryScoreProfile( !shader.IsEmpty( ), binding && binding->GetBool( "music_dynamic" ) ) ) {
		const idStr prefix = gameLocal.CampaignTitle( ) == jkx::GAME_JK3 ? "music_jk3_" : "music_";
		idStr		name   = binding ? binding->GetString( "music_profile", requested.intro ) : requested.intro;
		if ( name.IsEmpty( ) ) {
			name = MapScoreName( world );
		}
		name.StripPath( );
		const idStr	  profile = prefix + name;
		// Outcast's music_ prefix also matches Academy's music_jk3_ namespace.
		const bool local = gameLocal.CampaignTitle( ) == jkx::GAME_JK3 || idStr::Icmpn( name, "jk3_", 4 );
		const idDict *data = local ? gameLocal.FindEntityDefDict( profile, false ) : NULL;
		if ( data && *data->GetString( "explore" ) && StartProfile( profile ) ) {
			world.Set( "target_music", music );
			return;
		}
	}
	if ( shader.IsEmpty( ) || !declManager->FindSound( shader, false ) ) {
		gameLocal.Warning( "No converted campaign music binding for '%s'", music.c_str( ) );
		return;
	}
	if ( jkxScore *score = EnsureController( ) ) {
		score->SetCinematicCue( shader, false, true );
		world.Set( "target_music", music );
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
	if ( emitter != NULL && !stopTimes[ channel ] && emitter->CurrentlyPlaying( Channel( channel ) ) ) {
		emitter->FadeSound( Channel( channel ), DB_SILENCE, MS2SEC( jkx::SCORE_CROSSFADE_MS ) );
		stopTimes[ channel ] = gameLocal.time + jkx::SCORE_CROSSFADE_MS;
	}
}

bool jkxScore::Play( const char *name, int duration, int offset, bool fullVolume ) {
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
	if ( emitter != NULL && !fullVolume ) {
		emitter->FadeSound( Channel( channel ), DB_SILENCE, 0.0f );
		emitter->FadeSound( Channel( channel ), 0.0f, MS2SEC( jkx::SCORE_CROSSFADE_MS ) );
	}
	spawnArgs.Set( "music_playing", name );
	if ( cvarSystem->GetCVarBool( "developer" ) ) {
		gameLocal.Printf( "JKX_MUSIC_CUE %s length=%d offset=%d gain=%.3f\n", name, length, offset,
						  shader->GetParms( )->volume );
	}
	return true;
}

bool jkxScore::PlayLoop( const char *cue, int duration, int offset, scoreState_t nextState ) {
	if ( !Play( cue, duration, offset, jkx::ScoreStartsFull( state, nextState ) ) ) {
		return false;
	}
	state		  = nextState;
	phaseStart	  = gameLocal.time;
	phaseDuration = duration;
	phaseOffset	  = offset;
	return true;
}

static bool MusicSightSP( const idPlayer &player, idEntity &target, const idVec3 &spot ) {
	// G_ClearLOS permits three breakable glass obstructions.
	idVec3			start  = player.GetEyePosition( );
	const idEntity *ignore = &player;
	for ( int pane = 0; pane <= 3; ++pane ) {
		trace_t trace;
		gameLocal.TracePoint( &player, trace, start, spot, MASK_OPAQUE, ignore );
		if ( trace.fraction == 1 || gameLocal.GetTraceEntity( trace ) == &target ) {
			return true;
		}
		ignore = gameLocal.GetTraceEntity( trace );
		if ( !ignore || !ignore->spawnArgs.GetBool( "breakable_glass" ) ) {
			break;
		}
		start = trace.endpos;
	}
	return false;
}

bool jkxScore::HostileThreat( const idPlayer &player ) const {
	const idVec3   center = jkx::OutcastActorOrigin( player );
	const idBounds region = idBounds( center ).Expand( 2048.f );
	const int	   now	  = gameLocal.time;
	for ( idEntity *entity = gameLocal.spawnedEntities.Next( ); entity; entity = entity->spawnNode.Next( ) ) {
		if ( entity->health <= 0 || entity->IsHidden( ) ||
			 !region.IntersectsBounds( entity->GetPhysics( )->GetAbsBounds( ) ) ) {
			continue;
		}
		const idEntity *enemy;
		int				entTeam;
		bool			busy;
		bool			confused	  = false;
		bool			inactiveSaber = false;
		int				lastShotTime  = 0;
		idActor		   *actor		  = NULL;
		if ( entity->IsType( jkxNPC::Type ) ) {
			jkxNPC			   &npc	   = *static_cast<jkxNPC *>( entity );
			const jkx::weapon_t weapon = jkxWeaponFire::Equipped( npc );
			if ( weapon == jkx::weapon_t::WP_NONE ||
				 !idStr::Icmp( npc.spawnArgs.GetString( "behavior" ), "bs_cinematic" ) ) {
				continue;
			}
			actor		 = &npc;
			enemy		 = npc.GetEnemy( );
			entTeam		 = npc.team;
			confused	 = npc.spawnArgs.GetInt( "mind_trick_until" ) >= now;
			lastShotTime = npc.lastAttackTime;
			if ( weapon == jkx::weapon_t::WP_SABER && npc.IsType( jkxJedi::Type ) ) {
				busy		  = static_cast<jkxJedi &>( npc ).WeaponBusy( );
				inactiveSaber = !npc.spawnArgs.GetBool( "saber_active", "1" );
			} else {
				const char *attack = npc.spawnArgs.GetString( "weapon_attack", jkxWeaponFire::AttackName( weapon ) );
				busy			   = *attack && npc.spawnArgs.GetInt( va( "weapon_next_%s", attack ) ) > now;
			}
		} else if ( entity->IsType( jkxCeilingTurret::Type ) ) {
			const jkxCeilingTurret &gun = *static_cast<jkxCeilingTurret *>( entity );
			enemy						= gun.CurrentEnemy( );
			entTeam						= gun.ProtectedTeam( );
			busy						= gun.AttackDebounceTime( ) > now;
			lastShotTime				= gun.spawnArgs.GetInt( "lastShotTime" );
		} else if ( entity->IsType( jkxPortableSentry::Type ) ) {
			const jkxPortableSentry &gun = *static_cast<jkxPortableSentry *>( entity );
			enemy						 = gun.CurrentEnemy( );
			entTeam		 = gun.Owner( ) ? gun.Owner( )->team : gun.spawnArgs.GetInt( "turret_protected_team", "-1" );
			busy		 = gun.AttackDebounceTime( ) > now;
			lastShotTime = gun.spawnArgs.GetInt( "lastShotTime" );
		} else {
			continue;
		}
		const bool attacksAlly =
			enemy && enemy->IsType( idActor::Type ) && static_cast<const idActor *>( enemy )->team == player.team;
		if ( !jkx::MusicBattleSP( entTeam == player.team, entTeam < 0 || entTeam == AITEAM_NEUTRAL, attacksAlly,
								  enemy == &player, confused, busy, inactiveSaber ) ||
			 !gameLocal.InPlayerPVS( entity ) ) {
			continue;
		}
		const idVec3 origin			  = actor ? jkx::OutcastActorOrigin( *actor ) : entity->GetPhysics( )->GetOrigin( );
		const jkx::musicRange_t range = jkx::MusicRangeSP( lastShotTime, now, int( ( origin - center ).LengthSqr( ) ) );
		if ( range == jkx::musicRange_t::Battle ||
			 ( range == jkx::musicRange_t::Trace &&
			   ( MusicSightSP( player, *entity, origin ) ||
				 ( actor && MusicSightSP( player, *entity, jk2::ActorHeadSpot( *actor ) ) ) ) ) ) {
			return true;
		}
	}
	// The separate danger count (low health and visible corpses) never
	// selects a cue in either shipped game. Only a dangerous alert can.
	return jkx::DangerMusicJK2( player );
}

int jkxScore::PassedExit( const idDict &profile, const char *track ) const {
	if ( phaseDuration <= 0 ) {
		return -1;
	}
	const int elapsed	   = gameLocal.time - phaseStart + phaseOffset;
	const int count		   = idMath::ClampInt( 0, 512, profile.GetInt( va( "%s_exits", track ) ) );
	int		  selected	   = -1;
	int		  selectedTime = -1;
	for ( int index = 0; index < count; ++index ) {
		const int marker = profile.GetInt( va( "%s_exit%d", track, index ), "-1" );
		if ( marker < phaseDuration && jkx::PreferScoreExit( elapsed, marker, selectedTime ) ) {
			selectedTime = marker;
			selected	 = index;
		}
	}
	return selected;
}

int jkxScore::ActionEntry( const idDict &profile ) {
	// Music_GetRandomEntryTime indexes a map by marker name. ExportScoreMap
	// emits up to sixteen named entries in file order, not necessarily key order.
	idStaticList<const idKeyValue *, 16> entries;
	const idKeyValue					*entry = NULL;
	while ( entries.Num( ) < entries.Max( ) && ( entry = profile.MatchPrefix( "action_entry_marker", entry ) ) ) {
		int index = 0;
		while ( index < entries.Num( ) && entries[ index ]->GetKey( ).Icmp( entry->GetKey( ) ) < 0 ) {
			++index;
		}
		entries.Insert( entry, index );
	}
	if ( !entries.Num( ) ) {
		return 0;
	}
	// Keep the mixer's draws independent of combat and preserve the previous
	// choice across saves. Avoid an immediate repeat without rerolling.
	idRandom  random( spawnArgs.FindKey( "score_seed" ) ? spawnArgs.GetInt( "score_seed" ) : gameLocal.time );
	const int calls = spawnArgs.GetInt( "score_draws" ) + 1;
	const int draw	= ( random.RandomInt( ) + calls ) % entries.Num( );
	const int index = jkx::ScoreEntryIndex( entries.Num( ), draw, spawnArgs.GetInt( "score_previous", "-1" ) );
	spawnArgs.SetInt( "score_seed", random.GetSeed( ) );
	spawnArgs.SetInt( "score_draws", calls );
	spawnArgs.SetInt( "score_previous", index );
	return profile.GetInt( entries[ index ]->GetKey( ) );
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
	if ( state == SCORE_DEAD_SILENCE || state == SCORE_DEATH ) {
		return;
	}
	if ( state == SCORE_BOSS && overrideCue.IsEmpty( ) &&
		 !jkx::BossMusicCanYield( request == "death", request == "silence" ) ) {
		return;
	}
	if ( request == "death" ) {
		const char *death = profile.GetString( "death" );
		if ( *death && Play( death, 0, 0, jkx::ScoreStartsFull( state, SCORE_DEATH ) ) ) {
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
			const int offset = state == SCORE_SILENCE ? 0 : ActionEntry( profile );
			PlayLoop( profile.GetString( "action" ), profile.GetInt( "action_ms" ), offset, SCORE_ACTION );
		}
		return;
	}
	if ( state == SCORE_TRANSITION ) {
		return;
	}
	if ( state == SCORE_ACTION || ( state == SCORE_EXPLORE && request == "silence" ) ) {
		const char *track  = SCORE_STATES[ state ];
		const int	marker = PassedExit( profile, track );
		if ( marker >= 0 ) {
			const idStr cue = profile.GetString( va( "%s_cue%d", track, marker ) );
			if ( Play( cue, 0, 0 ) ) {
				// Action uses the same transition for silence and exploration.
				// Only the latter should seek into the destination track.
				destination = request == "silence" ? "" : profile.GetString( va( "%s_entry%d", track, marker ) );
				entryOffset = destination.IsEmpty( ) ? 0 : profile.GetInt( va( "%s_offset%d", track, marker ) );
				finishTime	= gameLocal.time + profile.GetInt( va( "%s_cue_ms%d", track, marker ) );
				state		= SCORE_TRANSITION;
			}
		}
		return;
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

void jkxScore::UpdateScoreTail( const idDict &profile ) {
	// Check the request before the tail, so combat can still interrupt a
	// pending transition. Death leaves the outgoing channel to fade alone.
	if ( state == SCORE_DEATH || state == SCORE_TRANSITION ) {
		if ( jkx::ScoreTail( finishTime - gameLocal.time ) ) {
			if ( state == SCORE_DEATH || destination.IsEmpty( ) ) {
				FadeCurrent( );
				state = state == SCORE_DEATH ? SCORE_DEAD_SILENCE : SCORE_SILENCE;
			} else {
				PlayLoop( destination, profile.GetInt( "explore_ms" ), entryOffset, SCORE_EXPLORE );
			}
		}
		return;
	}
	if ( state != SCORE_EXPLORE && state != SCORE_ACTION && state != SCORE_BOSS ) {
		return;
	}
	if ( phaseDuration > 0 && gameLocal.time > phaseStart &&
		 jkx::ScoreTail( phaseDuration - phaseOffset - ( gameLocal.time - phaseStart ) ) ) {
		// Native looping alone would join the last sample to the first.
		// Start a second voice from zero and let the previous tail play out.
		PlayLoop( profile.GetString( SCORE_STATES[ state ] ), phaseDuration, 0, state );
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
	nextCheck = gameLocal.time + SCORE_POLL;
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
		UpdateScoreTail( *profile );
		Publish( );
	}
}
