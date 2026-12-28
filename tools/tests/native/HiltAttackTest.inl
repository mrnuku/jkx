// Copyright (C) 2026 JKX
#include "src/game/jkx/jk3/weapon/HiltAttack.h"
#include <string.h>

static_assert( jkx::HiltAttackChoiceJK3( -1, -1 ) == -1 );
static_assert( jkx::HiltAttackChoiceJK3( -1, jkx::LS_NONE ) == jkx::LS_NONE );
static_assert( jkx::HiltAttackChoiceJK3( jkx::LS_NONE, jkx::LS_A_BACKFLIP_ATK ) == jkx::LS_A_BACKFLIP_ATK );
static_assert( jkx::HiltAttackChoiceJK3( jkx::LS_A_LUNGE, jkx::LS_SPINATTACK_DUAL ) == jkx::LS_A_LUNGE );

static bool CheckHiltAttackNames( ) {
	using namespace jkx;
	return HiltMoveNameJK3( "LS_A_T2B", strcmp ) == LS_A_T2B &&
		   HiltMoveNameJK3( "LS_ROLL_STAB", strcmp ) == LS_ROLL_STAB &&
		   HiltMoveNameJK3( "LS_JUMPATTACK_STAFF_RIGHT", strcmp ) == LS_JUMPATTACK_STAFF_RIGHT &&
		   HiltMoveNameJK3( "LS_NONE", strcmp ) == LS_NONE && HiltMoveNameJK3( "LS_READY", strcmp ) == -1 &&
		   HiltMoveNameJK3( "12", strcmp ) == -1;
}
