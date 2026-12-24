#include "../../../src/game/jkx/sp/hud/MenuScroll.h"

namespace {
constexpr jkx::menuScroll_t briefingScroll{ 9, 114, 18 };
static_assert( briefingScroll.Visible( ) == 6 && briefingScroll.Page( ) == 6 );
static_assert( briefingScroll.Clamp( -1 ) == 0 && briefingScroll.Clamp( 1 ) == 1 );
static_assert( briefingScroll.Clamp( briefingScroll.Page( ) ) == 4 );
static_assert( briefingScroll.Thumb( 0 ) == 0 && briefingScroll.Thumb( 4 ) == 64 );
static_assert( jkx::menuScroll_t{ 6, 114, 18 }.MaxStart( ) == 0 );
static_assert( jkx::menuScroll_t{ 8, 145, 18 }.MaxStart( ) == 1 );
static_assert( jkx::menuScroll_t{ 5, 60, 13 }.MaxStart( ) == 2 );
} // namespace
