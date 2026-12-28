// Copyright (C) 2026 JKX
#include "../../../src/game/jkx/weapon/WeaponMedia.h"

static constexpr bool CampaignPickupMedia( bool academy ) {
	using weapon = jkx::weapon_t;
	return jkx::PickupWeaponMediaSP( weapon::WP_THERMAL, true, academy ) &&
		   jkx::PickupWeaponMediaSP( weapon::WP_TRIP_MINE, true, academy ) &&
		   jkx::PickupWeaponMediaSP( weapon::WP_DET_PACK, true, academy ) &&
		   !jkx::PickupWeaponMediaSP( weapon::WP_ROCKET_LAUNCHER, true, academy ) &&
		   jkx::PickupWeaponMediaSP( weapon::WP_ROCKET_LAUNCHER, false, academy ) &&
		   !jkx::PickupWeaponMediaSP( weapon::WP_NONE, false, academy ) &&
		   jkx::PickupWeaponMediaSP( weapon::WP_CONCUSSION, false, academy ) == academy;
}

static_assert( CampaignPickupMedia( false ) && CampaignPickupMedia( true ) );
static_assert( jkx::ChargeMaterial( jkx::weapon_t::WP_BRYAR_PISTOL ) != nullptr );
static_assert( jkx::ChargeMaterial( jkx::weapon_t::WP_BLASTER_PISTOL ) != nullptr );
static_assert( jkx::ChargeMaterial( jkx::weapon_t::WP_DEMP2 ) != nullptr );
static_assert( jkx::ChargeMaterial( jkx::weapon_t::WP_BOWCASTER ) != nullptr );
static_assert( jkx::ChargeMaterial( jkx::weapon_t::WP_BLASTER ) == nullptr );
