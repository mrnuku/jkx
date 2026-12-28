// Copyright (C) 2026 JKX
#include "src/game/jkx/weapon/SaberMissile.h"
#include "src/game/jkx/jk3sp/weapon/MissileDodge.h"

namespace jkx {
static_assert( !DodgeDirectionJK3( HL_NONE, 0 ) && !DodgeDirectionJK3( HL_WAIST, 0 ) &&
			   !DodgeDirectionJK3( HL_FOOT_RT, 0 ) );
static_assert( DodgeDirectionJK3( HL_BACK_RT, 0 )[ 1 ] == 'L' && DodgeDirectionJK3( HL_CHEST_LT, 0 )[ 1 ] == 'R' );
static_assert( DodgeDirectionJK3( HL_ARM_LT, 0 )[ 0 ] == 'R' && DodgeDirectionJK3( HL_HAND_RT, 0 )[ 0 ] == 'L' );
static_assert( DodgeChoicesJK3( HL_HEAD ) == 4 && DodgeDirectionJK3( HL_HEAD, 3 )[ 0 ] == 'B' );
static_assert( DodgeChoicesJK3( HL_CHEST ) == 6 && DodgeDirectionJK3( HL_BACK, 5 )[ 0 ] == 'R' );
static_assert( IncomingBolt( 255, 256, 0.2f, 0 ) );
static_assert( !IncomingBolt( 256, 256, 1, -1 ) && !IncomingBolt( 200, 190, 1, -1 ) );
static_assert( !IncomingBolt( 32, 256, 0.19f, -1 ) && !IncomingBolt( 32, 256, 1, 0.1f ) );
static_assert( SaberParryQuadrant( false, -22, 0 ) == LS_PARRY_LR );
static_assert( SaberParryQuadrant( false, -21, -0.1f ) == LS_PARRY_UP );
static_assert( SaberParryQuadrant( true, -21, -0.1f ) == LS_PARRY_LL );
static_assert( SaberParryQuadrant( false, -5, 0.2f ) == LS_PARRY_UR );
static_assert( SaberParryQuadrant( false, -4, 0.2f ) == LS_PARRY_UP );
static_assert( SaberParryQuadrant( true, -20, 0.1f ) == LS_PARRY_LR );
static_assert( SaberParryQuadrant( true, 0, -0.2f ) == LS_PARRY_UL );
static_assert( SaberParryQuadrant( true, 1, -0.3f ) == LS_PARRY_UP );
static_assert( MissileBlockForBlock( LS_PARRY_UP ) == LS_REFLECT_UP );
static_assert( MissileBlockForBlock( LS_PARRY_UR ) == LS_REFLECT_UR );
static_assert( MissileBlockForBlock( LS_PARRY_UL ) == LS_REFLECT_UL );
static_assert( MissileBlockForBlock( LS_PARRY_LL ) == LS_REFLECT_LL );
static_assert( MissileBlockForBlock( LS_PARRY_LR ) == LS_REFLECT_LR );
static_assert( MissileBlockForBlock( LS_NONE ) == LS_NONE );
static_assert( MissileParryDelaySP( false, 1 ) == 300 && MissileParryDelaySP( true, 2 ) == 150 );
static_assert( MissileParryDelaySP( false, 3 ) == 50 && MissileParryDelaySP( true, 3 ) == 50 );
static_assert( MissileAutoBlockSP( false, 1, false, false ) && !MissileAutoBlockSP( true, 1, false, false ) );
static_assert( !MissileAutoBlockSP( true, 0, true, false ) && !MissileAutoBlockSP( true, 3, true, true ) );
static_assert( MissileAutoBlockSP( true, 1, true, false ) );
static_assert( SaberReturnSpeedMP( 100, true, true ) == 150 && SaberReturnSpeedMP( 100, true, false ) == 100 );
static_assert( SaberReturnSpeedMP( 100, false, true ) == 100 );
} // namespace jkx
