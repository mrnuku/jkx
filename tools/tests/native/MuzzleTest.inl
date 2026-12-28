// Copyright (C) 2026 JKX
#include "src/game/jkx/common/weapon/Muzzle.h"

constexpr bool CheckMuzzleTrace( jkx::gameVariant_t variant, bool arena, bool academy ) {
	using namespace jkx;
	const muzzleTrace_t common	= arena ? muzzleTrace_t::None : muzzleTrace_t::AtMuzzleHeight;
	const muzzleTrace_t grenade = arena ? muzzleTrace_t::FromOrigin : muzzleTrace_t::AtMuzzleHeight;
	return MuzzleTrace( variant, weapon_t::WP_BLASTER, false ) == common &&
		   MuzzleTrace( variant, weapon_t::WP_BRYAR_PISTOL, true ) == common &&
		   MuzzleTrace( variant, weapon_t::WP_DISRUPTOR, false ) == common &&
		   MuzzleTrace( variant, weapon_t::WP_DISRUPTOR, true ) == muzzleTrace_t::None &&
		   MuzzleTrace( variant, weapon_t::WP_FLECHETTE, false ) == common &&
		   MuzzleTrace( variant, weapon_t::WP_FLECHETTE, true ) == grenade &&
		   MuzzleTrace( variant, weapon_t::WP_CONCUSSION, true ) == ( academy ? grenade : muzzleTrace_t::None ) &&
		   MuzzleTrace( variant, weapon_t::WP_CONCUSSION, false ) == ( academy ? grenade : muzzleTrace_t::None ) &&
		   MuzzleRadius( MuzzleTrace( variant, weapon_t::WP_THERMAL, true ) ) == ( arena ? 3.0f : 5.0f ) &&
		   MuzzleTrace( variant, weapon_t::WP_NONE, false ) == muzzleTrace_t::None;
}

static_assert( CheckMuzzleTrace( jkx::gameVariant_t::JK2SP, false, false ) );
static_assert( CheckMuzzleTrace( jkx::gameVariant_t::JK3SP, false, true ) );
static_assert( CheckMuzzleTrace( jkx::gameVariant_t::JK2MP, true, false ) );
static_assert( CheckMuzzleTrace( jkx::gameVariant_t::JK3MP, true, true ) );
static_assert( jkx::MuzzleRadius( jkx::muzzleTrace_t::FromOrigin ) == 0.0f );
static_assert( jkx::MuzzleTrace( jkx::gameVariant_t::NONE, jkx::weapon_t::WP_BLASTER, false ) ==
			   jkx::muzzleTrace_t::None );

#include "src/game/jkx/entity/WeaponShooterPolicy.h"
static_assert( jkx::WeaponShooterMuzzleMP( jkx::weapon_t::WP_ROCKET_LAUNCHER, false ).up == 0 );
static_assert( jkx::WeaponShooterMuzzleMP( jkx::weapon_t::WP_ROCKET_LAUNCHER, true ).up == -4 );
static_assert( jkx::WeaponShooterMuzzleMP( jkx::weapon_t::WP_BLASTER, false ).forward == 12 );
static_assert( jkx::WeaponShooterMuzzleMP( jkx::weapon_t::WP_BOWCASTER, true ).right == 2 );
static_assert( jkx::WeaponShooterMuzzleMP( jkx::weapon_t::WP_SABER, false ).forward == 8 );
static_assert( jkx::WeaponShooterMuzzleMP( jkx::weapon_t::WP_MELEE, true ).forward == 0 );
