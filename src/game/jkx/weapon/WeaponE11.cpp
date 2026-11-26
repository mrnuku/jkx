#include "../../Game_local.h"
#include "../../Weapon.h"
#include "WeaponE11.h"

CLASS_DECLARATION( jkxWeapon, jkxWeaponE11 )
END_CLASS

jkxWeaponE11::fireProfile_t jkxWeaponE11::FireProfile( bool alternate ) const {
	return jkxWeaponFire::Profile( jk2::weapon_t::WP_BLASTER, alternate );
}
