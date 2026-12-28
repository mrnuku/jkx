// Copyright (C) 2026 JKX
#include "src/game/jkx/jk2mp/SaberAttack.h"
#include "src/game/jkx/jk3mp/SaberAttack.h"

namespace {
using namespace jkx;

// The two titles have distinct DFA entry conditions. The Academy flip
// does not require the player trace used by Outcast.
static_assert( !SaberJumpAttack( 3, LS_READY, 0, true, 127, 0, 270 ) );
static_assert( SaberJumpAttack( 3, LS_A_T2B, 499, true, 127, 0, 270 ) );
static_assert( ForwardGestureMP( 3, false, false, false, false, 31, 101 ) == LS_A_JUMP_T__B_ );
static_assert( ForwardGestureMP( 2, false, false, false, false, 31, 101 ) == LS_A_FLIP_SLASH );
static_assert( ForwardGestureMP( 2, false, false, false, false, 32, 101 ) == LS_NONE );
static_assert( ForwardGestureMP( 2, false, false, false, false, 31, 100 ) == LS_NONE );
static_assert( ForwardGestureMP( 2, true, false, false, false, 31, 110 ) == LS_NONE );
static_assert( ForwardGestureMP( 2, false, false, false, true, 31, 110 ) == LS_NONE );
static_assert( ForwardGestureMP( 1, true, true, true, false, 0, 0 ) == LS_A_LUNGE );
static_assert( ForwardGestureMP( 6, false, true, true, false, 0, 0 ) == LS_SPINATTACK_DUAL );
static_assert( ForwardGestureMP( 7, false, true, true, false, 0, 0 ) == LS_SPINATTACK );
static_assert( ForwardGestureMP( 7, true, true, true, false, 0, 0 ) == LS_NONE );
static_assert( HiltSpecialMP( LS_A_LUNGE, LS_NONE ) == LS_NONE );
static_assert( HiltSpecialMP( LS_A_LUNGE, LS_A_T2B ) == LS_NONE );
static_assert( HiltSpecialMP( LS_A_LUNGE, -1 ) == LS_A_LUNGE );
static_assert( HiltSpecialMP( LS_A_LUNGE, LS_SPINATTACK ) == LS_SPINATTACK );
// Paired jumps reserve movement before the common forward attack cost check.
static_assert( !DualJumpAttackJK3MP( 7, LS_READY, 1, 0, true, true, 0, false, 24 ) );
static_assert( DualJumpAttackJK3MP( 7, LS_READY, 1, 0, true, true, 0, false, 25 ) );
static_assert( BackflipMP( 7, 2, true, false, 0, 40 ) );
static_assert( !BackflipMP( 7, 1, true, false, 0, 40 ) );
static_assert( !BackflipMP( 7, 2, true, false, 0, 41 ) );
static_assert( !BackflipMP( 7, 2, true, true, 0, 40 ) );
static_assert( KataForInputMP( 5, LS_S_T2B, false, true, true, 0, 0, 0, 50 ) == LS_A1_SPECIAL );
static_assert( KataForInputMP( 4, LS_READY, false, true, true, 0, 0, 0, 50 ) == LS_A3_SPECIAL );
static_assert( KataForInputMP( 6, LS_READY, false, true, true, 0, 0, -1, 50 ) == LS_DUAL_SPIN_PROTECT );
static_assert( KataForInputMP( 7, LS_READY, false, true, true, 0, 0, 0, 50 ) == LS_STAFF_SOULCAL );
static_assert( KataForInputMP( 7, LS_READY, false, true, true, 1, 0, 0, 50 ) == LS_NONE );
static_assert( KataForInputMP( 7, LS_READY, false, true, true, 0, 0, 0, 49 ) == LS_NONE );
static_assert( KataForInputMP( 1, LS_READY, true, true, true, 0, 0, 0, 50 ) == LS_NONE );
static_assert( KickForInputMP( 0, 0, true, false, 0, 0, false ) == LS_NONE );
static_assert( KickForInputMP( 127, -10, true, false, 0, 0, false ) == LS_KICK_L );
static_assert( KickForInputMP( 0, 127, false, false, 65, -128, true ) == LS_KICK_R_AIR );
static_assert( KickForInputMP( -1, 0, false, false, 64, -128, true ) == LS_NONE );
static_assert( KickForInputMP( -1, 0, false, false, 64, -128, false ) == LS_KICK_B );
static_assert( KickForInputMP( -1, 0, false, false, 129, -193, false ) == LS_NONE );
static_assert( KickForInputMP( 1, 0, false, false, 129, -192, false ) == LS_KICK_F_AIR );
static_assert( !HeldMoveAllowedMP( LS_KICK_F, 1, false ) );
static_assert( HeldMoveAllowedMP( LS_KICK_F_AIR, 7, true ) );
static_assert( HeldMoveAllowedMP( LS_STABDOWN_DUAL, 6, true ) );
static_assert( LockSaberAnglesMP( LS_STABDOWN_STAFF, 799, false ) );
static_assert( !LockSaberAnglesMP( LS_STABDOWN_STAFF, 800, false ) );
static_assert( FlipTurnMP( LS_A_FLIP_SLASH, 901 ) && !FlipTurnMP( LS_A_FLIP_SLASH, 1600 ) );
}
