// Copyright (C) 2026 JKX
#include "src/game/jkx/common/ai/UseResponse.h"

static_assert( jkx::NPCUseResponse( true, true, true, true, false ) == jkx::useResponse_t::Ignore );
static_assert( jkx::NPCUseResponse( true, false, true, true, false ) == jkx::useResponse_t::Script );
static_assert( jkx::NPCUseResponse( false, true, false, false, false ) == jkx::useResponse_t::Ignore );
static_assert( jkx::NPCUseResponse( true, true, false, false, true ) == jkx::useResponse_t::Ignore );
static_assert( jkx::NPCUseResponse( true, true, false, false, false ) == jkx::useResponse_t::Respond );
static_assert( !jkx::AllowSpeech( true, false, true, false, false, false, false, true ) );
static_assert( !jkx::AllowSpeech( true, true, false, true, false, false, false, false ) );
static_assert( !jkx::AllowSpeech( false, false, false, false, false, false, false, false ) );
static_assert( !jkx::AllowSpeech( true, false, false, true, false, true, false, false ) );
static_assert( jkx::AllowSpeech( true, false, false, true, false, true, false, true ) );
static_assert( !jkx::AllowSpeech( true, false, false, true, true, true, true, true ) );
static_assert( jkx::AllowSpeech( true, false, false, false, false, true, true, false ) );
static_assert( jkx::SpeechDelay( 0 ) == 5000 && jkx::SpeechDelay( 2000 ) == 2000 );
static_assert( jkx::TouchEnemyJK3MP( false, true, true, false, false, false ) );
static_assert( !jkx::TouchEnemyJK3MP( true, true, true, false, false, false ) );
static_assert( !jkx::TouchEnemyJK3MP( false, false, true, false, false, false ) );
static_assert( !jkx::TouchEnemyJK3MP( false, true, false, false, false, false ) );
static_assert( !jkx::TouchEnemyJK3MP( false, true, true, true, false, false ) );
static_assert( !jkx::TouchEnemyJK3MP( false, true, true, false, true, false ) );
static_assert( !jkx::TouchEnemyJK3MP( false, true, true, false, false, true ) );

namespace {
constexpr int N9LastChoice( int count ) {
	return count - 1;
}

static_assert( jkx::ResponseCue( jkx::responseClass_t::Jedi, false, false, false, N9LastChoice, true ).variant == 3 );
static_assert( jkx::ResponseCue( jkx::responseClass_t::Jedi, false, false, false, N9LastChoice ).variant == 2 );
static_assert( jkx::ResponseCue( jkx::responseClass_t::Jedi, true, false, false, N9LastChoice ).variant == 3 );
static_assert( jkx::ResponseCue( jkx::responseClass_t::R5D2, true, false, false, N9LastChoice, false, true ).variant ==
			   4 );
static_assert( jkx::ResponseCue( jkx::responseClass_t::Jawa, true, false, false, N9LastChoice, false, true ).key ==
			   nullptr );
}
