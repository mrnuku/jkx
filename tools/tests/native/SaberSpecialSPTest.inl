// Copyright (C) 2026 JKX
#include "../../../src/game/jkx/jk3sp/weapon/Special.h"

namespace jkx {
static_assert( SpecialCostJK3SP( false, true ) == 50 && SpecialCostJK3SP( false, false ) == 0 );
static_assert( SpecialCostJK3SP( true, false ) == 25 && SpecialCostJK3SP( true, false, true ) == 10 );
static_assert( SecondarySaberJK3SP( true, false, 1, 0, 0, 3 ) );
static_assert( !SecondarySaberJK3SP( false, false, 2, 1, 0, 1 ) );
static_assert( SecondarySaberJK3SP( false, false, 2, 1, 2, 1 ) );
static_assert( JumpForwardJK3SP( false, false, false, false, true, 50 ) );
static_assert( !JumpForwardJK3SP( false, false, false, false, false, 50 ) );
static_assert( !JumpForwardJK3SP( false, false, false, false, true, 51 ) );
static_assert( JumpForwardJK3SP( true, true, false, false, false, 250 ) );
static_assert( StabAdvanceJK3SP( LS_STABDOWN, 300 ) && !StabAdvanceJK3SP( LS_STABDOWN_DUAL, 900 ) );
static_assert( !StabAdvanceJK3SP( LS_STABDOWN_STAFF, 400 ) && StabAdvanceJK3SP( LS_STABDOWN_STAFF, 949 ) );
static_assert( !BackflipLaunchJK3SP( 399, 900 ) && BackflipLaunchJK3SP( 400, 801 ) &&
			   !BackflipLaunchJK3SP( 400, 800 ) );
static_assert( InvertedWindowJK3SP( 400, 1000 ) && !InvertedWindowJK3SP( 601, 1000 ) );
static_assert( !PullRangeJK3SP( true, 191 ) && PullRangeJK3SP( true, 384 ) && !PullRangeJK3SP( true, 385 ) );
static_assert( PullRangeJK3SP( false, 512 ) && !PullRangeJK3SP( false, 513 ) );
static_assert( KickAxisJK3SP( 0.5f, 0.6f ) == LS_NONE && KickAxisJK3SP( 0.49f, -0.6f ) == LS_KICK_L );
static_assert( MultiKickJK3SP( 1, 1, 0, 0, 0 ) == LS_KICK_BF && MultiKickJK3SP( 0, 0, 1, 1, 0 ) == LS_KICK_RL );
static_assert( MultiKickJK3SP( 1, 1, 1, 0, 0 ) == LS_KICK_S && MultiKickJK3SP( 0, 0, 0, 0, 2 ) == LS_KICK_S );
static_assert( AirKickJK3SP( LS_KICK_R, false, false, false, 65, -128 ) == LS_KICK_R_AIR );
static_assert( AirKickJK3SP( LS_KICK_R, false, false, false, 64, -128 ) == LS_KICK_R );
static_assert( AirKickJK3SP( LS_KICK_B, false, false, true, 129, -200 ) == LS_NONE );
static_assert( AirKickJK3SP( LS_KICK_B, true, true, false, 0, 0 ) == LS_KICK_B_AIR );
}
