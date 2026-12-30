// Copyright (C) 2026 JKX
#include "../../../Game_local.h"
#include "../../../Target.h"
#include "../../../Trigger.h"
#include "../../../ai/AI_Manager.h"
#include "../../../WorldSpawn.h"
#include "../../weapon/WeaponFire.h"
#include "../../ai/NPCLoadout.h"
#include "../../GameTitle.h"
#include "../../ai/NPC.h"
#include "../../ai/Squad.h"
#include "../Spawn.h"
#include "Reinforcements.h"
#include "EncounterRole.h"
#include "EncounterChoices.h"

namespace jkx {
idCVar d_encounterStats( "d_encounterStats", "0", CVAR_GAME | CVAR_BOOL | CVAR_CHEAT,
						 "report SP encounter capacity, group occupancy, navigation and NPC Think time each frame" );
static idCVar density( "jkx_enemyDensity", "1", CVAR_GAME | CVAR_INTEGER | CVAR_ARCHIVE | CVAR_NOCHEAT,
					   "SP enemy density requested for eligible encounters", 1, 4 );

#include "ReinforcementSite.inl"
#include "EncounterRoster.inl"

static int ReinforcementReserve( ) {
	// Leave room for every pending finite wave plus transient combat entities.
	int reserve = 128;
	for ( idEntity *ent = gameLocal.spawnedEntities.Next( ); ent; ent = ent->spawnNode.Next( ) ) {
		if ( ent->IsType( jkxCinematicSpawner::Type ) ) {
			reserve += idMath::ClampInt( 1, ENTITYNUM_MAX_NORMAL, ent->spawnArgs.GetInt( "spawn_count", "1" ) );
		}
	}
	return reserve;
}

static bool ReinforcementCapacity( ) {
	int reserve = ReinforcementReserve( );
	for ( int i = gameLocal.firstFreeIndex; i < ENTITYNUM_MAX_NORMAL; ++i ) {
		if ( !gameLocal.entities[ i ] && --reserve < 0 ) {
			return true;
		}
	}
	return false;
}

void ReportEncounterFrame( double npcThinkMs ) {
	int entities = 0, npcs = 0, extras = 0, blocked = 0, stalled = 0;
	for ( idEntity *ent = gameLocal.spawnedEntities.Next( ); ent; ent = ent->spawnNode.Next( ) ) {
		++entities;
		if ( ent->health <= 0 || !ent->IsType( jkxNPC::Type ) ) {
			continue;
		}
		const jkxNPC &actor = *static_cast<jkxNPC *>( ent );
		++npcs;
		extras += actor.spawnArgs.GetBool( "reinforcement_extra" );
		blocked += actor.move.fl.blocked;
		// Native BlockedFailSafe has started recovery after a lack of progress.
		stalled += actor.move.stallStage > 0;
	}
	int freeSlots = 0;
	for ( int i = Max( MAX_CLIENTS, gameLocal.firstFreeIndex ); i < ENTITYNUM_MAX_NORMAL; ++i ) {
		freeSlots += gameLocal.entities[ i ] == NULL;
	}
	int groups, largest;
	jk2::CurrentSquadStats( groups, largest );
	gameLocal.Printf( "JKX encounter frame=%d time=%d entities=%d free=%d reserve=%d npcs=%d extras=%d "
					  "groups=%d largest=%d blocked=%d stalled=%d npc_ms=%.3f\n",
					  gameLocal.framenum, gameLocal.time, entities, freeSlots, ReinforcementReserve( ), npcs, extras,
					  groups, largest, blocked, stalled, npcThinkMs );
}

static bool ReinforcementProfile( const jkxNPC &actor ) {
	const gameVariant_t variant = GameVariant( actor.GetGameTitle( ), gameLocal.isMultiplayer );
	if ( ( variant != gameVariant_t::JK2SP && variant != gameVariant_t::JK3SP ) || actor.health <= 0 ||
		 actor.IsHidden( ) || actor.team != AITEAM_STROGG || ActorSideSP( actor ) != AITEAM_STROGG ||
		 EnemySideSP( actor ) != AITEAM_MARINE || actor.spawnArgs.GetBool( "boss" ) ||
		 actor.spawnArgs.GetBool( "subboss" ) || actor.spawnArgs.GetBool( "cinematic" ) ||
		 actor.spawnArgs.GetBool( "reinforcement_extra" ) || actor.spawnArgs.FindKey( "def_security_key" ) ||
		 actor.spawnArgs.FindKey( "message" ) || ( actor.spawnArgs.GetInt( "spawnflags" ) & ( 32 | 64 | 128 ) ) ) {
		return false;
	}
	const bool	academy = variant == gameVariant_t::JK3SP;
	const char *name	= actor.GetEntityDefName( );
	// The pair wrapper chooses one of two concrete stormtrooper declarations before spawning.
	if ( !idStr::Icmp( name, academy ? "academy_storm_pair_1" : "outcast_storm_pair_1" ) ||
		 !idStr::Icmp( name, academy ? "academy_storm_pair_2" : "outcast_storm_pair_2" ) ) {
		return true;
	}
	return EncounterRole( name, academy ) != encounterRole_t::Protected;
}

void SpawnReinforcements( idEntity &source, idEntity &original ) {
	const int level = gameLocal.world ? gameLocal.world->spawnArgs.GetInt( "encounter_density", "1" ) : 1;
	const int count = source.spawnArgs.GetInt( "reinforcement_count" );
	if ( gameLocal.isMultiplayer || level <= 1 || count < 1 || count > 3 || !original.IsType( jkxNPC::Type ) ||
		 TargetExcludedOnSkill( source.spawnArgs ) || source.spawnArgs.GetBool( "reinforcement_consumed" ) ) {
		return;
	}
	jkxNPC &actor = *static_cast<jkxNPC *>( &original );
	if ( !ReinforcementProfile( actor ) ) {
		return;
	}
	// Commit before invoking any nested spawn events. A rejected slot stays empty for this wave.
	source.spawnArgs.SetBool( "reinforcement_consumed", true );
	int spawned = 0;
	for ( int i = 1; i <= count; ++i ) {
		const int minimum = source.spawnArgs.GetInt( va( "reinforcement_%d_density", i ) );
		idVec3	  feet;
		if ( minimum < 2 || minimum > level ||
			 !source.spawnArgs.GetVector( va( "reinforcement_%d_origin", i ), NULL, feet ) ) {
			continue;
		}
		const char *reason = ReinforcementCapacity( ) ? ReinforcementSite( source, actor, feet ) : "capacity";
		if ( reason ) {
			if ( LogEnabled( d_ai, 2 ) ) {
				gameLocal.Printf( "JKX encounter site %s at %s rejected %s from %s\n", source.GetName( ),
								  feet.ToString( ), reason, actor.GetPhysics( )->GetOrigin( ).ToString( ) );
			}
			continue;
		}
		// Inherit equipment from the resolved declaration only. ICARUS identities,
		// progression callbacks, keys and activation targets belong to the original.
		idDict args;
		ChooseReinforcement( source, actor, i, feet, args );
		args.Set( "title", GameTitleName( actor.GetGameTitle( ) ) );
		args.SetVector( "origin", feet );
		args.SetFloat( "angle", source.spawnArgs.GetFloat( "angle" ) );
		args.SetBool( "reinforcement_extra", true );
		if ( actor.spawnArgs.GetBool( "no_groups" ) ) {
			args.SetBool( "no_groups", true );
		}
		idEntity *extra = NULL;
		if ( gameLocal.SpawnEntityDef( args, &extra ) && extra ) {
			++spawned;
			if ( LogEnabled( d_ai, 2 ) ) {
				gameLocal.Printf( "JKX reinforcement source=%s slot=%d actor=%s profile=%s weapon=%s armor=%d\n",
								  source.GetName( ), i, extra->GetName( ), extra->GetEntityDefName( ),
								  extra->spawnArgs.GetString( "weapon_attack" ),
								  extra->spawnArgs.GetInt( "npc_shield" ) );
			}
		}
	}
	if ( LogEnabled( d_ai, 2 ) ) {
		gameLocal.Printf( "JKX encounter %s profile %s density %d slots %d spawned %d\n", source.GetName( ),
						  actor.GetEntityDefName( ), level, count, spawned );
	}
}
}
