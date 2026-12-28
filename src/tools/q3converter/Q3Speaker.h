// Copyright (C) 2026 JKX
#pragma once

#include "Q3Map.h"

namespace q3converter {
// CG_CustomSound searches by table index. The earlier basic choke slots
// win over the duplicate combat entries, even if a recording is absent.
struct arenaVoiceSet_t {
	const char *field;
	const char *keys[ 38 ];
};

inline constexpr arenaVoiceSet_t arenaVoiceSets[] = {
	{ "snd",
	  { "snd_death1", "snd_death2", "snd_death3", "snd_jump1", "snd_pain25", "snd_pain50", "snd_pain75", "snd_pain100",
		"snd_falling1", "snd_choke1", "snd_choke2", "snd_choke3", "snd_gasp", "snd_land1", "snd_taunt" } },
	{ "sndcombat",
	  { "snd_anger1", "snd_anger2", "snd_anger3", "snd_victory1", "snd_victory2", "snd_victory3", "snd_confuse1",
		"snd_confuse2", "snd_confuse3", "snd_pushed1", "snd_pushed2", "snd_pushed3", "snd_ffwarn", "snd_ffturn" } },
	{ "sndextra", { "snd_chase1",	  "snd_chase2",		 "snd_chase3",		"snd_cover1",	   "snd_cover2",
					"snd_cover3",	  "snd_cover4",		 "snd_cover5",		"snd_detected1",   "snd_detected2",
					"snd_detected3",  "snd_detected4",	 "snd_detected5",	"snd_lost1",	   "snd_outflank1",
					"snd_outflank2",  "snd_escaping1",	 "snd_escaping2",	"snd_escaping3",   "snd_giveup1",
					"snd_giveup2",	  "snd_giveup3",	 "snd_giveup4",		"snd_look1",	   "snd_look2",
					"snd_sight1",	  "snd_sight2",		 "snd_sight3",		"snd_sound1",	   "snd_sound2",
					"snd_sound3",	  "snd_suspicious1", "snd_suspicious2", "snd_suspicious3", "snd_suspicious4",
					"snd_suspicious5" } },
	{ "sndjedi", { "snd_combat1", "snd_combat2", "snd_combat3", "snd_jdetected1", "snd_jdetected2", "snd_jdetected3",
				   "snd_taunt1",  "snd_taunt2",	 "snd_taunt3",	"snd_jchase1",	  "snd_jchase2",	"snd_jchase3",
				   "snd_jlost1",  "snd_jlost2",	 "snd_jlost3",	"snd_deflect1",	  "snd_deflect2",	"snd_deflect3",
				   "snd_gloat1",  "snd_gloat2",	 "snd_gloat3",	"snd_pushfail" } } };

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
	if ( !voice && academy ) {
		const size_t length = strcspn( noise + 1, "." );
		for ( const arenaVoiceSet_t &bank : arenaVoiceSets ) {
			for ( const char *key : bank.keys ) {
				if ( !key ) {
					break;
				}
				if ( length == strlen( key + 4 ) && !memcmp( noise + 1, key + 4, length ) ) {
					idStr::snPrintf( cue.shader, sizeof( cue.shader ), "npc_%s", key );
					return true;
				}
			}
		}
	}
	return true;
}
}
