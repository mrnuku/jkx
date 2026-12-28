// Copyright (C) 2026 JKX
#include "../../../src/game/jkx/weapon/SaberAudio.h"

static_assert( jkx::SaberSwingBank( false, 4, true ) == 7 );
static_assert( jkx::SaberSwingBank( true, 6, true ) == 4 );
static_assert( jkx::SaberSwingBank( true, 7, true ) == 4 );
static_assert( jkx::SaberSwingBank( true, 3, false ) == 1 );
static_assert( jkx::SaberSpinCueSP( 1 ) == 3 );
static_assert( jkx::SaberSpinCueSP( 2 ) == 2 );
static_assert( jkx::SaberSpinCueSP( 3 ) == 1 );
static_assert( jkx::SaberHumMaskJK3( false, false, true, false ) == 1 );
static_assert( jkx::SaberHumMaskJK3( false, false, false, true ) == 0 );
static_assert( jkx::SaberHumMaskJK3( true, true, true, true ) == 1 );
static_assert( jkx::SaberHumMaskJK3( true, true, true, false ) == 3 );
static_assert( jkx::SaberHumMaskJK3( true, false, true, true ) == 2 );
static_assert( jkx::SaberFirstPerson( true, false, false, false, false, false ) );
static_assert( !jkx::SaberFirstPerson( true, false, false, false, false, true ) );
static_assert( !jkx::SaberFirstPerson( true, false, true, false, false, false ) );
static_assert( !jkx::SaberFirstPerson( true, false, false, true, false, false ) );
static_assert( !jkx::SaberFirstPerson( true, false, false, false, true, false ) );
