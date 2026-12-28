// Copyright (C) 2026 JKX
#include "../../../src/game/jkx/jk3mp/SaberNPC.h"
#include "../../../src/game/jkx/jk3sp/weapon/SaberNPC.h"

static_assert( jkx::NPCSaberNextJK3MP( jkx::LS_T1_BR__R, false, jkx::LS_A_R2L, jkx::LS_R_L2R ) == jkx::LS_A_R2L );
static_assert( jkx::NPCSaberNextJK3MP( jkx::LS_T1_BL__L, true, jkx::LS_A_L2R, jkx::LS_R_R2L ) == jkx::LS_READY );
static_assert( jkx::NPCSaberIntentJK3MP( jkx::LS_S_R2L ) == jkx::LS_A_R2L );
static_assert( jkx::NPCSaberIntentJK3MP( jkx::LS_S_T2B ) == jkx::LS_A_T2B );
static_assert( jkx::NPCSaberIntentJK3MP( jkx::LS_DUAL_FB ) == jkx::LS_DUAL_FB );
static_assert( jkx::NPCSaberCanAttackJK3MP( 6, 0, true ) );
static_assert( !jkx::NPCSaberCanAttackJK3MP( 6, 1, true ) );
static_assert( !jkx::NPCSaberCanAttackJK3MP( 7, 0, true ) );
static_assert( jkx::NPCHeldBladeJK3MP( 8, 0, true, true ) );
static_assert( !jkx::NPCHeldBladeJK3MP( 0, 0, true, true ) );
static_assert( !jkx::NPCHeldBladeJK3MP( 1, 0, true, false ) );
static_assert( jkx::NPCHeldBladeJK3MP( 1, 1, false, true ) );
static_assert( !jkx::NPCHeldBladeJK3MP( 8, 1, false, true ) );
static_assert( !jkx::NPCHeldBladeJK3MP( 1, 1, false, false ) );
static_assert( jkx::NPCHeldBladeJK3MP( 0, 1, false, false ) );
static_assert( !jkx::NPCHeldBladeJK3MP( 0, 2, false, false ) );
static_assert( jkx::NPCMirrorOpeningJK3SP( jkx::LS_S_L2R ) );
static_assert( !jkx::NPCMirrorOpeningJK3SP( jkx::LS_A_L2R ) );
