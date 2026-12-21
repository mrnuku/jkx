#pragma once

#include "Q3Map.h"

namespace q3converter {
// bg_customSiegeSoundNames is also used in Team FFA and CTF.
inline constexpr const char *const teamSpeakerKeys[] = {
	"snd_team_att_attack",	  "snd_team_att_primary", "snd_team_att_second",  "snd_team_def_guns",
	"snd_team_def_position",  "snd_team_def_primary", "snd_team_def_second",  "snd_team_reply_coming",
	"snd_team_reply_go",	  "snd_team_reply_no",	  "snd_team_reply_stay",  "snd_team_reply_yes",
	"snd_team_req_assist",	  "snd_team_req_demo",	  "snd_team_req_hvy",	  "snd_team_req_medic",
	"snd_team_req_sup",		  "snd_team_req_tech",	  "snd_team_spot_air",	  "snd_team_spot_defenses",
	"snd_team_spot_emplaced", "snd_team_spot_sniper", "snd_team_spot_troops", "snd_team_tac_cover",
	"snd_team_tac_fallback",  "snd_team_tac_follow",  "snd_team_tac_hold",	  "snd_team_tac_split",
	"snd_team_tac_together" };

inline const char *TeamSpeakerToken( int index ) {
	if ( index < 0 || index >= int( sizeof( teamSpeakerKeys ) / sizeof( teamSpeakerKeys[ 0 ] ) ) ) {
		return NULL;
	}
	return teamSpeakerKeys[ index ] + ( sizeof( "snd_team_" ) - 1 );
}

// CG_CustomSound compares the entire token in Outcast. Raven's Academy
// COM_StripExtension stops at the first dot before the case-sensitive lookup.
inline const char *SpeakerVoice( const char *noise, bool academy ) {
	if ( !noise || noise[ 0 ] != '*' ) {
		return NULL;
	}

	struct binding_t {
		const char *token;
		const char *key;
	};

	static const binding_t voices[] = {
		{ "death1", "snd_death1" },		{ "death2", "snd_death2" },		{ "death3", "snd_death3" },
		{ "jump1", "snd_jump" },		{ "pain25", "snd_pain_small" }, { "pain50", "snd_pain_medium" },
		{ "pain75", "snd_pain_large" }, { "pain100", "snd_pain_huge" }, { "falling1", "snd_falling" },
		{ "choke1", "snd_choke1" },		{ "choke2", "snd_choke2" },		{ "choke3", "snd_choke3" },
		{ "gasp", "snd_gasp" },			{ "land1", "snd_land" },		{ "taunt", "snd_taunt" } };
	const size_t available = strcspn( noise + 1, "." );
	if ( !academy && strcmp( noise + 1 + available, ".wav" ) ) {
		return NULL;
	}
	for ( const binding_t &voice : voices ) {
		if ( available == strlen( voice.token ) && !memcmp( noise + 1, voice.token, available ) ) {
			return voice.key;
		}
	}
	if ( !academy ) {
		return NULL;
	}
	// CG_LoadClientInfo registers these banks by game type. The same
	// converted map can host several modes, so leave that gate to playback.
	static const char *const duelKeys[] = {
		"snd_duel_anger1",	 "snd_duel_anger2",	  "snd_duel_anger3", "snd_duel_victory1", "snd_duel_victory2",
		"snd_duel_victory3", "snd_duel_taunt1",	  "snd_duel_taunt2", "snd_duel_taunt3",	  "snd_duel_deflect1",
		"snd_duel_deflect2", "snd_duel_deflect3", "snd_duel_gloat1", "snd_duel_gloat2",	  "snd_duel_gloat3" };
	for ( const char *key : duelKeys ) {
		const char *token = key + ( sizeof( "snd_duel_" ) - 1 );
		if ( available == strlen( token ) && !memcmp( noise + 1, token, available ) ) {
			return key;
		}
	}
	for ( int i = 0; const char *token = TeamSpeakerToken( i ); ++i ) {
		if ( available == strlen( token ) && !memcmp( noise + 1, token, available ) ) {
			return teamSpeakerKeys[ i ];
		}
	}
	return NULL;
}

// Academy Use_Target_Speaker runs BSET_USE before CG_CustomSound can
// reject an alias. Preserve the activator and loop flags even when there
// is no matching client bank. An empty voice key never names a sample.
inline bool BindSpeakerVoice( const char *noise, bool academy, int entity, mapVolumeCue_t &cue ) {
	if ( !noise || noise[ 0 ] != '*' ) {
		return false;
	}
	const char *voice = SpeakerVoice( noise, academy );
	if ( !voice && !academy ) {
		return false;
	}
	cue.sourceEntity = entity;
	cue.key			 = "speaker_voice";
	idStr::Copynz( cue.shader, voice ? voice : "", sizeof( cue.shader ) );
	return true;
}
}
