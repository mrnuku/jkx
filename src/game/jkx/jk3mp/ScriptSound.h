// Copyright (C) 2026 JKX
#pragma once

namespace jkx {
enum class scriptSoundJK3MP_t {
	SKIP,
	VOICE,
	AUTO,
	GLOBAL
};

constexpr scriptSoundJK3MP_t ScriptSoundJK3MP( bool voice, bool otherVoice, bool announcer, bool runner, float scale ) {
	// Q3_PlaySound handles voices before the broadcast branch. Even
	// CHAN_VOICE_GLOBAL takes the ordinary G_Sound path on CHAN_AUTO.
	if ( voice || otherVoice ) {
		return scale > 1.0f ? scriptSoundJK3MP_t::SKIP : voice ? scriptSoundJK3MP_t::VOICE : scriptSoundJK3MP_t::AUTO;
	}
	return announcer || runner ? scriptSoundJK3MP_t::GLOBAL : scriptSoundJK3MP_t::AUTO;
}

constexpr bool LocalScriptSoundJK3MP( int cue, int instance, int arena, int viewer ) {
	return instance == arena && instance == viewer &&
		   ( cue == int( scriptSoundJK3MP_t::VOICE ) || cue == int( scriptSoundJK3MP_t::AUTO ) );
}

constexpr const char *CenterPrintJK3MP( const char *text ) {
	return *text == '!' ? text + 1 : *text == '@' ? text : nullptr;
}
}
