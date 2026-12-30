// Copyright (C) 2026 JKX
#pragma once

#include "Q3Map.h"
#include "../../game/jkx/common/script/BehaviorFields.h"

namespace q3converter {

// Exact converted definitions only. The same trooper controller also drives
// named characters and officers. Reuse this check for replacement pools.
enum class encounterRole_t {
	Protected,
	Infantry,
	Swamp,
	Snow,
	Saboteur
};

inline encounterRole_t EncounterRole( const char *definition, bool academy ) {
	if ( !academy && !idStr::Icmp( definition, "stormtrooper" ) ) {
		return encounterRole_t::Infantry;
	}
	const char *prefix = academy ? "academy_" : "outcast_";
	if ( idStr::Icmpn( definition, prefix, 8 ) ) {
		return encounterRole_t::Protected;
	}
	const char *profile = definition + 8;
	if ( !idStr::Icmp( profile, "storm_pair" ) || !idStr::Icmp( profile, "stormtrooper" ) ||
		 !idStr::Icmp( profile, "stormtrooper2" ) ) {
		return encounterRole_t::Infantry;
	}
	if ( !idStr::Icmp( profile, "swamptrooper" ) || !idStr::Icmp( profile, "swamptrooper2" ) ) {
		return encounterRole_t::Swamp;
	}
	if ( academy && !idStr::Icmp( profile, "snowtrooper" ) ) {
		return encounterRole_t::Snow;
	}
	if ( academy && ( !idStr::Icmp( profile, "saboteur" ) || !idStr::Icmp( profile, "saboteurcommando" ) ) ) {
		return encounterRole_t::Saboteur;
	}
	return encounterRole_t::Protected;
}

inline encounterDecision_t EncounterDecision( const mapSettings_t &settings, const mapScriptRunner_t &actor ) {
	const bool spawner = actor.actorSpawnDef[ 0 ] != '\0';
	if ( settings.multiplayerArena || ( !settings.academyScene && !settings.jk2Campaign ) || actor.sourceEntity <= 0 ||
		 !settings.entities || !settings.entities->Entity( actor.sourceEntity ) ) {
		return ENCOUNTER_UNSUPPORTED;
	}
	const entityView_t &source = *settings.entities;
	const int			index  = actor.sourceEntity;
	// Both SP b_local.h files reserve 32 for cinematic ownership and
	// 64/128 for actors allowed to ignore ordinary spawn collision.
	if ( actor.actorCinematic || ( actor.actorSpawnFlags & 32 ) || ( spawner && !actor.actorSpawnCombat ) ) {
		return ENCOUNTER_CINEMATIC;
	}
	if ( ( actor.actorSpawnFlags & ( 64 | 128 ) ) || actor.actorHandProps || actor.randomCultist ||
		 source.Find( index, "playerTeam" ) || source.Find( index, "boss" ) || source.Find( index, "subboss" ) ) {
		return ENCOUNTER_UNSUPPORTED;
	}
	if ( actor.campaignCarrier || actor.securityKey || actor.keyMessage[ 0 ] ||
		 actor.actorKind == MAP_ACTOR_BASE_SECURITY_OFFICER || source.Find( index, "message" ) ) {
		return ENCOUNTER_CARRIER;
	}
	if ( spawner ? EncounterRole( actor.actorSpawnDef, settings.academyScene ) == encounterRole_t::Protected
				 : settings.academyScene || actor.actorKind != MAP_ACTOR_STORMTROOPER ) {
		return ENCOUNTER_PROTECTED;
	}
	if ( actor.actorCount < 0 || actor.actorCount > 1 ) {
		return ENCOUNTER_REPEAT;
	}
	if ( actor.relayTarget[ 0 ] || actor.actorOpenTarget[ 0 ] || actor.actorRemoveTarget[ 0 ] ||
		 source.Find( index, "target" ) || source.Find( index, "closetarget" ) || source.Find( index, "target2" ) ||
		 source.Find( index, "target3" ) || source.Find( index, "opentarget" ) ) {
		return ENCOUNTER_OBJECTIVE;
	}
	// A spawner's incoming targetname activates a wave. A direct actor's
	// targetname identifies the actor itself to ICARUS.
	if ( ( !spawner && actor.targetName[ 0 ] ) || actor.scriptTargetName[ 0 ] || actor.actorSpawnPatrol ||
		 actor.actorSpawnRemovalAlias || actor.actorBehaviors.Num( ) || actor.namedRoffs.Num( ) ||
		 actor.sourceScript[ 0 ] || actor.actorSpawnCallback || actor.actorSpawnFunction[ 0 ] ||
		 actor.actorAngerFunction[ 0 ] || actor.actorMindTrickFunction[ 0 ] || actor.actorDeathFunction[ 0 ] ||
		 actor.actorAttackFunction[ 0 ] || actor.actorVictoryFunction[ 0 ] || actor.actorUseFunction[ 0 ] ||
		 actor.actorPainFunction[ 0 ] || actor.actorAwakeScript[ 0 ] || actor.actorLostEnemyScript[ 0 ] ||
		 source.Find( index, "script_targetname" ) || source.Find( index, "NPC_targetname" ) ||
		 source.Find( index, "NPC_target" ) || source.Find( index, "behavior" ) ) {
		return ENCOUNTER_SCRIPT;
	}
	for ( const jkx::campaignBehaviorField_t &slot : jkx::campaignBehaviorFields ) {
		if ( source.Find( index, slot.SpawnKey( ) ) ) {
			return ENCOUNTER_SCRIPT;
		}
	}
	return ENCOUNTER_ELIGIBLE;
}

}
