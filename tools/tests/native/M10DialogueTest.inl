// Copyright (C) 2026 JKX
#include "../../../src/game/jkx/sp/Dialogue.h"

static_assert( jkx::NextVoiceToken( 0 ) == 1 && jkx::NextVoiceToken( 1000000 ) == 1 );
static_assert( jkx::PendingVoiceSP( 7, 7, 100, 99 ) && !jkx::PendingVoiceSP( 7, 7, 100, 100 ) );
static_assert( !jkx::PendingVoiceSP( 7, jkx::NextVoiceToken( 7 ), 200, 80 ) );
static_assert( !jkx::PendingVoiceSP( 7, 7, 0, 80 ) && !jkx::PendingVoiceSP( 0, 0, 100, 80 ) );
static_assert( !jkx::CaptionSP( 1, false, false, false, false, true, 350 * 350 ) );
static_assert( jkx::CaptionSP( 1, false, false, false, true, true, 350 * 350 ) );
static_assert( !jkx::CaptionSP( 2, true, true, true, true, false, 0 ) );
