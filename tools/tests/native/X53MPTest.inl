#include "src/game/jkx/jk3mp/ai/Beast.h"
#include "src/game/jkx/jk3mp/ai/Perception.h"

namespace {
static_assert( jkx::BeastLimbEventJK3MP( jkx::HL_WAIST, 200, false ) );
static_assert( jkx::BeastLimbEventJK3MP( jkx::HL_HEAD, 8, false ) );
static_assert( !jkx::BeastLimbEventJK3MP( jkx::HL_HEAD, 8, true ) );
static_assert( !jkx::BeastLimbEventJK3MP( jkx::HL_LEG_RT, 192, false ) );
static_assert( !jkx::BeastLimbEventJK3MP( jkx::HL_HAND_LT, 200, false ) );
static_assert( !jkx::BeastLimbEventJK3MP( jkx::HL_NONE, 8, false ) );
static_assert( jkx::BeastLimbLiftJK3MP( jkx::HL_HEAD ) == 10 && jkx::BeastLimbLiftJK3MP( jkx::HL_WAIST ) == 10 );
static_assert( jkx::BeastLimbLiftJK3MP( jkx::HL_ARM_LT ) == 0 );
static_assert( jkx::DropDeadEnemyJK3MP( true, false ) );
static_assert( !jkx::DropDeadEnemyJK3MP( true, true ) );
static_assert( !jkx::DropDeadEnemyJK3MP( false, false ) );
static_assert( !jkx::BeastLostEnemyJK3( 11000, 1000, 10000 ) );
static_assert( jkx::BeastLostEnemyJK3( 11001, 1000, 10000 ) );
static_assert( jkx::BeastPursueJK3MP( true, false, true ) );
static_assert( !jkx::BeastPursueJK3MP( true, true, true ) );
static_assert( !jkx::BeastPursueJK3MP( false, false, true ) );
static_assert( jkx::BeastPursueJK3MP( false, true, false ) );
static_assert( jkx::BeastCutJK3MP( true, true, false, 0 ) );
static_assert( !jkx::BeastCutJK3MP( true, false, false, -10 ) );
static_assert( jkx::BeastCutJK3MP( false, false, false, -10 ) );
static_assert( !jkx::BeastCutJK3MP( false, false, true, -10 ) );
static_assert( !jkx::BeastCutJK3MP( false, false, false, 1 ) );
static_assert( jkx::RancorStrikeJK3MP( true, false, false, false ).clip[ 11 ] == '3' );
static_assert( jkx::WampaStrikeJK3MP( true, true, false ).clip[ 11 ] == '2' );
}
