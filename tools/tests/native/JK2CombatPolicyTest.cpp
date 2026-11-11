#include "src/game/JK2CombatPolicy.h"

#include <cstdio>
#include <cstring>

static bool CheckShieldDamage( int damage, int shield, int maxHealth, int expectedHealth, int expectedShield ) {
	const jk2::shieldDamage_t result = jk2::SplitShieldDamage( damage, shield, maxHealth );
	if ( result.healthDamage == expectedHealth && result.shieldSpent == expectedShield ) {
		return true;
	}
	std::fprintf( stderr, "JK2 shield damage (%d, %d, %d) gave health %d and shield %d, expected %d and %d\n", damage,
				  shield, maxHealth, result.healthDamage, result.shieldSpent, expectedHealth, expectedShield );
	return false;
}

static bool CheckWeaponNumbers( ) {
	const char *const expected[] = { "weapon_jkx_saber",	 "weapon_jkx_bryar",	 "weapon_jkx_e11",
									 "weapon_jkx_disruptor", "weapon_jkx_bowcaster", "weapon_jkx_repeater",
									 "weapon_jkx_demp2",	 "weapon_jkx_flechette", "weapon_jkx_rocket",
									 "weapon_jkx_thermal",	 "weapon_jkx_tripmine",	 "weapon_jkx_detpack",
									 "weapon_jkx_baton" };
	for ( int number = 1; number <= int( sizeof( expected ) / sizeof( expected[ 0 ] ) ); ++number ) {
		const char *name = jk2::GiveWeaponName( number );
		if ( name == nullptr || std::strcmp( name, expected[ number - 1 ] ) != 0 ) {
			std::fprintf( stderr, "JK2 give weaponnum %d did not select %s\n", number, expected[ number - 1 ] );
			return false;
		}
	}
	if ( jk2::GiveWeaponName( -1 ) != nullptr || jk2::GiveWeaponName( 0 ) != nullptr ||
		 jk2::GiveWeaponName( 14 ) != nullptr ) {
		std::fprintf( stderr, "JK2 give accepted an unsupported weapon number\n" );
		return false;
	}
	return true;
}

int main( ) {
	const bool shieldPassed	 = CheckShieldDamage( 0, 60, 100, 0, 0 ) && CheckShieldDamage( 13, 0, 100, 13, 0 ) &&
							   CheckShieldDamage( 13, 51, 100, 0, 13 ) && CheckShieldDamage( 13, 50, 100, 7, 6 ) &&
							   CheckShieldDamage( 13, 30, 40, 0, 13 ) && CheckShieldDamage( 100, 60, 100, 40, 60 ) &&
							   CheckShieldDamage( 13, 1, 100, 12, 1 ) && CheckShieldDamage( 1, 60, 100, 1, 1 ) &&
							   CheckShieldDamage( 1, 1, 100, 1, 1 ) && CheckShieldDamage( 1, 0, 100, 1, 0 );
	const bool weaponsPassed = CheckWeaponNumbers( );
	return shieldPassed && weaponsPassed ? 0 : 1;
}
