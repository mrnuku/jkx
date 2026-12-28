// Copyright (C) 2026 JKX
#include "src/game/jkx/entity/SpeakerPolicy.h"

static_assert( jkx::NPCVoiceBankJK3( false, true, false ) );
static_assert( !jkx::NPCVoiceBankJK3( true, true, false ) );
static_assert( jkx::NPCVoiceBankJK3( true, false, false ) );
static_assert( !jkx::NPCVoiceBankJK3( false, false, true ) );
static_assert( jkx::NPCSpeechPendingJK3MP( 1, 0, 1000 ) );
static_assert( jkx::NPCSpeechPendingJK3MP( 0, 1001, 1000 ) );
static_assert( !jkx::NPCSpeechPendingJK3MP( 0, 1000, 1000 ) );
