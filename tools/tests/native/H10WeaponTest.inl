#include "../../../src/game/jkx/weapon/ViewWeapon.h"

constexpr jkx::weaponMotion_t evenStep = jkx::CalculateWeaponMotion( false, false, 200, 1, 0, 150, -16 );
constexpr jkx::weaponMotion_t oddStep  = jkx::CalculateWeaponMotion( false, true, 200, 1, 0, 300, -16 );
static_assert( evenStep.pitch == 1.5f && oddStep.pitch == evenStep.pitch );
static_assert( evenStep.roll == -oddStep.roll && oddStep.yaw == -2.0f );
static_assert( evenStep.height == -4.0f && oddStep.height == -2.0f );
static_assert( jkx::CalculateWeaponMotion( true, true, 200, 1, 0, 450, -16 ).height == 0 );
static_assert( jkx::CalculateWeaponMotion( true, true, 200, 1, 0, 0, 0 ).roll == -1 );
static_assert( jkx::CalculateWeaponMotion( true, false, 160, 0, 1, 0, 0 ).pitch == 2 );
static_assert( jkx::CalculateWeaponMotion( false, false, 160, 0, 1, 0, 0 ).pitch < 0.21f );
static_assert( jkx::WeaponFovOffset( true, 90 ) == 0 && jkx::WeaponFovOffset( false, 90 ) == -1 );
static_assert( jkx::ChargeShake( true, 1000 ) == 0.6f && jkx::ChargeShake( false, 1001 ) == 0.1f );
static_assert( jkx::ChargeShake( false, 500 ) == 0.075f && jkx::ChargeShake( true, -1 ) == 0 );
static_assert( jkx::ChargeDiameter( 1, 0, true ) == 10.5f && jkx::ChargeDiameter( 0, 1, false ) == 3 );
