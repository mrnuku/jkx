// Copyright (C) 2026 JKX
#include "../../../src/game/jkx/sp/weapon/MissileImpact.h"

static_assert( jkx::MissileBounceAllowedSP( false, false, false ) );
static_assert( !jkx::MissileBounceAllowedSP( true, false, false ) );
static_assert( jkx::MissileBounceAllowedSP( true, true, false ) );
static_assert( !jkx::MissileBounceAllowedSP( false, false, true ) );
static_assert( !jkx::MissileBounceAllowedSP( false, true, true ) );
static_assert( !jkx::MissileBounceAllowedSP( true, true, true ) );

static_assert( !jkx::GuardFacesMissileSP( 0.2f ) );
static_assert( jkx::GuardFacesMissileSP( 0.201f ) );
static_assert( jkx::GuardDrawBoundJK3SP( 0 ) == 1 );
static_assert( jkx::GuardDrawBoundJK3SP( 1 ) == 2 );
static_assert( jkx::GuardDrawBoundJK3SP( 2 ) == 5 );
static_assert( jkx::GuardDrawBoundJK3SP( 3 ) == 10 );
static_assert( jkx::ReflectionChanceJK3SP( 0, 3 ) == 0 );
static_assert( jkx::ReflectionChanceJK3SP( 1, 0 ) == 1 );
static_assert( jkx::ReflectionChanceJK3SP( 2, 0 ) == 3 );
static_assert( jkx::ReflectionChanceJK3SP( 3, 0 ) == 10 );
static_assert( jkx::ReflectionChanceJK3SP( 1, 1 ) == 3 );
static_assert( jkx::ReflectionChanceJK3SP( 2, 2 ) == 7 );
static_assert( jkx::ReflectionChanceJK3SP( 3, 3 ) == 16 );
static_assert( jkx::ReflectionChanceJK3SP( 4, 3 ) == 0 );
