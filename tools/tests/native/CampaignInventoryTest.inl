// Copyright (C) 2026 JKX
#include "src/game/jkx/entity/HealthPickup.h"

static_assert( jkx::HealthPickupAmount( 50, 100, 20, 7 ) == 7 );
static_assert( jkx::HealthPickupAmount( 50, 100, 20, 0 ) == 20 );
static_assert( jkx::HealthPickupAmount( 50, 100, 25, 0 ) == 25 );
static_assert( jkx::HealthPickupAmount( 50, 100, 25, -5 ) == -5 );
static_assert( jkx::HealthPickupAmount( 90, 100, 25, 100 ) == 10 );
static_assert( jkx::HealthPickupAmount( 100, 100, 20, 7 ) == 0 );

#include "src/game/jkx/sp/Inventory.h"
#include "src/game/jkx/sp/ClassDamage.h"

// The shield cap is the active handicap, not the Q4 armor maximum.
static_assert( jkx::ArmorPickupAmount( 48, 50, 25 ) == 2 );
static_assert( jkx::ArmorPickupAmount( 50, 50, 25 ) == 0 );

static_assert( jkx::ForceCrystalGain( 0, 100 ) == 100 );
static_assert( jkx::ForceCrystalGain( 50, 100 ) == 75 );
static_assert( jkx::ForceCrystalGain( 99, 100, 1 ) == 1 );
static_assert( jkx::ForceCrystalGain( 100, 100, 1 ) == 25 );
static_assert( jkx::ForceCrystalGain( 60, 100, -5 ) == -5 );
static_assert( jkx::ForceCrystalGain( 60, 100, -500 ) == -500 );
static_assert( jkx::ForceCrystalGain( 100, 100, -5 ) == 25 );
static_assert( jkx::ForceCrystalGain( 175, 1 ) == 25 );
static_assert( jkx::ForceCrystalGain( 190, 100 ) == 10 );
static_assert( jkx::ForceCrystalGain( 200, 100 ) == 0 );
static_assert( jkx::ForceCrystalGain( 60, 2147483647 ) == 65 );
static_assert( jkx::ForceCrystalGain( 0, 100, 0, 0 ) == 0 );
static_assert( jkx::ForceCrystalGain( 0, 100, 0, 10 ) == 20 );
static_assert( jkx::ForceCrystalGain( 79, 100, 0, 80 ) == 26 );
static_assert( jkx::ForceCrystalGain( 80, 1, 0, 80 ) == 25 );
static_assert( jkx::ForceCrystalGain( 159, 100, 0, 80 ) == 1 );
static_assert( jkx::ForceCrystalGain( 160, 100, 0, 80 ) == 0 );

static_assert( jkx::PickupActorSP( 1, false, false ) );
static_assert( !jkx::PickupActorSP( 0, false, false ) );
static_assert( !jkx::PickupActorSP( 100, true, false ) );
static_assert( !jkx::PickupActorSP( 100, false, true ) );
static_assert( jkx::HoldableRoomSP( 4 ) );
static_assert( !jkx::HoldableRoomSP( 5 ) && !jkx::HoldableRoomSP( 6 ) );

static_assert( jkx::AcceptSecurityKey( 4 ) && !jkx::AcceptSecurityKey( 5 ) );
static_assert( jkx::SECURITY_KEY_BYTES == 24 );
static_assert( jkx::FreeSecurityKeySlot( { } ) == 0 );
static_assert( jkx::FreeSecurityKeySlot( { "A", "", "B", "", "C" } ) == 1 );
static_assert( jkx::FreeSecurityKeySlot( { "A", "A", "B", "C", "" } ) == 4 );
static_assert( jkx::FreeSecurityKeySlot( { "A", "A", "B", "C", "D" } ) == -1 );
static_assert( jkx::BatteryTransfer( 0, jkx::BatteryPickupQuantity( 1000, 0 ) ) == 1000 );
static_assert( jkx::BatteryTransfer( 2400, 1000 ) == 100 );
static_assert( jkx::BatteryTransfer( 2400 + jkx::BatteryTransfer( 2400, 1000 ), 1000 ) == 0 );
static_assert( jkx::BatteryTransfer( 2400, jkx::BatteryPickupQuantity( 1000, 25 ) ) == 25 );
static_assert( jkx::BatteryTransfer( 2499, 1000 ) == 1 && jkx::BatteryTransfer( 2500, 1000 ) == 0 );
static_assert( jkx::BatteryTransfer( 100, 1000 ) == 1000 && jkx::BatteryTransfer( 0, 0 ) == 0 );
static_assert( jkx::GonkReserve( 0 ) == 2000 && jkx::GonkReserve( 1 ) == 1875 );
static_assert( jkx::GonkReserve( 2 ) == 1250 && jkx::GonkReserve( 3 ) == 1250 );


#include "src/game/jkx/sp/NPCInventory.h"

static_assert( jkx::AmmoAfterPickupSP( 299, 300, 2147483647, false ) == 300 );
static_assert( jkx::AmmoAfterPickupSP( 300, 300, -5, false ) == -1 );
static_assert( jkx::AmmoAfterPickupSP( 50, 300, -5, false ) == 45 );
static_assert( jkx::AmmoAfterPickupSP( 4, 10, -5, false ) == 0 );
static_assert( jkx::AmmoAfterPickupSP( -1, 10, 5, false ) == -1 );
static_assert( jkx::AmmoAfterPickupSP( 5, 5, 3, true ) == 5 );
static_assert( jkx::AmmoAfterPickupSP( 5, 5, 3, false ) == -1 );
static_assert( jkx::NPCAmmoAfterPickup( jkx::weapon_t::WP_REPEATER, true, true, false, 40, 50, -12 ) == 28 );
static_assert( jkx::NPCAmmoAfterPickup( jkx::weapon_t::WP_REPEATER, true, false, false, 40, 50, -12 ) == 90 );
static_assert( jkx::NPCAmmoAfterPickup( jkx::weapon_t::WP_REPEATER, true, false, true, 40, 50, -12 ) == 28 );

static_assert( jkx::PickupQuantitySP( false, false, 10, 4 ) == 10 );
static_assert( jkx::PickupQuantitySP( false, false, 0, 4 ) == 50 );
static_assert( jkx::PickupQuantitySP( false, true, 50, 0 ) == 0 );
static_assert( jkx::PickupQuantitySP( false, true, 50, 4 ) == 4 );
static_assert( jkx::PickupQuantitySP( true, false, 3, 0 ) == 3 );
static_assert( jkx::PickupQuantitySP( true, false, 3, 1 ) == 1 );

static_assert( jkx::NPCAmmoMax( jkx::weapon_t::WP_MELEE ) == 300 );
static_assert( jkx::NPCAmmo( jkx::weapon_t::WP_NONE ).key == nullptr );
static_assert( !jkx::AmmoGrantsWeapon( jkx::weapon_t::WP_MELEE ) );
static_assert( jkx::NPCAmmoAfterPickup( jkx::weapon_t::WP_DISRUPTOR, false, true, false, 100, 100, 0 ) == 200 );
static_assert( jkx::NPCAmmoAfterPickup( jkx::weapon_t::WP_DISRUPTOR, false, true, false, 300, 100, 0 ) == -1 );
static_assert( jkx::NPCAmmoAfterPickup( jkx::weapon_t::WP_BLASTER, true, false, false, 300, 10, 1 ) == -1 );
static_assert( jkx::NPCAmmoAfterPickup( jkx::weapon_t::WP_BLASTER, false, false, false, 300, 10, 1 ) == 300 );
static_assert( jkx::NPCAmmoAfterPickup( jkx::weapon_t::WP_BLASTER, true, false, false, 100, 10, 1 ) == 110 );
static_assert( jkx::NPCAmmoAfterPickup( jkx::weapon_t::WP_BLASTER, true, false, false, 100, 10, 1, 103 ) == 103 );
static_assert( jkx::NPCAmmoAfterPickup( jkx::weapon_t::WP_BLASTER, false, true, false, 0, 10, 0, 0 ) == -1 );
static_assert( jkx::NPCAmmoAfterPickup( jkx::weapon_t::WP_BLASTER, false, false, false, 0, 10, 0, 0 ) == 0 );
static_assert( jkx::NPCAmmoAfterPickup( jkx::weapon_t::WP_BLASTER, true, false, true, 100, 10, 1 ) == 101 );
static_assert( jkx::NPCAmmoAfterPickup( jkx::weapon_t::WP_FLECHETTE, false, true, false, 390, 50, 5 ) == 395 );
static_assert( jkx::NPCAmmoAfterPickup( jkx::weapon_t::WP_REPEATER, false, true, false, 390, 50, 2147483647 ) == 400 );
static_assert( jkx::NPCAmmoAfterPickup( jkx::weapon_t::WP_TRIP_MINE, false, true, false, 5, 3, 0 ) == 5 );
static_assert( jkx::NPCAmmoAfterPickup( jkx::weapon_t::WP_TRIP_MINE, true, true, false, 5, 3, 0 ) == -1 );
static_assert( jkx::NPCAmmoAfterPickup( jkx::weapon_t::WP_ROCKET_LAUNCHER, false, true, false, 10, 3, 0 ) == -1 );
static_assert( jkx::NPCAmmoAfterPickup( jkx::weapon_t::WP_STUN_BATON, false, false, false, 0, 50, 0 ) == 0 );
