#include "src/game/jkx/entity/WeaponShooterPolicy.h"

static_assert( jkx::WeaponShooterWait( false, 0, 0, 0 ) == 500 );
static_assert( jkx::WeaponShooterWait( false, 250, 400, 0.502f ) == 450 );
static_assert( jkx::WeaponShooterWait( true, 250, 400, 0.502f ) == 250 );
static_assert( jkx::WeaponShooterWait( false, 50, 0, 0 ) == 50 );
static_assert( jkx::WeaponShooterAim( false, -18864, -18584 ) == 280 );
static_assert( jkx::WeaponShooterAim( true, -18864, -18584 ) == -18584 );
static_assert( jkx::WeaponShooterMuzzleMP( jkx::weapon_t::WP_ROCKET_LAUNCHER ).right == 8 );
static_assert( jkx::WeaponShooterMuzzleMP( jkx::weapon_t::WP_REPEATER ).right == 4.5f );
static_assert( jkx::WeaponShooterMuzzleMP( jkx::weapon_t::WP_THERMAL ).up == -4 );
static_assert( jkx::WeaponShooterMuzzleMP( jkx::weapon_t::WP_TRIP_MINE ).up == -10 );
