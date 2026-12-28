// Copyright (C) 2026 JKX
#include "../../../src/game/jkx/common/hud/SetupText.h"

namespace {
constexpr jkx::setupCaptionMP_t academyHelp = jkx::SetupCaptionMP( 428, 1, 150, 632, 14, 2, 15, 424, 438 );
static_assert( academyHelp.y == 423 && academyHelp.scale == 1 );
constexpr jkx::setupCaptionMP_t outcastHelp = jkx::SetupCaptionMP( 438, .7f, 275, 632, 20, 3, 25, 438, 465 );
static_assert( outcastHelp.y == 438 && outcastHelp.scale == .7f );
constexpr jkx::setupCaptionMP_t wideHelp = jkx::SetupCaptionMP( 438, 1, 1264, 632, 20, 0, 25, 438, 465 );
static_assert( wideHelp.scale == .5f && wideHelp.y == 448 );
constexpr jkx::setupCaptionMP_t tallHelp = jkx::SetupCaptionMP( 428, 2, 200, 632, 14, -2, 26, 424, 438 );
static_assert( tallHelp.scale == .5f && tallHelp.y == 425 );
static_assert( jkx::SetupCaptionMP( 0, 1, 50, 0, 10, 0, 12, 0, 50 ).scale == 0 );
}
