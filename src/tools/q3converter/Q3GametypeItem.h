// Copyright (C) 2026 JKX
#pragma once

#include "Q3Entities.h"

namespace q3converter {
// SP_gametype_item reads the entity's teamfilter but never uses it. Only
// the enclosing sub-BSP can override the team. Raven disabled misc_bsp in
// the release, so ordinary arena imports have an empty level filter.
inline const char *GametypeItem( const entityView_t &entities, int index, const char *levelTeamFilter ) {
	char				  token[ 1024 ]; // G_ParseSpawnVars MAX_TOKEN_CHARS
	const entityString_t *target = entities.Find( index, "targetname" );
	if ( !target || !target->length || !entities.CopyString( *target, token, sizeof( token ) ) ) {
		return NULL;
	}
	const bool red	= !idStr::Icmp( levelTeamFilter, "red" );
	const bool blue = !idStr::Icmp( levelTeamFilter, "blue" );
	if ( red || blue ) {
		if ( !strstr( token, "flag" ) ) {
			return NULL;
		}
		return red ? "team_CTF_redflag" : "team_CTF_blueflag";
	}
	// Target names use case-sensitive substring tests, red before blue.
	if ( strstr( token, "red_flag" ) ) {
		return "team_CTF_redflag";
	}
	return strstr( token, "blue_flag" ) ? "team_CTF_blueflag" : NULL;
}

// G_SpawnGEntityFromSpawnVars filters before dispatch. Of the JKX modes,
// only CTF keeps either flag in FinishSpawningItem.
inline bool GametypeItemCTF( const entityView_t &entities, int index ) {
	char token[ 1024 ];
	// Release G_CallSpawn compares classnames exactly. OpenJK's later
	// spawncmp accepts mixed case for non-item spawn functions.
	const entityString_t *type = entities.Find( index, "classname" );
	if ( !type || !entities.CopyString( *type, token, sizeof( token ) ) || strcmp( token, "gametype_item" ) ) {
		return false;
	}
	const entityString_t *notTeam = entities.Find( index, "notteam" );
	const entityString_t *notTA	  = entities.Find( index, "notta" );
	if ( ( notTeam && ( !entities.CopyString( *notTeam, token, sizeof( token ) ) || atoi( token ) ) ) ||
		 ( notTA && ( !entities.CopyString( *notTA, token, sizeof( token ) ) || atoi( token ) ) ) ) {
		return false;
	}
	const entityString_t *mode = entities.Find( index, "gametype" );
	return !mode || ( entities.CopyString( *mode, token, sizeof( token ) ) && strstr( token, "ctf" ) );
}
}
