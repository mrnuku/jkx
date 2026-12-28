// Copyright (C) 2026 JKX
#include "src/game/jkx/sp/NPCFire.h"
#include "src/game/jkx/jk3sp/ai/Infantry.h"
#include "src/game/jkx/sp/script/Equipment.h"
#include "src/game/jkx/sp/vehicle/WalkerDriver.h"
#include "src/game/jkx/sp/vehicle/EmplacedPolicy.h"

static_assert( jkx::ScriptAimSP( 0.99f ) == 0 && jkx::ScriptAimSP( 1 ) == 1 );
static_assert( jkx::ScriptAimSP( 5.99f ) == 5 && jkx::ScriptAimSP( 6 ) == 0 );
static_assert( !jkx::SuppressChargeSP( true, true ) && jkx::SuppressChargeSP( true, false ) );
static_assert( !jkx::SuppressChargeSP( false, false ) );
static_assert( jkx::SparePrisonerSP( false, false, true, false, 0 ) );
static_assert( !jkx::SparePrisonerSP( true, false, true, false, 1 ) );
static_assert( !jkx::SparePrisonerSP( true, false, true, true, 0 ) );
static_assert( jkx::SparePrisonerSP( true, false, true, true, 4 ) );
static_assert( !jkx::SparePrisonerSP( true, true, false, false, 1 ) );
static_assert( jkx::SparePrisonerSP( true, false, false, false, 0 ) );
static_assert( jkx::ScriptWeaponOrderSP( "WP_BLASTER_PISTOL", false ) == -2 );
static_assert( jkx::ScriptWeaponOrderSP( "WP_BLASTER_PISTOL", true ) == 2 );
static_assert( jkx::ScriptWeaponSP( 2 ) == jkx::weapon_t::WP_BLASTER_PISTOL );
static_assert( jkx::ScriptWeaponSP( jkx::ScriptWeaponOrderSP( "WP_BRYAR_PISTOL", true ) ) ==
			   jkx::weapon_t::WP_BRYAR_PISTOL );

constexpr bool ScriptSeatOrdersSP( bool academy ) {
	const int gun  = jkx::ScriptWeaponOrderSP( "WP_EMPLACED_GUN", academy );
	const int main = jkx::ScriptWeaponOrderSP( "WP_ATST_MAIN", academy );
	const int side = jkx::ScriptWeaponOrderSP( "wp_atst_side", academy );
	return gun == int( jkx::scriptSeatWeapon_t::Emplaced ) && main == int( jkx::scriptSeatWeapon_t::Main ) &&
		   side == int( jkx::scriptSeatWeapon_t::Side ) &&
		   jkx::ScriptWeaponOrderSP( "WP_ATST_SIDE_BAD", academy ) == -2 &&
		   !jkx::ScriptSeatTagSP( jkx::ScriptWeaponOrderSP( "WP_BLASTER", academy ) ) &&
		   jkx::ScriptWeaponSP( gun ) == jkx::weapon_t::WP_NONE &&
		   jkx::ScriptWeaponSP( main ) == jkx::weapon_t::WP_NONE &&
		   jkx::ScriptWeaponSP( side ) == jkx::weapon_t::WP_NONE && jkx::ScriptWalkerRequestSP( main, true, false ) &&
		   jkx::ScriptWalkerRequestSP( side, true, false ) && !jkx::ScriptWalkerRequestSP( gun, true, false ) &&
		   !jkx::ScriptWalkerRequestSP( side, false, false ) && !jkx::ScriptWalkerRequestSP( main, true, true ) &&
		   jkx::ScriptSelectionSP( false, true, false, true ) == jkx::scriptSelection_t::Seat;
}

static_assert( ScriptSeatOrdersSP( false ) && ScriptSeatOrdersSP( true ) );

constexpr bool ScriptSeatHandoffSP( bool academy ) {
	const int side	  = jkx::ScriptWeaponOrderSP( "WP_ATST_SIDE", academy );
	const int main	  = jkx::ScriptWeaponOrderSP( "WP_ATST_MAIN", academy );
	const int gun	  = jkx::ScriptWeaponOrderSP( "WP_EMPLACED_GUN", academy );
	const int blaster = jkx::ScriptWeaponOrderSP( "WP_BLASTER", academy );
	// A grant before boarding supplies the shared reserve. Ordinary grants
	// on the chair retain its weapon even if the driver boarded empty-handed.
	if ( jkx::EmplacedAmmo( 250, 12, 250 ) != 250 || jkx::ScriptWalkerRequestSP( gun, true, false ) ||
		 jkx::ScriptWeaponSP( blaster ) != jkx::weapon_t::WP_BLASTER ||
		 jkx::ScriptSelectionSP( false, true, false, false ) != jkx::scriptSelection_t::Seat ||
		 jkx::ScriptSelectionSP( true, true, false, true ) != jkx::scriptSelection_t::Locked ) {
		return false;
	}
	jkx::weaponSwitch_t change;
	bool				active	 = false;
	const bool			selected = jkx::ScriptWalkerRequestSP( side, true, false );
	// The driver keeps the existing shot deadline. A locked main order
	// during the drop cannot redirect the selected side bank.
	return selected && !jkx::WalkerBankReadySP( change, active, selected, 99, 100, academy ) &&
		   change.phase == jkx::weaponSwitchPhase_t::Ready &&
		   !jkx::WalkerBankReadySP( change, active, selected, 100, 100, academy ) && !active &&
		   !jkx::ScriptWalkerRequestSP( main, true, true ) &&
		   !jkx::WalkerBankReadySP( change, active, selected, 300, 100, academy ) && active &&
		   !jkx::WalkerBankReadySP( change, active, selected, 550, 100, academy ) &&
		   jkx::WalkerBankReadySP( change, active, selected, 551, 100, academy ) &&
		   jkx::WalkerBarrelSP( active, false ) == 3 && !jkx::WalkerAmmoAvailableSP( 0, 1 ) &&
		   jkx::WalkerExitSP( academy, true, false ) == jkx::walkerExit_t::Select;
}

static_assert( ScriptSeatHandoffSP( false ) && ScriptSeatHandoffSP( true ) );
static_assert( jkx::BobaAlternateCommandJK3( jkx::weapon_t::WP_BLASTER, true ) );
static_assert( jkx::BobaAlternateCommandJK3( jkx::weapon_t::WP_DISRUPTOR, true ) );
static_assert( !jkx::BobaAlternateCommandJK3( jkx::weapon_t::WP_ROCKET_LAUNCHER, false ) );
static_assert( !jkx::BobaAlternateCommandJK3( jkx::weapon_t::WP_MELEE, true ) );
