// Copyright (C) 2026 JKX
#include "src/game/jkx/weapon/SaberPlayback.h"
#include "src/game/jkx/jk3mp/SaberContact.h"

namespace jkx {
static_assert( SaberClipSource( gameVariant_t::JK2SP, LS_H1_BR, true ) == LS_H1_BR );
static_assert( SaberClipSource( gameVariant_t::JK3SP, LS_K1_BL, true ) == LS_K1_BL );
static_assert( SaberClipSource( gameVariant_t::JK2MP, LS_PARRY_LR, true ) == LS_PARRY_LR );
static_assert( SaberClipSource( gameVariant_t::JK3MP, LS_PARRY_LR, false ) == LS_PARRY_LR );
static_assert( SaberClipSource( gameVariant_t::JK3MP, LS_H1_BR, true ) == LS_H1_BL );
static_assert( SaberClipSource( gameVariant_t::JK3MP, LS_H1_BL, true ) == LS_H1_BR );
static_assert( SaberClipSource( gameVariant_t::JK3MP, LS_K1_BR, true ) == LS_K1_BL );
static_assert( SaberClipSource( gameVariant_t::JK3MP, LS_K1_BL, true ) == LS_K1_BR );
static_assert( SaberClipSource( gameVariant_t::JK3MP, LS_PARRY_LL, true ) == LS_PARRY_LR );
static_assert( SaberClipSource( gameVariant_t::JK3MP, LS_PARRY_LR, true ) == LS_PARRY_LL );
static_assert( SaberClipSource( gameVariant_t::JK3MP, LS_REFLECT_LL, true ) == LS_REFLECT_LL );
static_assert( SaberTransitionRate( LS_T1_BR__R, 1, gameVariant_t::JK2MP ) == 1.0f );
static_assert( SaberTransitionRate( LS_T1_BR__R, 1, gameVariant_t::JK3MP ) == 1.5f );
static_assert( SaberTransitionRate( LS_T1_BL__L, 3, gameVariant_t::JK3MP ) == 0.75f );
static_assert( SaberTransitionRate( LS_T1_BL_TL, 5, gameVariant_t::JK3MP ) == 1.0f );
static_assert( SaberTransitionRate( LS_T1_BL_TL, 5, gameVariant_t::JK2SP ) == 1.5f );
static_assert( SaberTransitionRate( LS_T1_BL_TL, 5, gameVariant_t::JK3SP ) == 1.5f );
static_assert( SaberTransitionRate( LS_S_TL2BR, 1, gameVariant_t::JK2SP ) == 1.0f );
static_assert( SaberHoldMP( false, 500, 50, true, 1.5f, false ) == 399 );
static_assert( SaberHoldMP( false, 100, 50, true, 1.0f, false ) == 50 );
static_assert( SaberHoldMP( false, 500, 50, true, 1.0f, true ) == 234 );
static_assert( SaberHoldMP( true, 500, 50, true, 1.5f, false ) == 237 );
static_assert( SaberHoldMP( true, 500, 50, true, 0.5f, false ) == 711 );
static_assert( SaberHoldMP( true, 500, 50, true, 1.0f, true ) == 278 );
static_assert( SaberHoldMP( true, 500, 50, false, 0.5f, false ) == 500 );
static_assert( SaberHoldMP( true, 500, 50, true, 2.0f, false ) == 50 );
static_assert( SaberLegRateMP( 1.7f, true, true ) == 1.3f && SaberLegRateMP( 1.0f, false, true ) == 1.7f );
static_assert( InjuredSaberRateJK3MP( LS_T1_BR__R, 3, ARM_RIGHT | ARM_LEFT ) == 0.5f );
static_assert( InjuredSaberRateJK3MP( LS_T1_BR__R, 3, ARM_LEFT ) == 0.65f );
static_assert( SaberContactMoveJK3MP( LS_A_T2B, false ) == LS_READY );
static_assert( SaberContactMoveJK3MP( LS_A_T2B, true ) == LS_A_T2B );
static_assert( SaberContactMoveJK3MP( LS_A_BACK, false ) == LS_A_BACK );
static_assert( SaberSpecialContactJK3MP( LS_JUMPATTACK_CART_LEFT ) && SaberSpecialContactJK3MP( LS_HILT_BASH ) );
static_assert( !SaberSpecialContactJK3MP( LS_REFLECT_LL ) && !SaberSpecialContactJK3MP( LS_MOVE_MAX ) );
static_assert( SaberPowerJK3MP( LS_SPINATTACK_DUAL, 6, 200, 999 ) == 0 );
static_assert( SaberPowerJK3MP( LS_SPINATTACK_DUAL, 6, 201, 999 ) == 2 );
static_assert( SaberPowerJK3MP( LS_SPINATTACK, 7, 500, 500 ) == 0 );
static_assert( SaberPowerJK3MP( LS_SPINATTACK, 7, 500, 501 ) == 2 );
static_assert( SaberPowerJK3MP( LS_A_BACKFLIP_ATK, 7, 200, 1201 ) == 3 );
static_assert( SaberPowerJK3MP( LS_STABDOWN_STAFF, 7, 200, 851 ) == 0 );
static_assert( SaberPowerJK3MP( LS_STABDOWN_STAFF, 7, 200, 850 ) == 3 );
static_assert( SaberPowerJK3MP( LS_STAFF_SOULCAL, 7, 600, 650 ) == 3 );
static_assert( SaberPowerJK3MP( LS_DUAL_SPIN_PROTECT, 6, 250, 649 ) == 0 );
static_assert( SaberPowerJK3MP( LS_A3_SPECIAL, 3, 200, 700 ) == 3 );
static_assert( SaberPowerJK3MP( LS_PULL_ATTACK_SWING, 1, 649, 500 ) == 0 );
static_assert( SaberPowerJK3MP( LS_DUAL_FB, 6, 250, 250 ) == 3 );
static_assert( SaberRateJK3MP( LS_SPINATTACK_DUAL, 1, 0, true, 1, 0, 0 ) == 2.5f );
static_assert( SaberRateJK3MP( LS_SPINATTACK, 1, 2, false, 1, 0, 0 ) == 5.0f );
static_assert( SaberTraceDamageJK3MP( LS_SPINATTACK_DUAL, 6, 500, 0, 1000, 0, 0 ) == 23 );
static_assert( SaberTraceDamageJK3MP( LS_HILT_BASH, 7, 500, 0, 1000, 0, 0 ) == 2 );
static_assert( SaberTraceDamageJK3MP( LS_DUAL_SPIN_PROTECT, 6, 500, 0, 1000, 0, 0 ) == 95 );
static_assert( SaberTraceDamageJK3MP( LS_STAFF_SOULCAL, 7, 500, 0, 1000, 0, 0 ) == 75 );
static_assert( SaberTraceDamageJK3MP( LS_A1_SPECIAL, 1, 500, 0, 1000, 0, 0 ) == 40 );
} // namespace jkx
