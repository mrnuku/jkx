// Copyright (C) 2026 JKX
#include "../../../src/game/jkx/jk3/weapon/SaberNPC.h"

static_assert( jkx::NPCSaberNextJK3MP( jkx::LS_S_T2B, false, jkx::LS_A_T2B, jkx::LS_READY ) == jkx::LS_A_T2B );
static_assert( jkx::NPCSaberNextJK3MP( jkx::LS_A_T2B, false, jkx::LS_A_T2B, jkx::LS_R_T2B ) == jkx::LS_R_T2B );
static_assert( jkx::NPCSaberNextJK3MP( jkx::LS_S_TL2BR, true, jkx::LS_A_TL2BR, jkx::LS_A_TL2BR ) == jkx::LS_READY );
static_assert( !jkx::NPCSaberAcceptJK3MP( jkx::LS_S_T2B, jkx::LS_S_T2B, false, jkx::LS_A_T2B ) );
static_assert( jkx::NPCSaberAcceptJK3MP( jkx::LS_S_T2B, jkx::LS_A_T2B, false, jkx::LS_A_T2B ) );
static_assert( jkx::NPCSaberAcceptJK3MP( jkx::LS_A_T2B, jkx::LS_B1_T_, true, jkx::LS_R_T2B ) );
