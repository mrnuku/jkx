// Copyright (C) 2026 JKX
#include "src/game/jkx/jk3mp/vehicle/Hull.h"

// An unbanked 200 x 100 x 80 hull centered on Raven's original origin.
static_assert( jkx::FighterExtentJK3MP( 200, 0, 0 ) == 100 );
static_assert( jkx::FighterExtentJK3MP( 0, -100, 0 ) == 50 );
static_assert( jkx::fighterCenterJK3MP - jkx::FighterExtentJK3MP( 0, 0, 80 ) == -16 );
static_assert( jkx::fighterCenterJK3MP + jkx::FighterExtentJK3MP( 0, 0, 80 ) == 64 );
// Yaw projects both horizontal axes. Only the larger contributes to each
// extent. Pitch and roll also project the upper and lower endpoints.
static_assert( jkx::FighterExtentJK3MP( 120, -80, 0 ) == 60 );
static_assert( jkx::FighterExtentJK3MP( -160, 0, 48 ) == 104 );
static_assert( jkx::FighterExtentJK3MP( 0, 60, -64 ) == 62 );
static_assert( jkx::FighterExtentJK3MP( -20, -40, -30 ) == 35 );
