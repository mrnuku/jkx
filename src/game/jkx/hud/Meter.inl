#pragma once
#include "Meter.h"
#include "../jk3mp/Siege.h"
#include "../mp/Pickup.h"
#include "../weapon/Weapon.h"

namespace jkx {
inline idVec4 MeterTint( const idPlayer &view ) {
	if ( gameLocal.isMultiplayer && gameLocal.IsTeamGame( ) && !SiegeJK3MP( ) ) {
		if ( view.team == TEAM_MARINE ) {
			return idVec4( 1, .5f, .5f, 1 );
		}
		if ( view.team == TEAM_STROGG ) {
			return idVec4( .5f, .5f, 1, 1 );
		}
	}
	return colorWhite;
}

inline int MeterCapacity( idPlayer &view ) {
	if ( gameLocal.isMultiplayer ) {
		const int maximum = ArenaAmmoLimit( view.GetCurrentWeapon( ), 0 );
		if ( maximum > 0 ) {
			return maximum * ( SiegeJK3MP( ) && view.spawnArgs.GetBool( "siege_double_ammo" ) ? 2 : 1 );
		}
	}
	int maximum;
	if ( !view.weapon->ReserveKey( maximum ) ) {
		maximum =
			view.inventory.MaxAmmoForAmmoClass( &view, rvWeapon::GetAmmoNameForIndex( view.weapon->GetAmmoType( ) ) );
	}
	return Max( 1, maximum );
}

// Both campaigns highlight an increase for 200 ms. The two arena
// implementations bypass this branch and draw their own fixed colors.
inline idVec4 CampaignAmmoColor( idPlayer &view, int rounds, const idVec4 &normal ) {
	if ( rounds > Max( 0, view.classicSelector.lastAmmo ) ) {
		view.classicSelector.ammoFlashTime = gameLocal.time + 200;
	}
	view.classicSelector.lastAmmo = rounds;
	if ( view.weapon->IsReloading( ) ||
		 ( view.weapon->GetNextAttackTime( ) > gameLocal.time + 100 &&
		   ( !view.weapon->IsType( jkxWeapon::Type ) || static_cast<jkxWeapon *>( view.weapon )->ShotCooldown( ) ) ) ) {
		return colorLtGrey;
	}
	if ( !rounds ) {
		return colorRed;
	}
	return view.classicSelector.ammoFlashTime > gameLocal.time ? colorYellow : normal;
}
} // namespace jkx
