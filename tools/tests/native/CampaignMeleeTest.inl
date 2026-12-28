// Copyright (C) 2026 JKX
#include "../../../src/game/jkx/sp/weapon/Melee.h"

static_assert( jkx::MeleeReachSP( true ) == 32 && jkx::MeleeReachSP( false ) == 64 );
static_assert( !jkx::HeavyMeleeSP( false, true, false ) );
static_assert( !jkx::HeavyMeleeSP( true, false, false ) );
static_assert( !jkx::HeavyMeleeSP( true, true, true ) );
static_assert( jkx::HeavyMeleeSP( true, true, false ) );

// EV_FIRE_WEAPON passes false for ordinary punches, including alt input.
static_assert( jkx::MeleeDamageSP( true, false, false, false, 2, 0 ) == 3 );
static_assert( jkx::MeleeDamageSP( true, false, false, false, 0, 1 ) == 6 );
static_assert( jkx::MeleeDamageSP( true, true, false, false, 0, 1 ) == 9 );
static_assert( jkx::MeleeDamageSP( false, false, false, false, 0, 0 ) == 2 );
static_assert( jkx::MeleeDamageSP( false, false, false, false, 1, 1 ) == 9 );
static_assert( jkx::MeleeDamageSP( false, false, false, true, 2, 1 ) == 60 );
static_assert( jkx::MeleeDamageSP( false, false, true, false, 1, 1 ) == 3 );
static_assert( jkx::MeleeDamageSP( false, false, true, true, 2, 0 ) == 20 );

static_assert( jkx::MeleeDelaySP( true, 200, 0 ) == 0 );
static_assert( jkx::MeleeDelaySP( false, 200, 201 ) == 0 );
static_assert( jkx::MeleeDelaySP( false, 200, 200 ) == 300 );
static_assert( jkx::MeleeDelaySP( false, 200, 199 ) == 300 );
static_assert( jkx::MeleeHoldSP( false, 8, 50 ) == 400 );
static_assert( jkx::MeleeHoldSP( true, 8, 50 ) == 350 );
static_assert( jkx::MeleeHoldSP( true, 0, 50 ) == 0 );
