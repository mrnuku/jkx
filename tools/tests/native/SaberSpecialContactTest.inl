// Copyright (C) 2026 JKX
#include "src/game/jkx/jk3/weapon/SpecialContactPolicy.h"

namespace jkx {
static_assert( KickWindowsJK3( kickPose_t::HILT, 249, 250, false, true, true ) == 0 );
static_assert( KickWindowsJK3( kickPose_t::HILT, 250, 250, true, true, true ) == 1 );
static_assert( KickWindowsJK3( kickPose_t::AIR_FRONT, 100, 499, false, true, false ) == 0 );
static_assert( KickWindowsJK3( kickPose_t::AIR_FRONT, 100, 250, true, true, false ) == 1 );
static_assert( KickWindowsJK3( kickPose_t::AIR_BACK, 100, 400, false, true, true ) == 1 );
static_assert( KickWindowsJK3( kickPose_t::AIR_LEFT, 149, 300, false, true, false ) == 0 );
static_assert( KickWindowsJK3( kickPose_t::AIR_LEFT, 150, 300, false, true, false ) == 1 );
static_assert( KickWindowsJK3( kickPose_t::RL, 120, 25, true, true, true ) == 1 );
static_assert( KickWindowsJK3( kickPose_t::RL, 120, 25, true, true, false ) == 2 );
static_assert( KickWindowsJK3( kickPose_t::RL, 120, 25, false, true, true ) == 0 );
static_assert( KickWindowsJK3( kickPose_t::RL, 350, 25, false, true, true ) == 2 );
static_assert( KickWindowsJK3( kickPose_t::SPIN, 500, 300, true, false, true ) == 1 );
static_assert( KickWindowsJK3( kickPose_t::SPIN, 500, 300, true, true, true ) == 0 );
static_assert( KickWindowsJK3( kickPose_t::BF, 849, 300, false, true, false ) == 1 );
static_assert( KickWindowsJK3( kickPose_t::BF, 850, 300, false, true, false ) == 0 );
static_assert( KickWindowsJK3( kickPose_t::BF, 1400, 100, true, true, false ) == 1 );
static_assert( KickWindowsJK3( kickPose_t::BUTTERFLY_LEFT, 1100, 100, false, true, true ) == 3 );
static_assert( KickWindowsJK3( kickPose_t::BUTTERFLY_LEFT, 1100, 100, true, true, true ) == 0 );
static_assert( KickWindowsJK3( kickPose_t::CART_LEFT, 355, 500, false, true, true ) == 3 );
static_assert( KickWindowsJK3( kickPose_t::BACKFLIP, 901, 300, false, true, true ) == 0 );
static_assert( KickLeftJK3( kickPose_t::AIR_RIGHT, false, false ) &&
			   !KickLeftJK3( kickPose_t::AIR_RIGHT, true, false ) );
static_assert( KickLeftJK3( kickPose_t::BUTTERFLY_FL, false, true ) &&
			   !KickLeftJK3( kickPose_t::BUTTERFLY_FR, false, true ) );
static_assert( KickStrongJK3( kickPose_t::GETUP, false ) && !KickStrongJK3( kickPose_t::GETUP, true ) );
static_assert( GrapplePairJK3( false, 1 ) == 2 && GrapplePairJK3( false, -1 ) == 3 && GrapplePairJK3( false, 0 ) == 1 );
static_assert( GrapplePairJK3( true, 1 ) == 1 && GrapplePairJK3( true, -1 ) == 2 && !GrapplePairJK3( true, 0 ) );
static_assert( GrappleHeightJK3( false, 8 ) && !GrappleHeightJK3( false, -8.1f ) );
static_assert( GrappleHeightJK3( true, -3.99f ) && !GrappleHeightJK3( true, 4 ) );
static_assert( !GrappleBeatMP( 1, 0, 3400 ) && GrappleBeatMP( 1, 0, 3399 ) == 10 );
static_assert( GrappleBeatMP( 1, 1, 2549 ) == 10 && GrappleBeatMP( 1, 2, 1299 ) == 30 );
static_assert( GrappleBeatMP( 2, 0, 3199 ) == 20 && GrappleBeatMP( 2, 1, 1999 ) == -1 );
static_assert( !GrappleBeatMP( 2, 2, 1000 ) && GrappleBeatMP( 2, 2, 999 ) == 30 );
static_assert( GrappleBeatSP( 1, 1150 ).minimum == 5 && !GrappleBeatSP( 1, 1050 ).time );
static_assert( GrappleBeatSP( 2, 3550 ).lethal && !GrappleBeatSP( 3, 1650 ).lethal );
static_assert( GrappleBeatSP( 4, 100 ).lethal && !GrappleBeatSP( 4, 101 ).time );
static_assert( GrappleBeatSP( 1, 0 ).lethal && !GrappleBeatSP( 1, -1 ).time );
} // namespace jkx
