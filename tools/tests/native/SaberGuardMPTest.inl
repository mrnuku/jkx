// Copyright (C) 2026 JKX
#include "src/game/jkx/mp/SaberGuard.h"
#include "src/game/jkx/mp/SaberFacing.h"

namespace {
using namespace jkx;

static_assert( SaberGuardPoseMP( false, LS_READY, false, 1 ) );
static_assert( SaberGuardPoseMP( true, LS_REFLECT_UP, true, 1 ) );
static_assert( !SaberGuardPoseMP( true, LS_K1_T_, true, 1 ) );
static_assert( SaberGuardPoseMP( true, LS_K1_T_, true, 6 ) );
static_assert( SaberGuardPoseMP( true, LS_K1_BL, true, 7 ) );
static_assert( !SaberGuardPoseMP( false, LS_PARRY_UR, false, 2 ) );
static_assert( !SaberGuardPoseMP( true, LS_V1_BR, true, 7 ) );
static_assert( !SaberBlockFacing( 3, 0.3f, false, true ) );
static_assert( SaberBlockFacing( 3, 0.1f, false, true, 3 ) );
static_assert( SaberBlockFacing( 2, 0.4f, false, true, 1 ) );
static_assert( !SaberBlockFacing( 2, 0.4f, false, false, 1 ) );
static_assert( SaberBlockFacing( 3, -0.1f, true, false ) );
static_assert( !SaberBlockFacing( 3, -0.1f, true, true ) );
static_assert( SaberBlockFacing( 1, 0.66f, true, true ) );
static_assert( !SaberBlockFacing( 1, 0.65f, true, true ) );
static_assert( ParryCounterMP( false, SABER_TR ) == LS_A_TL2BR );
static_assert( ParryCounterMP( true, SABER_TR ) == LS_A_TR2BL );
static_assert( ParryCounterMP( false, SABER_TL ) == LS_A_TR2BL );
static_assert( ParryCounterMP( true, SABER_TL ) == LS_A_TL2BR );
static_assert( ParryCounterMP( false, SABER_BL ) == LS_A_BL2TR );
static_assert( ParryCounterMP( true, SABER_T ) == LS_A_T2B );
static_assert( BrokenParryMP( false, LS_PARRY_UP ) == LS_H1_T_ );
static_assert( BrokenParryMP( true, LS_READY ) == LS_H1_B_ );
static_assert( BrokenParryMP( true, LS_PARRY_LR ) == LS_H1_BL );
static_assert( BrokenParryMP( false, LS_PARRY_LL ) == LS_H1_BR );
static_assert( BrokenParryMP( false, LS_H1_BR ) == LS_H1_BR );
static_assert( BrokenParryMP( false, LS_V1_BR ) == LS_NONE );
static_assert( BrokenParryMP( true, LS_V1_BR ) == LS_V1_BR );
static_assert( BrokenParryMP( true, LS_K1_T_ ) == LS_NONE );
static_assert( StartBounceMP( true, LS_A_T2B ) && !StartBounceMP( false, LS_A_T2B ) );
static_assert( !StartBounceMP( true, LS_S_T2B ) );
static_assert( SaberDisarmMP( false, false, true, 900, 1000 ) );
static_assert( !SaberDisarmMP( false, false, true, 901, 1000 ) );
static_assert( !SaberDisarmMP( true, false, true, 0, 1000 ) );
static_assert( !SaberDisarmMP( false, true, true, 0, 1000 ) );
static_assert( !SaberDisarmMP( false, false, false, 0, 1000 ) );
static_assert( SaberRecoveryCorrection( LS_B1_BR, 220, LS_B1_BR, 200, true ) );
static_assert( !SaberRecoveryCorrection( LS_B1_BR, 220, LS_B1_BR, 200, false ) );
static_assert( SaberStrikeCorrection( LS_V1_T_, 220, LS_B1_BR, 230, 200, true ) );
static_assert( !SaberStrikeCorrection( LS_V1_T_, 190, LS_B1_BR, 230, 200, true ) );
} // namespace
