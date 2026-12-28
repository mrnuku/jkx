// Copyright (C) 2026 JKX
#include "src/game/jkx/jk3mp/ai/Beast.h"
#include "src/game/jkx/jk3mp/ai/Perception.h"
#include "src/game/jkx/mp/BodyQueue.h"
#include "src/game/jkx/mp/Throw.h"

namespace {
// A boosted linear shot and a bounced pellet can have identical speeds.
constexpr jkx::missileSpeedMP_t boostedPellet{ 400, 800, 360.0f };
constexpr jkx::missileSpeedMP_t bouncedPellet{ 400, 820, 360.0f, true };
static_assert( !boostedPellet.ForLaunch( 400, 800 ).shrapnelGravity );
static_assert( !bouncedPellet.ForLaunch( 400, 800 ).shrapnelGravity );
static_assert( bouncedPellet.ForLaunch( 400, 820 ).shrapnelGravity );
static_assert( bouncedPellet.ForLaunch( 400, 1020 ).shrapnelGravity );
static_assert( !bouncedPellet.ForLaunch( 4496, 1020 ).shrapnelGravity );
static_assert( bouncedPellet.ForLaunch( 4496, 1020 ).speed == 0.0f );
static_assert( jkx::BodyWeaponMP( 12, false, false ) && !jkx::BodyWeaponMP( 15, false, false ) );
static_assert( jkx::BodyWeaponMP( 2, false, false ) && !jkx::BodyWeaponMP( 2, true, false ) );
static_assert( jkx::BodyWeaponMP( 0, false, true ) && jkx::BodyWeaponMP( 15, false, true ) );
static_assert( jkx::BodyWeaponMP( 2, false, true ) && !jkx::BodyWeaponMP( 2, true, true ) );
static_assert( !jkx::BodyWeaponMP( 1, false, true ) && !jkx::BodyWeaponMP( 13, false, true ) );
static_assert( jkx::BodyWeaponEventMP( 4, 0, 4 ) && !jkx::BodyWeaponEventMP( 4, 0, 3 ) );
static_assert( !jkx::BodyWeaponEventMP( 4, 5, 5 ) && jkx::BodyWeaponEventMP( 4, 5, 6 ) );
static_assert( jkx::BodyRagFrameJK3MP( 20, 21 ) == -1 && jkx::BodyRagFrameJK3MP( 21, 21 ) == 19 );
static_assert( jkx::BodyRagFrameJK3MP( 1, 1 ) == -1 );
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
