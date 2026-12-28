// Copyright (C) 2026 JKX
#pragma once
#include "StudentColor.h"

namespace jkx {
// SP_worldspawn truncates distanceCull before and after the 70% scale.
// NPC_ParseParms applies that limit to both the default and a valid profile
// override. SET_VISRANGE is a later script decision and bypasses this cap.
constexpr float InitialVisrangeJK3( float range, int distanceCull ) {
	const int	limit	= static_cast<int>( static_cast<float>( distanceCull ) * 0.7f );
	const float initial = range >= 0.0f ? range : 1024.0f;
	return limit != 0 && initial > limit ? static_cast<float>( limit ) : initial;
}

// Raven NPC_SetMiscDefaultData sets these flags after NPC_DefaultScriptFlags.
// Apply once at spawn. A later SET_DONT_FLEE false must survive save/restore.
inline void ClassSetDontFleeJK3( idDict &args, bool playerTeam ) {
	if ( args.FindKey( "no_flee" ) ) {
		return;
	}
	const char *type = args.GetString( "npc_type" );
	// These two NPC types receive SCF_DONT_FLEE before the team dispatch.
	if ( !idStr::Icmp( type, "rax" ) || !idStr::Icmp( type, "cultist_destroyer" ) ) {
		args.SetBool( "no_flee", true );
		return;
	}
	const char *npcClass = args.GetString( "npc_class" );
	if ( playerTeam && !idStr::Icmp( npcClass, "seeker" ) ) {
		// The player's seeker returns from its own setup before G_ClassSetDontFlee.
		return;
	}
	const char *const classes[] = {
		"atst",			 "claw",		  "desann",		  "fish",  "flier2",	"galak",	   "glider",
		"rancor",		 "sand_creature", "interrogator", "jan",   "jedi",		"kyle",		   "lando",
		"lizard",		 "luke",		  "mark1",		  "mark2", "galakmech", "monmotha",	   "morgankatarn",
		"murjj",		 "probe",		  "reborn",		  "reelo", "remote",	"seeker",	   "sentry",
		"shadowtrooper", "swamp",		  "tavion",		  "alora", "bobafett",	"saber_droid", "assassin_droid",
		"player",		 "vehicle" };
	for ( const char *name : classes ) {
		if ( !idStr::Icmp( npcClass, name ) ) {
			args.SetBool( "no_flee", true );
			return;
		}
	}
	// Some converted profiles retain NPC_type without the corresponding
	// NPCAI_BOSS_CHARACTER, SUBBOSS_CHARACTER, ROSH or HEAL_ROSH flag.
	if ( args.GetBool( "boss_character" ) || args.GetBool( "subboss_character" ) || args.GetBool( "rosh_dark" ) ||
		 args.GetBool( "heal_rosh" ) || !idStr::Icmp( type, "yoda" ) || !idStr::Icmp( type, "tavion_scepter" ) ||
		 !idStr::Icmp( type, "alora_dual" ) || !idStr::Icmp( type, "alora" ) || !idStr::Icmp( type, "rosh_dark" ) ||
		 !idStr::Icmp( type, "dkothos" ) || !idStr::Icmp( type, "vkothos" ) ) {
		args.SetBool( "no_flee", true );
	}
}
} // namespace jkx
