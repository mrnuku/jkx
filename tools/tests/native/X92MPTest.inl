// Copyright (C) 2026 JKX
#include "src/game/jkx/jk3mp/ai/JediAttack.h"
#include "src/game/jkx/jk3mp/ai/JediDefense.h"
#include "src/game/jkx/jk3mp/ai/JediPower.h"
#include "src/game/jkx/jk3mp/SaberContact.h"
#include "src/game/jkx/movement/Wall.h"

static_assert( jkx::JediRequestCutJK3MP( jk2::jediAttack_t::PRESS_LOCK, false, true ) );
static_assert( jkx::JediRequestCutJK3MP( jk2::jediAttack_t::COUNTER, false, true ) );
static_assert( !jkx::JediRequestCutJK3MP( jk2::jediAttack_t::CUT, false, true ) );
static_assert( jkx::JediRequestCutJK3MP( jk2::jediAttack_t::CUT, false, false ) );
static_assert( jkx::JediPowerReserveJK3MP( jkx::forceLoadout_t::Grip, 2, 0, 0, 0, true ) );
static_assert( !jkx::JediPowerReserveJK3MP( jkx::forceLoadout_t::Grip, 2, 0, 0, 0, false ) );
static_assert( jkx::JediPowerReserveJK3MP( jkx::forceLoadout_t::Drain, 2, 5, 20, 0, true ) );
static_assert( jkx::SaberAttackContactJK3MP( jkx::LS_ROLL_STAB ) );
static_assert( jkx::SaberAttackContactJK3MP( jkx::LS_HILT_BASH ) );
static_assert( !jkx::SaberAttackContactJK3MP( jkx::LS_PARRY_UP ) );
static_assert( jkx::JediLateBlockJK3MP( 4, jk2::jediEvade_t::NONE, false, false ) );
static_assert( jkx::JediLateBlockJK3MP( 12, jk2::jediEvade_t::NONE, false, false ) );
static_assert( !jkx::JediLateBlockJK3MP( 13, jk2::jediEvade_t::NONE, false, false ) );
static_assert( jkx::JediLateBlockJK3MP( 100, jk2::jediEvade_t::BLOCK, false, false ) );
static_assert( !jkx::JediLateBlockJK3MP( 4, jk2::jediEvade_t::NONE, false, true ) );
static_assert( !jkx::JediLateBlockJK3MP( 4, jk2::jediEvade_t::NONE, true, false ) );
static_assert( jkx::JediFlipResponseJK3MP( true ) == jk2::jediDefense_t::CARTWHEEL );
static_assert( jkx::JediFlipResponseJK3MP( false ) == jk2::jediDefense_t::OTHER );
static_assert( jkx::JediWallReleaseJK3MP( -1, -0.5f, 401, 401 ) );
static_assert( jkx::JediWallReleaseJK3MP( 1, 0.5f, 401, 401 ) );
static_assert( !jkx::JediWallReleaseJK3MP( -1, 0.5f, 401, 401 ) );
static_assert( !jkx::JediWallReleaseJK3MP( 1, 0.5f, 400, 401 ) );
static_assert( !jkx::JediWallReleaseJK3MP( 1, 0.5f, 401, 400 ) );
static_assert( jkx::WallRunSurfaceJK3( 0.4f ) && !jkx::WallRunSurfaceJK3( 0.401f ) );
static_assert( jkx::WallRunBlockedJK3( 0.8f, -0.999f ) && !jkx::WallRunBlockedJK3( 0.8f, -0.998f ) );

static_assert( jkx::JediGuardMoveJK3MP( jkx::LS_PARRY_UR, true ) == jkx::LS_REFLECT_UR );
static_assert( jkx::JediGuardMoveJK3MP( jkx::LS_PARRY_LL, false ) == jkx::LS_PARRY_LL );
static_assert( !jkx::JediGuardCounterJK3MP( jkx::JediGuardMoveJK3MP( jkx::LS_PARRY_LL, true ) ) );
static_assert( jkx::JediBladeSampleJK3MP( true, 100, 100, 4096, 64 ) );
static_assert( !jkx::JediBladeSampleJK3MP( false, 50, 100, 0, 64 ) );
static_assert( !jkx::JediBladeSampleJK3MP( true, 0, 100, 0, 64 ) );
static_assert( !jkx::JediBladeSampleJK3MP( true, 101, 100, 0, 64 ) );
static_assert( !jkx::JediBladeSampleJK3MP( true, 50, 100, 4097, 64 ) );
