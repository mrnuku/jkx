// Copyright (C) 2026 JKX
#include "src/game/jkx/jk3mp/ai/Sniper.h"

#include "src/game/jkx/ai/Marksman.h"

namespace {
static_assert( jkx::SpecialistDelayScale( true, 5 ) == 1 );
static_assert( jkx::SpecialistDelayScale( false, 5 ) == 5 );
static_assert( jkx::SpecialistShot( false, false, false, true, 39, true ) );
static_assert( !jkx::SpecialistShot( false, false, false, true, 40, true ) );
static_assert( jkx::SpecialistShot( false, false, true, false, 200, true ) );
static_assert( !jkx::SpecialistShot( false, false, true, false, 200, false ) );
static_assert( jkx::SpecialistRelocate( true, false, false, false, 3001 ) );
static_assert( !jkx::SpecialistRelocate( true, false, false, false, 3000 ) );
static_assert( !jkx::SpecialistRelocate( true, true, false, false, 3001 ) );
static_assert( !jkx::SniperSuppress( 5, 101, 100 ) );
static_assert( jkx::SniperSuppress( 4, 1099, 100 ) && !jkx::SniperSuppress( 4, 1100, 100 ) );
static_assert( !jkx::SpecialistCrouch( true, false, true, true ) );
static_assert( jkx::SpecialistCrouch( true, false, true, false ) );
static_assert( !jkx::SpecialistCollectJK3MP( false, false, 512 * 512, 16, 16, 600 ) );
static_assert( jkx::SpecialistCollectJK3MP( false, true, 512 * 512, 16, 16, 600 ) );
static_assert( !jkx::SpecialistCollectJK3MP( false, true, 1, 25, 16, 4 ) );
static_assert( jkx::SpecialistCollectJK3MP( true, true, 1, 25, 16, 4 ) );
static_assert( jkx::SniperModeJK3MP( true, 128 * 128, true ) == 0 );
static_assert( jkx::SniperModeJK3MP( true, 128 * 128 - 1, true ) == -1 );
static_assert( jkx::SniperModeJK3MP( true, 1, false ) == 0 );
static_assert( jkx::SniperModeJK3MP( false, 256 * 256, false ) == 0 );
static_assert( jkx::SniperModeJK3MP( false, 256 * 256 + 1, false ) == 1 );
static_assert( !jkx::SniperHideJK3MP( 2, 0 ) );
static_assert( jkx::SniperHideJK3MP( 1, 0 ) );
static_assert( !jkx::SniperHideJK3MP( 0, 1 ) );
static_assert( jkx::SniperFollowShotJK3MP( false, false, true ) );
static_assert( !jkx::SniperFollowShotJK3MP( false, true, true ) );
static_assert( !jkx::SniperFollowShotJK3MP( false, false, false ) );
static_assert( !jkx::SniperResetJK3MP( 11000, 1000 ) && jkx::SniperResetJK3MP( 11001, 1000 ) );
}
