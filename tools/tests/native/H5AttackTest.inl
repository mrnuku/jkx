// Copyright (C) 2026 JKX
#include "../../../src/game/jkx/sp/camera/AttackView.h"

// G_CamPullBackForLegsAnim forms a triangle. At the same instant an
// Outcast rear attack can still be using a different torso length.
static_assert( jkx::attackClockSP_t{ 1000, 1000 }.PullBack( ) == 0.0f );
static_assert( jkx::attackClockSP_t{ 1000, 750 }.PullBack( ) == 30.0f );
static_assert( jkx::attackClockSP_t{ 1000, 500 }.PullBack( ) == 60.0f );
static_assert( jkx::attackClockSP_t{ 2000, 500 }.PullBack( ) == 30.0f );
static_assert( jkx::attackClockSP_t{ 1000, 0 }.PullBack( ) == 0.0f );
static_assert( jkx::attackClockSP_t{ 0, 0 }.PullBack( ) == 0.0f );
static_assert( jkx::attackClockSP_t{ 1000, 750 }.Progress( ) * 360 == 90.0f );
static_assert( jkx::attackClockSP_t{ 1000, 750 }.Progress( ) * 90 == 22.5f );
static_assert( jkx::CircleGrappleJK3SP( 3 ) && !jkx::CircleGrappleJK3SP( 4 ) );

// Saber protect eases over 300 ms on either side of the plateau.
static_assert( jkx::attackClockSP_t{ 2000, 1850 }.Protect( ) == 45.0f );
static_assert( jkx::attackClockSP_t{ 2000, 1700 }.Protect( ) == 90.0f );
static_assert( jkx::attackClockSP_t{ 2000, 900 }.Protect( ) == 90.0f );
static_assert( jkx::attackClockSP_t{ 2000, 150 }.Protect( ) == 45.0f );
static_assert( jkx::attackClockSP_t{ 2000, 0 }.Protect( ) == 0.0f );
