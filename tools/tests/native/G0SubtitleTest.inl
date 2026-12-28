// Copyright (C) 2026 JKX
#include "../../../src/game/jkx/sp/Dialogue.h"

static_assert( jkx::USE_SUBTITLES == 16777216 );
static_assert( !jkx::CaptionSP( 0, false, true, false, true, false, 0 ) );
static_assert( jkx::CaptionSP( 0, true, false, false, false, false, 0 ) );
static_assert( jkx::CaptionSP( 1, false, false, false, false, false, 1199 * 1199 ) );
static_assert( !jkx::CaptionSP( 1, false, false, false, false, false, 1200 * 1200 ) );
static_assert( jkx::CaptionSP( 1, false, false, false, false, true, 349 * 349 ) );
static_assert( !jkx::CaptionSP( 1, false, false, false, false, true, 350 * 350 ) );
static_assert( jkx::CaptionSP( 1, false, false, false, true, true, 2000 * 2000 ) );
static_assert( !jkx::CaptionSP( 2, false, false, false, true, false, 0 ) );
static_assert( jkx::CaptionSP( 2, false, true, false, false, true, 2000 * 2000 ) );
static_assert( !jkx::CaptionSP( 1, true, true, true, true, true, 0 ) );
