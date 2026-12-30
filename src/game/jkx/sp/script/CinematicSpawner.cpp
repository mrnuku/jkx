// Copyright (C) 2026 JKX
#include "../../../Game_local.h"
#include "../../../WorldSpawn.h"
#include "../../jk3/ai/Cultist.h"
#include "../../ai/FullName.h"
#include "../../../../framework/GameDirPolicy.h"
#include "../../../Projectile.h"
#include "../../../vehicle/VehicleStatic.h"
#include "CinematicSpawner.h"
#include "../../common/script/BehaviorFields.h"
#include "../../script/Association.h"
#include "../../GameTitle.h"
#include "../../ai/NPC.h"
#include "../../movement/HullClearance.inl"
#include "../Spawn.h"
#include "../ai/Reinforcements.h"

const idEventDef EV_NPCSpawnAttempt( "<jkxNPCSpawnAttempt>", "s" );
const idEventDef EV_NPCBeginSpawn( "<jkxNPCBeginSpawn>", "sds" );

CLASS_DECLARATION( idTarget, jkxCinematicSpawner )
EVENT( EV_Activate, jkxCinematicSpawner::Event_Activate )
EVENT( EV_NPCSpawnAttempt, jkxCinematicSpawner::Event_SpawnAttempt )
EVENT( EV_NPCBeginSpawn, jkxCinematicSpawner::Event_BeginSpawn )
END_CLASS

static jkx::gameTitle_t SpawnTitle( const idDict &args, const idDict *definition );

void jkxCinematicSpawner::Spawn( ) {
	if ( !gameLocal.isMultiplayer && GetGameTitle( ) == jkx::GAME_JK2 ) {
		jkx::InitSpawnerFullName( spawnArgs );
	}
	// Draw once at spawner initialization, before blocked attempts or repeat uses.
	const char *prefix = spawnArgs.GetString( "cultist_prefix" );
	if ( *prefix && gameLocal.GameVariant( ) == jkx::gameVariant_t::JK3SP ) {
		const int style = gameLocal.random.RandomInt( 3 );
		const int flags = jkx::CultistFlags( style, gameLocal.random.RandomInt( 2 ) );
		spawnArgs.Set( "def_spawn_actor", va( "%s%s", prefix, jkx::CultistSaberProfile( flags, false ) ) );
		spawnArgs.SetInt( "source_spawnflags", flags );
	}
	// NPC_type belongs to the spawner. Repeated triggers, a blocked spawn
	// and saved retries must all retain the same skin, including on SHY actors.
	const char *actor = spawnArgs.GetString( "def_spawn_actor" );
	if ( !gameLocal.isMultiplayer && *actor ) {
		const idDict *definition = gameLocal.FindEntityDefDict( actor, false );
		const int	  variants	 = definition ? definition->GetInt( "spawn_variants" ) : 0;
		if ( variants > 0 ) {
			const jkx::gameTitle_t title   = SpawnTitle( spawnArgs, definition );
			const bool			   student = title == jkx::GAME_JK3 && definition->FindKey( "student_type_1" );
			const bool worker = title == jkx::GAME_JK2 && variants == 3 && definition->GetBool( "impworker_variants" );
			const int  choice = jkx::SpawnVariantSP(
				[ & ]( ) {
					// SP_NPC_ImpWorker takes a second draw only after rejecting
					// the first skin. Preserve the draw order for later spawners.
					const int draw = gameLocal.random.RandomInt( variants );
					if ( worker && draw ) {
						return gameLocal.random.RandomInt( 2 ) ? 1 : 2;
					}
					return draw;
				},
				[ & ]( int index ) {
					return student && strstr( definition->GetString( va( "student_type_%d", index ) ),
											  cvarSystem->GetCVarString( "g_char_model" ) ) != NULL;
				} );
			spawnArgs.SetInt( "spawn_choice", choice );
		}
	}
	spawned = false;
	if ( spawnArgs.GetBool( "combat_spawn" ) && TargetExcludedOnSkill( spawnArgs ) ) {
		spawnArgs.Delete( "source_targetname" );
		PostEventMS( &EV_Remove, 0 );
		return;
	}
	if ( gameLocal.GameVariant( ) == jkx::gameVariant_t::JK3SP &&
		 !idStr::Icmp( spawnArgs.GetString( "def_spawn_actor" ), "academy_boba_fett" ) ) {
		gameLocal.world->spawnArgs.SetBool( "bobaActive", true );
	}
	if ( spawnArgs.GetBool( "spawn_on_start" ) ) {
		// Both campaigns settle map NPCs before the player touches start triggers.
		// Queue behind entity creation but inside Q4's pre-frame event pass.
		// ParseAffect captures the receiver even for commands after a long wait.
		PostEventMS( &EV_Activate, 0, this );
	}
}

void jkxCinematicSpawner::Save( idSaveGame *savefile ) const {
	savefile->WriteBool( spawned );
}

void jkxCinematicSpawner::Restore( idRestoreGame *savefile ) {
	savefile->ReadBool( spawned );
}

bool jkx::ShySpawnVisible( const idVec3 &source ) {
	idPlayer *player = gameLocal.GetLocalPlayer( );
	if ( !player ) {
		return false;
	}
	const idVec3 waist = player->GetPhysics( )->GetOrigin( ) + idVec3( 0, 0, 24 );
	if ( jkx::ShySpawnTooClose( ( source - waist ).LengthSqr( ) ) ) {
		return true;
	}
	idVec3 eyes;
	idVec3 forward = player->viewAngles.ToForward( );
	jk2::ActorSightPose( *player, eyes, &forward, true );
	const idAngles direction = ( source - eyes ).ToAngles( );
	const idAngles facing	 = forward.ToAngles( );
	if ( !jkx::ShySpawnInView( idMath::AngleDelta( direction.yaw, facing.yaw ),
							   idMath::AngleDelta( direction.pitch, facing.pitch ) ) ) {
		return false;
	}
	// G_ClearLOS looks through up to three authored glass brushes.
	idEntity *ignore = player;
	for ( int i = 0; i <= 3; ++i ) {
		trace_t trace;
		gameLocal.TracePoint( player, trace, eyes, source, MASK_OPAQUE, ignore );
		if ( trace.fraction == 1.0f ) {
			return true;
		}
		ignore = gameLocal.GetTraceEntity( trace );
		if ( !ignore || !ignore->spawnArgs.GetBool( "breakable_glass" ) ) {
			break;
		}
		eyes = trace.endpos;
	}
	return false;
}

bool jkx::SafeSpawnBlockedJK3( const idEntity &spot, const idVec3 &source ) {
	idEntity *nearby[ MAX_GENTITIES ];
	const int count =
		gameLocal.EntitiesTouchingBounds( &spot, idBounds( source ).Expand( 64 ), MASK_ALL, nearby, MAX_GENTITIES );
	// Raven's query stopped after the first four candidates, before filtering.
	for ( int i = 0; i < Min( count, 4 ); ++i ) {
		const idEntity *other = nearby[ i ];
		if ( other == &spot ) {
			continue;
		}
		idVec3 point = other->GetPhysics( )->GetOrigin( );
		if ( other->IsType( idActor::Type ) ) {
			point.z += 24.0f;
		}
		if ( jkx::BlocksSafeSpawn( ( point - source ).LengthSqr( ), other->IsType( idAI::Type ), other->health ) ) {
			return true;
		}
	}
	return false;
}

static jkx::gameTitle_t SpawnTitle( const idDict &args, const idDict *definition ) {
	const char *title = args.GetString( "title", definition ? definition->GetString( "title" ) : "" );
	return jkx::EffectiveTitle( gameLocal.gameTitle, jkx::ParseGameTitle( title ) );
}

void jkxCinematicSpawner::Event_Activate( idEntity *activator ) {
	if ( spawned || !gameLocal.world || gameLocal.CampaignTitle( ) == jkx::TITLE_UNSET ) {
		return;
	}
	const float delay = spawnArgs.GetFloat( "delay" );
	const float wait  = spawnArgs.GetFloat( "wait" );
	if ( !( delay >= 0 && delay <= 600 && wait >= -600 && wait <= 600 ) ) {
		gameLocal.Warning( "JKX actor spawner '%s' has invalid timing", GetName( ) );
		return;
	}
	// NPC_Spawn replaces the spawner's nextthink. Each NPC already waiting
	// in NPC_Begin has its own retry deadline and must not be cancelled.
	CancelEvents( &EV_NPCSpawnAttempt );
	if ( !spawnArgs.GetBool( "spawn_on_start" ) && delay > 0 ) {
		const idDict *definition = gameLocal.FindEntityDefDict( spawnArgs.GetString( "def_spawn_actor" ), false );
		const jkx::gameVariant_t variant =
			jkx::GameVariant( SpawnTitle( spawnArgs, definition ), gameLocal.isMultiplayer );
		const int time = jkx::SpawnDelayTime( variant, delay );
		if ( time > 0 ) {
			PostEventMS( &EV_NPCSpawnAttempt, time, "" );
			return;
		}
	}
	Event_SpawnAttempt( "" );
}

void jkxCinematicSpawner::Event_SpawnAttempt( const char *selected ) {
	const idStr alias = spawnArgs.GetString( "spawn_actor_alias" );
	Event_BeginSpawn( selected, 0, alias.c_str( ) );
}

void jkxCinematicSpawner::FinishSpawn( bool finalUse ) {
	if ( finalUse ) {
		const char *target = spawnArgs.GetString( "source_spawn_target" );
		if ( *target ) {
			ActivateNamedTargets( target, GetName( ), this );
		}
	}
	// Retain the native event owner while any earlier actor is blocked.
	if ( spawned && !EventIsPosted( &EV_NPCBeginSpawn ) ) {
		PostEventMS( &EV_Remove, 0 );
	}
}

void jkxCinematicSpawner::Event_BeginSpawn( const char *selected, int reserved, const char *alias ) {
	if ( ( spawned && !reserved ) || !gameLocal.world || gameLocal.isMultiplayer ||
		 gameLocal.gameTitle == jkx::TITLE_UNSET ) {
		return;
	}
	const char *actorDef	= spawnArgs.GetString( "def_spawn_actor" );
	const char *callback	= spawnArgs.GetString( "spawn_function" );
	const bool	combatSpawn = spawnArgs.GetBool( "combat_spawn" );
	if ( actorDef[ 0 ] == '\0' ) {
		gameLocal.Warning( "JKX actor spawner '%s' lacks an actor definition", GetName( ) );
		return;
	}
	if ( spawnArgs.GetBool( "spawn_patrol" ) && ( !combatSpawn || callback[ 0 ] == '\0' ) ) {
		gameLocal.Warning( "JKX patrol spawner '%s' requires a combat actor callback", GetName( ) );
		return;
	}
	const function_t *function = NULL;
	const bool		  order	   = !idStr::Icmpn( callback, "bs_", 3 );
	if ( !order && callback[ 0 ] != '\0' ) {
		function = FindTargetScript( callback, *this );
		if ( function == NULL ) {
			return;
		}
	}
	idDict		  args;
	const idDict *definition = gameLocal.FindEntityDefDict( actorDef, false );
	const int	  variants	 = definition != NULL ? definition->GetInt( "spawn_variants" ) : 0;
	const jkx::gameTitle_t	 actorTitle = SpawnTitle( spawnArgs, definition );
	const jkx::gameVariant_t variant	= jkx::GameVariant( actorTitle, gameLocal.isMultiplayer );
	const bool				 authored	= spawnArgs.FindKey( "source_spawnflags" ) != NULL;
	const int  flags = authored ? spawnArgs.GetInt( "source_spawnflags" ) : spawnArgs.GetInt( "spawnflags" );
	const bool safe	 = jkx::SafeSpawn( variant, flags );
	const bool shy	 = jkx::ShySpawn( flags, spawnArgs.GetBool( "spawn_on_start" ) );
	// The spawner stays at Raven's origin. Only the native actor hull
	// uses a feet-relative origin, including occupancy and floor checks.
	idVec3 feet = GetPhysics( )->GetOrigin( );
	feet.z += spawnArgs.GetFloat( "actor_z_offset" );
	if ( !*selected && ( shy || safe ) ) {
		const idVec3 origin = feet + idVec3( 0, 0, 24 );
		if ( ( shy && jkx::ShySpawnVisible( origin ) ) || ( safe && jkx::SafeSpawnBlockedJK3( *this, origin ) ) ) {
			// Only SHY leaves a periodic think scheduled. An unsafe ordinary
			// Academy use declines without consuming the spawner.
			if ( shy ) {
				PostEventMS( &EV_NPCSpawnAttempt, 1000, "" );
			}
			return;
		}
	}
	if ( authored || flags ) {
		args.SetInt( "spawnflags", flags );
	}
	if ( safe ) {
		args.SetBool( "no_groups", true );
	}
	// The pending native event carries the selected model through save/load.
	// Retrying NPC_Begin must not re-roll the variant or repeat the initial delay.
	if ( *selected ) {
		args.Set( "classname", selected );
	} else if ( variants > 0 ) {
		const int choice = spawnArgs.GetInt( "spawn_choice" );
		if ( choice < 1 || choice > variants ) {
			gameLocal.Warning( "JKX actor spawner '%s' has invalid choice %d for '%s'", GetName( ), choice, actorDef );
			return;
		}
		args.Set( "classname", va( "%s_%d", actorDef, choice ) );
	} else {
		args.Set( "classname", actorDef );
	}
	const bool groupTitle = variants > 0 && definition->FindKey( "title" );
	if ( variants > 0 ) {
		// The numbered alias inherits its NPC profile, not the spawner group.
		// Preserve the group's title when the profile has no explicit override.
		definition = gameLocal.FindEntityDefDict( args.GetString( "classname" ), false );
		if ( !definition ) {
			gameLocal.Warning( "JKX actor spawner '%s' cannot resolve variant '%s'", GetName( ),
							   args.GetString( "classname" ) );
			return;
		}
	}
	if ( spawnArgs.FindKey( "title" ) || ( groupTitle && !definition->FindKey( "title" ) ) ) {
		args.Set( "title", jkx::GameTitleName( actorTitle ) );
	}
	if ( variant == jkx::gameVariant_t::JK2SP ) {
		jkx::CopySpawnerFullName( args, spawnArgs, definition );
	} else if ( variant == jkx::gameVariant_t::JK3SP ) {
		if ( const idKeyValue *bank = spawnArgs.FindKey( "cinematic_model_prefix" ) ) {
			args.Set( bank->GetKey( ), bank->GetValue( ) );
		}
	}
	for ( const jkx::campaignBehaviorField_t &slot : jkx::campaignBehaviorFields ) {
		for ( const char *key : { slot.original, slot.binding } ) {
			if ( const idKeyValue *entry = spawnArgs.FindKey( key ) ) {
				args.Set( key, entry->GetValue( ) );
			}
		}
	}
	// NPC_SetMiscDefaultData assigns BS_CINEMATIC to SFB_CINEMATIC
	// duelists too. Keep explicit BSET_SPAWN assignments authoritative.
	if ( !gameLocal.isMultiplayer && combatSpawn && ( flags & 32 ) ) {
		args.SetBool( "cinematic", true );
		args.Set( "behavior", "bs_cinematic" );
	}
	// New exports keep BSET_SPAWN independently of the initial order.
	// An explicit clear or replacement must not revive an old built-in.
	if ( order ) {
		args.Set( "behavior", callback );
	} else if ( !spawnArgs.FindKey( "spawn_function" ) && spawnArgs.FindKey( "behavior" ) ) {
		args.Set( "behavior", spawnArgs.GetString( "behavior" ) );
	}
	const char *const behaviorKeys[] = { "scriptName_SET_USESCRIPT",
										 "scriptName_SET_DELAYEDSCRIPT",
										 "delayed_function",
										 "actor_use_function",
										 "message",
										 "def_security_key",
										 "key_model",
										 "snd_key_pickup",
										 "paintarget",
										 "source_target3",
										 "opentarget",
										 "nodelay",
										 "radius" };
	for ( int i = 0; i < sizeof( behaviorKeys ) / sizeof( behaviorKeys[ 0 ] ); ++i ) {
		const idKeyValue *key = spawnArgs.FindKey( behaviorKeys[ i ] );
		if ( key ) {
			args.Set( behaviorKeys[ i ], key->GetValue( ) );
		}
	}
	// Both NPC_Spawn paths reserve closetarget for the last actor. An
	// unlimited spawner never exhausts its uses or replaces NPC_target.
	const int	count		= spawnArgs.GetInt( "spawn_count", "1" );
	const int	remaining	= reserved ? reserved : ( count ? count : 1 );
	const bool	last		= spawnArgs.GetBool( "spawn_on_start" ) || ( remaining != -1 && remaining <= 1 );
	const char *closeTarget = spawnArgs.GetString( "source_close_target" );
	const char *deathTarget = last && *closeTarget ? closeTarget : spawnArgs.GetString( "source_death_target" );
	if ( *deathTarget ) {
		args.Set( "source_death_target", deathTarget );
	}
	if ( combatSpawn ) {
		// Reusable spawners let the engine assign a unique name to each live sibling.
		if ( !spawnArgs.FindKey( "spawn_count" ) ) {
			args.Set( "name", va( "%s_actor", GetName( ) ) );
		}
		if ( spawnArgs.GetInt( "health" ) > 0 ) {
			args.SetInt( "health", spawnArgs.GetInt( "health" ) );
		}
		args.Set( "q3_source_entity", spawnArgs.GetString( "q3_source_entity" ) );
	}
	// Both games assign NPC_targetname to both actor names, even when
	// absent. Neither the spawner's targetname nor its script alias follows.
	args.Set( "source_script_targetname", alias );
	args.Set( "source_targetname", alias );
	// Each spawned actor owns its playback clock and ICARUS move task.
	for ( const idKeyValue *clip = spawnArgs.MatchPrefix( "roff_" ); clip;
		  clip					 = spawnArgs.MatchPrefix( "roff_", clip ) ) {
		args.Set( clip->GetKey( ), clip->GetValue( ) );
	}
	for ( int slot = 1; slot <= 16; ++slot ) {
		char key[ 24 ];
		idStr::snPrintf( key, sizeof( key ), "source_parm%d", slot );
		const idKeyValue *parameter = spawnArgs.FindKey( key );
		if ( parameter != NULL ) {
			args.Set( key, parameter->GetValue( ) );
		}
	}
	// NPC_Spawn_Go consumes a use before NPC_Begin checks the hull. The
	// reserved count preserves each actor's closetarget through saved retries.
	const bool finalUse = !reserved && last;
	if ( finalUse ) {
		spawned = true;
		// Retire the gate before registering the actor. A later free of this
		// event owner must not erase a replacement using the same alias.
		jkx::ReleaseScriptAlias( *this );
		spawnArgs.Delete( "scriptOriginalAlias" );
		spawnArgs.Delete( "source_script_targetname" );
		spawnArgs.Delete( "source_targetname" );
		// Academy's look-target lookup can also address NPC_targetname on
		// unspent spawners. Only the pending actors still own it now.
		spawnArgs.Delete( "spawn_actor_alias" );
	} else if ( !reserved && remaining > 1 ) {
		spawnArgs.SetInt( "spawn_count", remaining - 1 );
	}
	// Earlier cinematic exports lacked the NOTSOLID bit. Their presentation
	// spawners keep the original activation order until re-exported with flags.
	const bool checkBody = combatSpawn || authored || spawnArgs.FindKey( "spawnflags" );
	if ( checkBody && jkx::CheckSpawnBody( variant, flags, !idStr::Icmp( actorDef, "nullDriver" ) ) ) {
		idBounds bounds( idVec3( -16, -16, 0 ), idVec3( 16, 16, 64 ) );
		if ( definition != NULL ) {
			definition->GetVector( "mins", "-16 -16 0", bounds[ 0 ] );
			definition->GetVector( "maxs", "16 16 64", bounds[ 1 ] );
		}
		if ( jkx::SpawnOccupied( *this, bounds.Translate( feet ), this ) ) {
			const int retry = jkx::SpawnRetryTime( spawnArgs.GetFloat( "wait" ) );
			if ( retry >= 0 ) {
				PostEventMS( &EV_NPCBeginSpawn, retry, args.GetString( "classname" ), remaining, alias );
			}
			FinishSpawn( finalUse );
			if ( retry < 0 ) {
				const char *failure = spawnArgs.GetString( "source_target3" );
				if ( *failure ) {
					ActivateNamedTargets( failure, GetName( ), this );
				}
			}
			return;
		}
	}
	// NPC_Begin checks spawn occupancy before floor correction. An
	// obstructed hull alone does not retry or consume a second spawn.
	idVec3	 source;
	idBounds hull;
	if ( jkx::CheckSpawnFloor( combatSpawn, spawnArgs.GetBool( "check_spawn_floor" ), flags ) && definition &&
		 spawnArgs.GetVector( "source_origin", NULL, source ) && definition->GetVector( "mins", NULL, hull[ 0 ] ) &&
		 definition->GetVector( "maxs", NULL, hull[ 1 ] ) ) {
		const int mask = flags & 64 ? MASK_MONSTERSOLID & ~CONTENTS_BODY : MASK_MONSTERSOLID;
		jkx::CheckInSolid( *this, feet, source.z - feet.z, hull, mask, true );
	}
	args.SetVector( "origin", feet );
	args.SetFloat( "angle", spawnArgs.GetFloat( "angle" ) );
	idEntity *actor = NULL;
	if ( !gameLocal.SpawnEntityDef( args, &actor ) || actor == NULL || !actor->IsType( idAI::Type ) ) {
		gameLocal.Warning( "JKX actor spawner '%s' cannot spawn '%s'", GetName( ), actorDef );
		if ( actor != NULL ) {
			actor->PostEventMS( &EV_Remove, 0 );
		}
		FinishSpawn( false );
		return;
	}
	if ( flags & 64 ) {
		idPhysics *physics = actor->GetPhysics( );
		physics->SetContents( 0 );
		physics->SetClipMask( physics->GetClipMask( ) & ~CONTENTS_BODY );
	}
	if ( last && combatSpawn && spawnArgs.GetInt( "reinforcement_count" ) > 0 && !spawnArgs.FindKey( "spawn_count" ) &&
		 !function && !*alias && !( flags & ( 32 | 64 | 128 ) ) && actor->IsType( jkxNPC::Type ) ) {
		jkx::SpawnReinforcements( *this, *actor );
	}
	FinishSpawn( finalUse );
	if ( order && actor->IsType( jkxNPC::Type ) ) {
		static_cast<jkxNPC *>( actor )->ActivateBehaviorOrderSP( callback );
	} else if ( function != NULL ) {
		RunTargetScript( function, actor, callback, *this );
	}
}
