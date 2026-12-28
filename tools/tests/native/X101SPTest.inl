// Copyright (C) 2026 JKX
#include "../../../src/game/jkx/vehicle/EmplacedControl.h"
#include "../../../src/game/jkx/jk3/vehicle/Boarding.h"
#include "../../../src/game/jkx/jk3sp/vehicle/Transfer.h"

static_assert( jkx::EmplacedLookPercent( false, false, true, 0 ) == 25 );
static_assert( jkx::EmplacedLookPercent( false, true, true, 60 ) == 15 );
static_assert( jkx::EmplacedLookPercent( true, false, true, 0 ) == 0 );
static_assert( jkx::EmplacedLookPercent( true, true, true, 60 ) == 20 );
static_assert( jkx::EmplacedLookPercent( false, true, false, 60 ) == 60 );
static_assert( jkx::EmplacedLookPercent( true, true, false, 0 ) == 0 );
static_assert( jkx::EmplacedPitchSP( true, -16 ) == -15 && jkx::EmplacedPitchSP( true, 12 ) == 10 );
static_assert( jkx::EmplacedPitchSP( false, -36 ) == -35 && jkx::EmplacedPitchSP( false, 34 ) == 30 );
static_assert( jkx::EmplacedPitchSP( false, 20 ) == 20 );
static_assert( jkx::TransferDriverJK3( 127, 127, true ) );
static_assert( !jkx::TransferDriverJK3( 127, 126, true ) );
static_assert( !jkx::TransferDriverJK3( 0, 0, false ) );
static_assert( !jkx::KillEjectedRiderJK3( false, false, true ) );
static_assert( jkx::KillEjectedRiderJK3( true, false, true ) );
static_assert( jkx::KillEjectedRiderJK3( true, true, false ) );
static_assert( !jkx::KillEjectedRiderJK3( true, false, false ) );
