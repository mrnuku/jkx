// Copyright (C) 2026 JKX
#include "../../../src/game/jkx/sp/weapon/SaberInput.h"
#include "../../../src/game/jkx/jk3sp/weapon/SaberCombat.h"

namespace jkx {
static_assert( SaberForwardSP( LS_A_LUNGE, 501, true, -127 ) == 127 );
static_assert( SaberForwardSP( LS_A_LUNGE, 500, true, 127 ) == 0 );
static_assert( SaberForwardSP( LS_A_JUMP_T__B_, 300, false, -80 ) == -80 );
static_assert( SaberForwardSP( LS_A_JUMP_T__B_, 300, true, -80 ) == 0 );
static_assert( SaberForwardSP( LS_A_BACK_CR, 300, true, -80 ) == 0 );
static_assert( LocksSaberAimSP( LS_A_BACKSTAB, false ) && !LocksSaberAimSP( LS_A_LUNGE, true ) );
static_assert( LocksSaberAimSP( LS_DUAL_FB, true ) && !LocksSaberAimSP( LS_DUAL_FB, false ) );
static_assert( AttackMotionJK3( LS_DUAL_LR, 1, 200 ).forward == 0 );
static_assert( AttackMotionJK3( LS_DUAL_FB, 1, 200 ).forward == 0 );
static_assert( KataForwardSpeedJK3( LS_A3_SPECIAL, AttackMotionJK3( LS_A3_SPECIAL, 350, 2000 ).forward ) );
static_assert( !KataForwardSpeedJK3( LS_A2_SPECIAL, AttackMotionJK3( LS_A2_SPECIAL, 1650, 200 ).forward ) );
static_assert( !KataForwardSpeedJK3( LS_STAFF_SOULCAL, 64 ) );
static_assert( QuadrantChoicesSP( true, 7, 3 ) == 3 && QuadrantChoicesSP( false, 5, 1 ) == 5 );
static_assert( QuadrantChoicesSP( true, 6, 0 ) == 1 );
static_assert( FastRearStabSP( 7, true ) && !FastRearStabSP( 6, true ) );
static_assert( OverheadCutSP( false, 0.7f, 65, 30, true, false ) );
static_assert( !OverheadCutSP( true, 0.7f, 65, 30, true, false ) );
static_assert( OverheadCutSP( true, 0.7f, 64, 20, false, false ) );
static_assert( OverheadCutSP( true, 0.7f, 64, 30, false, true ) );
static_assert( !OverheadCutSP( true, 0.65f, 64, 20, true, true ) );
}
