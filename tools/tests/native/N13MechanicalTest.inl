// Copyright (C) 2026 JKX
#include "../../../src/game/jkx/jk3sp/ai/Mechanical.h"
static_assert( !jkx::BubbleShieldReady( 100, false ) );
static_assert( jkx::BubbleShieldReady( 101, false ) );
static_assert( !jkx::BubbleShieldReady( 250, true ) );
static_assert( !jkx::BubbleShieldContact( 5625, false ) );
static_assert( jkx::BubbleShieldContact( 5625, true ) );
static_assert( jkx::BubbleShieldContact( 5624, false ) );
static_assert( jkx::SaberDroidInRange( 4096, -90, 45 ) );
static_assert( !jkx::SaberDroidInRange( 4097, 0, 0 ) );
static_assert( !jkx::SaberDroidInRange( 1024, 91, 0 ) );
static_assert( !jkx::SaberDroidInRange( 1024, 0, -46 ) );
static_assert( !jkx::SaberDroidAdvance( false, 5000, 64, true, 2 ) );
static_assert( jkx::SaberDroidAdvance( false, 5000, 64, true, 3 ) );
static_assert( jkx::SaberDroidAdvance( true, 4096, 64, true, 3 ) );
static_assert( !jkx::SaberDroidAdvance( true, 4095, 64, true, 3 ) );
static_assert( jkx::SaberDroidPower( 0, 199, 201 ) == 0 );
static_assert( jkx::SaberDroidPower( 0, 200, 200 ) == 0 );
static_assert( jkx::SaberDroidPower( 1, 200, 301 ) == 1 );
static_assert( jkx::SaberDroidPower( 2, 150, 250 ) == 0 );
static_assert( jkx::SaberDroidPower( 3, 300, 200 ) == 0 );
static_assert( jkx::SaberDroidPower( 0, 200, 201 ) == 2 );
static_assert( jkx::SaberDroidPower( 1, 200, 300 ) == 0 );
static_assert( jkx::SaberDroidPower( 2, 150, 251 ) == 1 );
static_assert( jkx::SaberDroidPower( 3, 299, 201 ) == 0 );
static_assert( jkx::SaberDroidPower( 3, 300, 201 ) == 3 );
