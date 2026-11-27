#include "../../Game_local.h"
#include "../../Weapon.h"
#include "WeaponE11.h"
#include "ArsenalPickupPolicy.h"

static idCVar cg_autoswitch( "cg_autoswitch", "1", CVAR_GAME | CVAR_ARCHIVE | CVAR_INTEGER,
							 "Outcast empty-weapon selection. 1 skips explosives." );

CLASS_DECLARATION( jkxWeapon, jkxWeaponE11 )
END_CLASS

jkxWeaponE11::fireProfile_t jkxWeaponE11::FireProfile( bool alternate ) const {
	return jkxWeaponFire::Profile( jk2::weapon_t::WP_BLASTER, alternate );
}

// PM_Weapon carries the final partial movement tick into the next shot.
void jkxWeaponE11::ProcessTrigger( bool alternate ) {
	if ( gameLocal.time < nextAttackTime || ( !alternate && !wsfl.attack ) ) {
		return;
	}
	const int			previousDeadline = nextAttackTime;
	const fireProfile_t profile			 = FireProfile( alternate );
	const int			ammo			 = AmmoAvailable( );
	if ( ammo < 0 || ammo >= profile.cost ) {
		FireShot( alternate, profile );
		if ( nextAttackTime > gameLocal.time && previousDeadline > gameLocal.previousTime ) {
			nextAttackTime -= gameLocal.time - previousDeadline;
		}
		return;
	}

	// EV_NOAMMO / CG_OutOfAmmoChange. An alternate shot needs two cells even
	// when the reserve can still fire one primary shot.
	nextAttackTime = gameLocal.time + 500;
	for ( int index = int( jk2::weapon_t::WP_ROCKET_LAUNCHER ); index >= int( jk2::weapon_t::WP_SABER ); --index ) {
		if ( index != int( jk2::weapon_t::WP_BLASTER ) && SelectReplacement( index ) ) {
			return;
		}
	}
	if ( cg_autoswitch.GetInteger( ) != 1 ) {
		for ( int index = int( jk2::weapon_t::WP_THERMAL ); index <= int( jk2::weapon_t::WP_DET_PACK ); ++index ) {
			if ( SelectReplacement( index ) ) {
				return;
			}
		}
	}
	SelectReplacement( int( jk2::weapon_t::WP_STUN_BATON ) );
}

bool jkxWeaponE11::SelectReplacement( int index ) {
	const char *name = jk2::GiveWeaponName( index );
	const int	slot = owner->CanSelectWeapon( name );
	if ( slot < 0 || !owner->inventory.HasAmmo( name ) ) {
		return false;
	}
	const arsenalPickupPolicy_t *reserve = ArsenalPickupPolicy( slot );
	if ( reserve && !idStr::Icmp( name, reserve->weapon ) && reserve->ammoKey[ 0 ] ) {
		const jk2::weapon_t weapon = static_cast<jk2::weapon_t>( index );
		const int			cost =
			Min( jkxWeaponFire::Profile( weapon, false ).cost, jkxWeaponFire::Profile( weapon, true ).cost );
		if ( owner->spawnArgs.GetInt( reserve->ammoKey ) < cost ) {
			return false;
		}
	}
	owner->SelectWeapon( slot, false );
	return true;
}

void jkxWeaponE11::Spawn( ) {
	lowAmmo = 15;
}
