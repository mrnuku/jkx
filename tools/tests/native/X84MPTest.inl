// Copyright (C) 2026 JKX
#include "src/game/jkx/jk3mp/ai/Recovery.h"

namespace {
static_assert( jkx::RecoverySlotJK3MP( jkx::weapon_t::WP_BLASTER ) == 1 );
static_assert( jkx::RecoverySlotJK3MP( jkx::weapon_t::WP_BLASTER_PISTOL ) == -1 );
static_assert( jkx::RecoverySlotJK3MP( jkx::weapon_t::WP_BRYAR_PISTOL ) == 13 );
static_assert( jkx::RecoverySlotJK3MP( jkx::weapon_t::WP_SABER ) == -1 );
static_assert( jkx::RecoveryRadiusJK3MP( 15 ) == 11 );
static_assert( !jkx::RecoverDropJK3MP( true, false, true, true, false, 0, 0, 0, 2999 ) );
static_assert( jkx::RecoverDropJK3MP( true, false, true, true, false, 2999, 2999, 0, 3000 ) );
static_assert( !jkx::RecoverDropJK3MP( true, false, true, true, false, 0, 3000, 0, 3000 ) );
static_assert( !jkx::RecoverDropJK3MP( true, false, true, true, false, 3000, 0, 0, 3000 ) );
static_assert( !jkx::RecoverDropJK3MP( true, false, true, true, true, 0, 0, 0, 3000 ) );
static_assert( !jkx::RecoverDropJK3MP( false, false, true, true, false, 0, 0, 0, 3000 ) );
static_assert( !jkx::RecoverDropJK3MP( true, true, true, true, false, 0, 0, 0, 3000 ) );
static_assert( !jkx::SurrenderJK3MP( true, false, true, false, false ) );
static_assert( !jkx::SurrenderJK3MP( false, true, false, false, false ) );
static_assert( jkx::SurrenderJK3MP( false, true, true, false, false ) );
static_assert( jkx::SurrenderJK3MP( false, false, false, false, false ) );
static_assert( !jkx::SurrenderJK3MP( false, false, false, true, false ) );
static_assert( !jkx::SurrenderJK3MP( false, false, false, false, true ) );
static_assert( !jkx::SurrenderCueJK3MP( 1000, 6000 ) && jkx::SurrenderCueJK3MP( 1000, 6001 ) );
} // namespace
