// Copyright (C) 2026 JKX
#include "../../../src/game/jkx/jk3sp/ai/Specialist.h"
#include "../../../src/game/jkx/sp/ai/Perception.h"

static_assert( jkx::ControlledTurretSP( false, 0, true, true ) );
static_assert( !jkx::ControlledTurretSP( true, 0, false, false ) );
static_assert( !jkx::ControlledTurretSP( true, 10, true, false ) );
static_assert( !jkx::ControlledTurretSP( true, 10, false, true ) );
static_assert( jkx::ControlledTurretSP( true, 10, false, false ) );
static_assert( jkx::CivilianRestartJK3( false, true, false, 300 * 300 ) );
static_assert( jkx::CivilianRestartJK3( true, false, false, 300 * 300 ) );
static_assert( !jkx::CivilianRestartJK3( true, true, false, 100 ) );
static_assert( !jkx::CivilianRestartJK3( true, true, true, 128 * 128 ) );
static_assert( jkx::CivilianRestartJK3( true, true, true, 128 * 128 - 1 ) );
static_assert( !jkx::KothosBlockedJK3( 1500, 500 ) && jkx::KothosBlockedJK3( 1501, 500 ) );
static_assert( jkx::TwinDefenseJK3( 3 ) == jkx::twinDefense_t::Push );
static_assert( jkx::TwinDefenseJK3( 4 ) == jkx::twinDefense_t::Drain );
static_assert( jkx::TwinDefenseJK3( 6 ) == jkx::twinDefense_t::Grip );
static_assert( jkx::TwinDefenseJK3( 7 ) == jkx::twinDefense_t::Grip );
static_assert( jkx::TwinDefenseJK3( 8 ) == jkx::twinDefense_t::Lightning );
static_assert( jkx::TwinWeaponTimeJK3( true, 0, 2000 ) == 5000 );
static_assert( jkx::TwinWeaponTimeJK3( false, 2, 0 ) == 3000 );

static_assert( jkx::PreTeamWeaponJK3( jkx::weapon_t::WP_TUSKEN_RIFLE ) );
static_assert( jkx::PreTeamWeaponJK3( jkx::weapon_t::WP_TUSKEN_STAFF ) );
static_assert( jkx::PreTeamWeaponJK3( jkx::weapon_t::WP_NOGHRI_STICK ) );
static_assert( !jkx::PreTeamWeaponJK3( jkx::weapon_t::WP_DISRUPTOR ) );
static_assert( jkx::PreMarchClassJK3( "reborn", jkx::weapon_t::WP_MELEE ) );
static_assert( !jkx::PreMarchClassJK3( "reborn", jkx::weapon_t::WP_BLASTER ) );
static_assert( jkx::PreMarchClassJK3( "BobaFett", jkx::weapon_t::WP_NONE ) );
static_assert( jkx::PreMarchClassJK3( "howler", jkx::weapon_t::WP_MELEE ) );
static_assert( jkx::PreMarchClassJK3( "rockettrooper", jkx::weapon_t::WP_BLASTER ) );
static_assert( !jkx::PreMarchClassJK3( "stormtrooper", jkx::weapon_t::WP_ROCKET_LAUNCHER ) );
static_assert( !jkx::PreMarchClassJK3( "tusken", jkx::weapon_t::WP_TUSKEN_STAFF ) );
