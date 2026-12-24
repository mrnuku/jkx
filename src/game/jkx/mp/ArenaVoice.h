#pragma once

#include "../GameVariant.h"

namespace jkx {
// Academy indexes bg_customSiegeSoundNames in all team games. Never accept
// arbitrary actor sound names, even if a modified client bypasses the command.
inline constexpr const char *const academyVoice[] = {
	"att_attack",	"att_primary",	 "att_second",	  "def_guns",	 "def_position", "def_primary",
	"def_second",	"reply_coming",	 "reply_go",	  "reply_no",	 "reply_stay",	 "reply_yes",
	"req_assist",	"req_demo",		 "req_hvy",		  "req_medic",	 "req_sup",		 "req_tech",
	"spot_air",		"spot_defenses", "spot_emplaced", "spot_sniper", "spot_troops",	 "tac_cover",
	"tac_fallback", "tac_follow",	 "tac_hold",	  "tac_split",	 "tac_together" };

// Keep the SDK's small snd_voc_* indices intact. An arena request uses the
// existing VCHAT long and never sends client-supplied shader or chat text.
enum voiceRoute_t {
	VOICE_SAY,
	VOICE_TEAM,
	VOICE_TELL,
	VOICE_TAUNT,
	VOICE_COMMAND,
	VOICE_ATTACKER
};

constexpr int voiceBase = 1 << 16;

constexpr int VoiceIndexMP( voiceRoute_t route, int cue, int target = 0, bool voiceOnly = false ) {
	return voiceBase | cue | ( int( route ) << 6 ) | ( voiceOnly ? 512 : 0 ) | ( target << 10 );
}

constexpr voiceRoute_t VoiceRouteMP( int index ) {
	return voiceRoute_t( ( index >> 6 ) & 7 );
}

constexpr int VoiceTargetMP( int index ) {
	return ( index >> 10 ) & 63;
}

constexpr bool ValidVoiceMP( gameVariant_t variant, int index, int clients ) {
	if ( index < voiceBase || index >= 2 * voiceBase ) {
		return false;
	}
	if ( variant == gameVariant_t::JK3MP ) {
		return index >= VoiceIndexMP( VOICE_COMMAND, 0 ) && index <= VoiceIndexMP( VOICE_COMMAND, 28 );
	}
	if ( variant != gameVariant_t::JK2MP ) {
		return false;
	}
	if ( index == VoiceIndexMP( VOICE_TAUNT, 0 ) ) {
		return true;
	}
	if ( VoiceRouteMP( index ) == VOICE_ATTACKER ) {
		return index >= VoiceIndexMP( VOICE_ATTACKER, 0 ) && index <= VoiceIndexMP( VOICE_ATTACKER, 33 );
	}
	return VoiceRouteMP( index ) <= VOICE_TELL && ( index & 63 ) < 34 &&
		   ( VoiceRouteMP( index ) == VOICE_TELL ? VoiceTargetMP( index ) < clients : VoiceTargetMP( index ) == 0 );
}

// Outcast promotes team requests to global chat outside team modes. Academy
// instead restricts the command itself, then plays its world sound to everyone.
constexpr bool VoiceRecipientMP( voiceRoute_t route, bool teamGame, bool sameTeam, bool tournament, bool spectator,
								 bool target, bool self, bool botSender ) {
	if ( route == VOICE_COMMAND ) {
		return teamGame && !spectator;
	}
	if ( tournament ) {
		return false;
	}
	if ( route == VOICE_TELL ) {
		return target || ( self && !botSender );
	}
	return route == VOICE_SAY || ( route == VOICE_TEAM && ( !teamGame || sameTeam ) );
}
}
