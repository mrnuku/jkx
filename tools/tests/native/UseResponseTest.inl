// Copyright (C) 2026 JKX
#include "../../../src/game/jkx/common/ai/UseResponse.h"

namespace {
using reply_t = jkx::useResponse_t;
static_assert( jkx::NPCUseResponse( true, true, false, false, false ) == reply_t::Respond );
static_assert( jkx::NPCUseResponse( true, true, false, false, true ) == reply_t::Ignore );
static_assert( jkx::NPCUseResponse( true, true, true, false, true ) == reply_t::Script );
static_assert( jkx::NPCUseResponse( true, true, true, true, false ) == reply_t::Ignore );
static_assert( jkx::NPCUseResponse( true, false, false, false, false ) == reply_t::Ignore );
static_assert( jkx::NPCUseResponse( true, false, true, true, true ) == reply_t::Script );
static_assert( jkx::NPCUseResponse( false, false, true, true, true ) == reply_t::Script );

struct replyDraw_t {
	int values[ 4 ];
	int used = 0;

	constexpr int operator( )( int bound ) {
		const int value = values[ used++ ];
		return value < bound ? value : -1;
	}
};

constexpr bool Reply( jkx::responseClass_t speaker, bool academy, bool enemy, bool firstCop, replyDraw_t random,
					  int expectedDraws, const char *key, int variant, bool alert = false, bool arena = false ) {
	const jkx::responseCue_t result = jkx::ResponseCue( speaker, academy, enemy, firstCop, random, alert, arena );
	if ( random.used != expectedDraws || result.variant != variant ) {
		return false;
	}
	if ( !key || !result.key ) {
		return !key && !result.key;
	}
	for ( int i = 0; ; ++i ) {
		if ( key[ i ] != result.key[ i ] ) {
			return false;
		}
		if ( !key[ i ] ) {
			return true;
		}
	}
}

using speaker_t = jkx::responseClass_t;
static_assert( Reply( jkx::responseClass_t::Jedi, true, false, false, { { 1 } }, 1, "snd_taunt", 2, true, true ) );
static_assert( Reply( speaker_t::Jan, false, false, false, {}, 1, "snd_suspicious", 4 ) );
static_assert( Reply( speaker_t::Jan, false, true, false, { { 1, 0, 4 } }, 3, "snd_cover", 5 ) );
static_assert( Reply( speaker_t::Lando, true, false, false, { { 6, 5, 1, 1 } }, 4, "snd_jdetected", 2 ) );
static_assert( Reply( speaker_t::Luke, true, true, false, {}, 0, "snd_cover", 1 ) );
static_assert( Reply( speaker_t::Kyle, false, false, false, {}, 0, nullptr, 0 ) );
static_assert( Reply( speaker_t::Kyle, true, false, false, { { 2 } }, 1, "snd_confuse", 3 ) );
static_assert( Reply( speaker_t::Jedi, false, true, false, {}, 0, nullptr, 0 ) );
static_assert( Reply( speaker_t::Rebel, true, true, false, { { 1, 4 } }, 2, "snd_detected", 5 ) );
static_assert( Reply( speaker_t::Prisoner, false, true, false, { { 0, 1 } }, 2, "snd_outflank", 2 ) );
static_assert( Reply( speaker_t::BespinCop, false, false, true, { { 1, 1, 1, 0 } }, 4, "snd_escaping", 2 ) );
static_assert( Reply( speaker_t::BespinCop, false, false, false, { { 1, 1, 1, 0 } }, 4, "snd_giveup", 3 ) );
static_assert( Reply( speaker_t::Gonk, false, false, false, { { 1 } }, 1, "snd_chatter", 2 ) );
static_assert( Reply( speaker_t::Jawa, false, false, false, {}, 0, nullptr, 0 ) );
static_assert( Reply( speaker_t::Jawa, true, false, false, { { 5 } }, 1, "snd_chatter", 6 ) );
}
