// Copyright (C) 2026 JKX
#include "src/game/jkx/entity/SpeakerPolicy.h"

static_assert( jkx::SpeakerAction( false, 1 ) == jkx::speakerAction_t::Loop );
static_assert( jkx::SpeakerVoiceBank( true, true, true, true, false ) );
static_assert( jkx::SpeakerVoiceBank( true, true, false, false, true ) );
static_assert( !jkx::SpeakerVoiceBank( true, true, false, true, false ) );
static_assert( !jkx::SpeakerVoiceBank( true, true, true, false, true ) );
static_assert( !jkx::SpeakerVoiceBank( true, true, true, false, false ) );
static_assert( !jkx::SpeakerVoiceBank( false, true, true, true, false ) );
static_assert( !jkx::SpeakerVoiceBank( true, false, false, false, true ) );
static_assert( jkx::SpeakerAction( false, 10 ) == jkx::speakerAction_t::ActorLoop );
static_assert( jkx::SpeakerAction( true, 10 ) == jkx::speakerAction_t::Loop );
static_assert( jkx::SpeakerAction( true, 12 ) == jkx::speakerAction_t::Actor );
static_assert( jkx::SpeakerAction( true, 4 ) == jkx::speakerAction_t::Global );
static_assert( jkx::SpeakerAction( false, 0 ) == jkx::speakerAction_t::Local );
static_assert( jkx::SpeakerReady( true, 100, 200 ) && !jkx::SpeakerReady( false, 100, 200 ) );
static_assert( jkx::SpeakerReady( false, 200, 200 ) && jkx::SpeakerDeadline( 500, 0.125f ) == 625 );
static_assert( jkx::SpeakerTenths( 0.09f ) == 0 && jkx::SpeakerTenths( 0.1f ) == 1 );
static_assert( jkx::SpeakerRepeatTime( 1100, 0.29f, 0.59f, 0.5f ) == 1550 );
static_assert( jkx::SpeakerRepeatTime( 1100, 0.29f, 0.59f, -0.5f ) == 1050 );
// A negative 8 +/- 10 interval makes the next frame eligible immediately.
static_assert( jkx::SpeakerRepeatTime( 3000, 8, 10, -1.0f ) == 1000 );
static_assert( jkx::SpeakerRepeatTime( 3000, 8, 10, 0.0f ) == 11000 );
static_assert( jkx::SpeakerRepeatTime( 3000, 8, 10, 1.0f ) == 21000 );
static_assert( jkx::SpeakerBroadcast( 4, false ) && jkx::SpeakerBroadcast( 12, false ) );
static_assert( !jkx::SpeakerBroadcast( 4, true ) && !jkx::SpeakerBroadcast( 8, false ) );
static_assert( jkx::PermanentSpeakerInRange( 5500.0f * 5500.0f ) );
static_assert( !jkx::PermanentSpeakerInRange( 5501.0f * 5501.0f ) );
static_assert( jkx::SpeakerVoiceClientJK2( 31, 32 ) == 31 && jkx::SpeakerVoiceClientJK2( 32, 32 ) == 0 );
static_assert( jkx::SpeakerVoiceClientJK2( -1, 32 ) == 0 );
static_assert( jkx::SpeakerVoiceClientJK3( 0, 32, true ) );
static_assert( jkx::SpeakerVoiceClientJK3( 31, 32, true ) );
static_assert( !jkx::SpeakerVoiceClientJK3( 0, 32, false ) );
static_assert( !jkx::SpeakerVoiceClientJK3( -1, 32, false ) );
static_assert( !jkx::SpeakerVoiceClientJK3( 32, 32, false ) );
static_assert( !jkx::SpeakerVoiceClientJK3( 32, 32, true ) );
