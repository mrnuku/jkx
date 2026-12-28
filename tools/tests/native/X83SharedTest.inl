// Copyright (C) 2026 JKX
#include "src/game/jkx/jk3mp/ai/Group.h"
#include "src/game/jkx/ai/SquadTactics.h"

static_assert( jkx::SquadWeaponJK3MP( jkx::weapon_t::WP_MELEE ) );
static_assert( !jkx::SquadWeaponJK3MP( jkx::weapon_t::WP_STUN_BATON ) );
static_assert( !jkx::SquadWeaponJK3MP( jkx::weapon_t::WP_DISRUPTOR ) );
static_assert( jkx::SquadMoraleWeaponJK3MP( jkx::weapon_t::WP_BLASTER_PISTOL ) == jkx::weapon_t::WP_BRYAR_PISTOL );
static_assert( jkx::SquadMoraleWeaponJK3MP( jkx::weapon_t::WP_BRYAR_PISTOL ) == jkx::weapon_t::WP_NONE );
static_assert( jkx::IdleSquadJK3MP( 384 * 384, true ) );
static_assert( !jkx::IdleSquadJK3MP( 384 * 384 + 1, true ) );
static_assert( !jkx::IdleSquadJK3MP( 0, false ) );
static_assert( jkx::RecentSquadEnemyJK3MP( 8000, 1000 ) );
static_assert( !jkx::RecentSquadEnemyJK3MP( 8001, 1000 ) );
static_assert( jkx::MergeSquadsJK3MP( 15, 15 ) );
static_assert( !jkx::MergeSquadsJK3MP( 15, 16 ) );
static_assert( jkx::SquadGoalJK3MP( true, true, false ) );
static_assert( jkx::SquadGoalJK3MP( false, false, true ) );
static_assert( !jkx::SquadGoalJK3MP( false, true, true ) );
static_assert( !jkx::SquadGoalJK3MP( false, false, false ) );
static_assert( jkx::SquadContactKindJK3MP( false, false, true ) == jkx::squadContactMP_t::None );
static_assert( jkx::SquadContactKindJK3MP( true, false, true ) == jkx::squadContactMP_t::Personal );
static_assert( jkx::SquadContactKindJK3MP( false, true, false ) == jkx::squadContactMP_t::Visible );
static_assert( jkx::SquadContactKindJK3MP( true, true, true ) == jkx::squadContactMP_t::ClearShot );
static_assert( jkx::ClosestSquadBuddy( 0.99f ) );
static_assert( !jkx::ClosestSquadBuddy( 1.0f ) );
static_assert( jkx::SteadyOfficerJK3MP( jk2::RANK_LT_JG ) );
static_assert( !jkx::SteadyOfficerJK3MP( jk2::RANK_ENSIGN ) );
static_assert( !jkx::SquadPanicJK3MP( jk2::RANK_ENSIGN, true, 7 ) );
static_assert( jkx::SquadPanicJK3MP( jk2::RANK_CREWMAN, true, 0 ) );
static_assert( jkx::SquadPanicJK3MP( jk2::RANK_CREWMAN, false, 2 ) );
static_assert( !jkx::SquadPanicJK3MP( jk2::RANK_CREWMAN, false, 1 ) );
