// Copyright (C) 2026 JKX
#include "src/game/jkx/jk3mp/ai/Infantry.h"
#include "src/game/jkx/ai/Attack.h"

namespace {
static_assert( jkx::AdjustAimJK3MP( 2, 2, 3 ) == 3 );
static_assert( jkx::AdjustAimJK3MP( -2, 1, 3 ) == -1 );
static_assert( jkx::AdjustAimJK3MP( -30, -1, 3 ) == -30 );
static_assert( jkx::InfantryLaneJK3MP( jkx::weapon_t::WP_BLASTER ) == 2 );
static_assert( jkx::InfantryLaneJK3MP( jkx::weapon_t::WP_BLASTER_PISTOL ) == 0 );
static_assert( jkx::InfantryChestJK3MP( 40, false ) == 8 );
static_assert( jkx::InfantryChestJK3MP( 40, true ) == 0 );
static_assert( jkx::DuelFireJK3MP( true, jkx::weapon_t::WP_SABER, jkx::weapon_t::WP_SABER ) );
static_assert( !jkx::EmplacedAttackJK3MP( true, true, true, false, false, false ) );
static_assert( jkx::EmplacedAttackJK3MP( false, true, false, true, true, false ) );
static_assert( !jkx::EmplacedAttackJK3MP( false, true, true, false, false, true ) );
static_assert( !jkx::EmplacedAttackJK3MP( false, false, true, false, true, false ) );
static_assert( !jkx::EmplacedAttackJK3MP( false, false, true, true, false, false ) );
static_assert( jkx::EmplacedAttackJK3MP( false, false, true, false, false, false ) );
static_assert( jkx::EmplacedShotTimeJK3MP( { 1, 100, 800 }, { 1, 1, 700 }, 100, 0 ) == 450 );
static_assert( jkx::EmplacedShotTimeJK3MP( { 1, 100, 800 }, { 1, 1, 700 }, 100, 1 ) == 400 );
static_assert( jkx::EmplacedShotTimeJK3MP( { 1, 100, 800 }, { 1, 1, 700 }, 100, 2 ) == 300 );
static_assert( jkx::EmplacedShotTimeJK3MP( { 0, 800, 800 }, { 1, 1, 700 }, 100, 2 ) == 800 );
static_assert( !jkx::DuelFireJK3MP( false, jkx::weapon_t::WP_SABER, jkx::weapon_t::WP_SABER ) );
static_assert( !jkx::DuelFireJK3MP( true, jkx::weapon_t::WP_SABER, jkx::weapon_t::WP_BLASTER ) );
static_assert( !jkx::SearchFiresJK3MP( true, false ) );
static_assert( jkx::SearchFiresJK3MP( false, false ) );
static_assert( jkx::SearchFiresJK3MP( true, true ) );
static_assert( jkx::TrackScaleJK3MP( 64, 32, true, 0.49f ) == 0 );
static_assert( jkx::TrackScaleJK3MP( 64, 32, true, 0.5f ) == 0.375f * 33 / 64 );
static_assert( jkx::TrackScaleJK3MP( 64, 32, false, 0 ) == 0.5f * 33 / 64 );
static_assert( jkx::TrackScaleJK3MP( 0, 0, false, 0 ) == 0 );
static_assert( jkx::NPCCheckAttack( 2, 0.5f, 0.25f, 100, 100 ) );
static_assert( !jkx::NPCCheckAttack( 2, 0.5f, 0.25f, 99, 100 ) );
}
