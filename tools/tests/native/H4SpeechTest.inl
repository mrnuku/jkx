// Copyright (C) 2026 JKX
#include "../../../src/game/jkx/sp/Speech.h"

static_assert( jkx::SpeechVolumeSP( true, 0 ) == -1 );
static_assert( jkx::SpeechVolumeSP( false, 4 ) == 0 );
static_assert( jkx::SpeechTargetSP( 5, 4, 3, 1 ) == 7 );
static_assert( jkx::SpeechTargetSP( -5, 4, 3, -1 ) == -7 );
static_assert( jkx::SpeechTargetSP( 5, 3, 2, 1 ) == 5 );
static_assert( jkx::SpeechTargetSP( 5, -1, -3, 0 ) == 5 );
static_assert( jkx::SpeechTargetSP( 5, 0, 1, 0 ) == 0 );
static_assert( jkx::SpeechStepSP( 4, 0, 75 ) == 2 );
static_assert( jkx::SkipSpeechSP( true, true, true ) );
static_assert( !jkx::SkipSpeechSP( true, true, false ) );
static_assert( !jkx::SkipSpeechSP( false, true, true ) );
