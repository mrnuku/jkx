// Copyright (C) 2026 JKX
#include "../../../src/game/jkx/jk3sp/hud/MenuScroll.h"

namespace {
constexpr jkx::menuScroll_t briefingScroll{ 9, 114, 18 };
static_assert( briefingScroll.Visible( ) == 6 && briefingScroll.Page( ) == 6 );
static_assert( briefingScroll.Clamp( -1 ) == 0 && briefingScroll.Clamp( 1 ) == 1 );
static_assert( briefingScroll.Clamp( briefingScroll.Page( ) ) == 4 );
static_assert( briefingScroll.Thumb( 0 ) == 0 && briefingScroll.Thumb( 4 ) == 64 );
static_assert( briefingScroll.DrawThumb( 1, 45, true ) == 37 && briefingScroll.DrawThumb( 1, 45, false ) == 33 );
static_assert( briefingScroll.DrawThumb( 1, 24, true ) == 33 && briefingScroll.DrawThumb( 1, 25, true ) == 17 );
static_assert( briefingScroll.DrawThumb( 1, 89, true ) == 80 && briefingScroll.DrawThumb( 1, 90, true ) == 33 );
static_assert( briefingScroll.DrawThumb( 4, 0, false ) == 80 );
static_assert( jkx::menuScroll_t{ 6, 114, 18 }.MaxStart( ) == 0 );
static_assert( jkx::menuScroll_t{ 8, 145, 18 }.MaxStart( ) == 1 );
static_assert( jkx::menuScroll_t{ 5, 60, 13 }.MaxStart( ) == 2 );
} // namespace
