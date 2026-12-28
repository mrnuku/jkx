// Copyright (C) 2026 JKX
#include "src/game/jkx/mp/ai/BotGoal.h"
#include "src/game/jkx/mp/Pickup.h"

// The two tables do not share raw weapon ordinals after WP_STUN_BATON.
static_assert( jkx::BotGoalWeight( *jkx::FindWeaponForSlotMP( 1, false ), false ) == 3 );
static_assert( jkx::BotGoalWeight( *jkx::FindWeaponForSlotMP( 1, true ), true ) == 3 );
static_assert( jkx::BotGoalWeight( *jkx::FindWeaponForSlotMP( 2, false ), false ) == 0 );
static_assert( jkx::BotGoalWeight( *jkx::FindWeaponForSlotMP( 8, true ), true ) == 9 );
static_assert( jkx::BotGoalWeight( *jkx::FindWeaponForSlotMP( 11, false ), false ) == 3 );
static_assert( jkx::BotGoalWeight( *jkx::FindWeaponForSlotMP( 14, true ), true ) == 0 );
static_assert( jkx::BotGoalWeight( *jkx::FindItemByTagMP( jkx::arenaItemType_t::POWERUP, 12, false ), false ) == 5 );
static_assert( jkx::BotGoalWeight( *jkx::FindItemByTagMP( jkx::arenaItemType_t::POWERUP, 13, true ), true ) == 5 );
static_assert( jkx::BotGoalWeight( *jkx::FindItemByTagMP( jkx::arenaItemType_t::POWERUP, 15, true ), true ) == 2 );
static_assert( jkx::BotGoalWeight( *jkx::FindItemByTagMP( jkx::arenaItemType_t::HOLDABLE, 3, true ), true ) == 2 );
static_assert( jkx::BotGoalWeight( *jkx::FindItemByTagMP( jkx::arenaItemType_t::HOLDABLE, 4, true ), true ) == 0 );
static_assert( jkx::BotGoalWeight( *jkx::FindItemByTagMP( jkx::arenaItemType_t::AMMO, 5, false ), false ) == 3 );
static_assert( !jkx::BotHasGoalAmmo( 10 ) && jkx::BotHasGoalAmmo( 11 ) );
static_assert( jkx::BotGoalWeight( *jkx::FindItemByTagMP( jkx::arenaItemType_t::AMMO, 1, false ), false ) == 3 );
static_assert( jkx::BotGoalWeight( *jkx::FindItemByTagMP( jkx::arenaItemType_t::AMMO, 1, true ), true ) == 3 );
static_assert( !jkx::BotHasAmmoItemMP( 1, 0 ) && !jkx::BotHasAmmoItemMP( 1, 10 ) );
static_assert( jkx::BotHasAmmoItemMP( 1, 11 ) && jkx::BotHasAmmoItemMP( 1, 100 ) );
static_assert( jkx::BotHasAmmoItemMP( 1, -1 ) && !jkx::CanGrabForceAmmoMP( -1 ) );
static_assert( jkx::CanGrabForceAmmoMP( 99 ) && !jkx::CanGrabForceAmmoMP( 100 ) );
static_assert( jkx::ArenaAmmoAfterPickup( false, 0, jkx::forceAmmoMaxMP, 100, false ) == 100 );
static_assert( jkx::ArenaAmmoAfterPickup( true, 99, jkx::forceAmmoMaxMP, 10, false ) == 100 );
static_assert( jkx::BotHasAmmoItemMP( -1, 0 ) && jkx::BotHasAmmoItemMP( -1, 300 ) );
static_assert( jkx::BotIdleScore( 9, -1 ) == 0 && jkx::BotIdleScore( 9, 9999 ) == 9 );
static_assert( jkx::BotIdleScore( 9, 10000 ) == 8 && jkx::BotIdleScore( 9, 20000 ) == 7 );
