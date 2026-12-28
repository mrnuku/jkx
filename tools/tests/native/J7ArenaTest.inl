// Copyright (C) 2026 JKX
#include "src/game/jkx/ai/NPCLoadout.h"
#include "src/game/jkx/jk3mp/ai/Infantry.h"
#include "src/game/jkx/jk3mp/ai/JediAttack.h"
#include "src/game/jkx/jk3mp/ai/Specialist.h"

static_assert( jkx::RebornYawSpeedJK3MP( 90, 0 ) == 90 );
static_assert( jkx::RebornYawSpeedJK3MP( 90, 1 ) == 112.5f );
static_assert( jkx::RebornYawSpeedJK3MP( 90, 2 ) == 135 );

static_assert( jkx::JediEquipmentStyleJK3MP( 5, true, false, 0, 0 ) == 6 );
static_assert( jkx::JediEquipmentStyleJK3MP( 5, true, false, 0, 2 ) == 6 );
static_assert( jkx::JediEquipmentStyleJK3MP( 5, true, true, 2, 1 ) == 1 );
static_assert( jkx::JediEquipmentStyleJK3MP( 3, false, true, 2, 0 ) == 7 );
static_assert( jkx::JediEquipmentStyleJK3MP( 7, false, true, 2, 1 ) == 2 );
static_assert( jkx::JediEquipmentStyleJK3MP( 5, false, true, 0, 1 ) == 7 );
static_assert( jkx::JediEquipmentStyleJK3MP( 3, false, false, 0, 0 ) == 3 );

static constexpr bool CheckCultistDispatchJK3MP( const char *profileWeapon, bool saber ) {
	const jkx::weapon_t weapon = jkx::NPCWeaponForName( jkx::gameVariant_t::JK3MP, profileWeapon );
	using role				   = jkx::specialistMP_t;
	return jkx::NPCProfileWeapon( jkx::gameVariant_t::JK3MP, weapon ) &&
		   jkx::SpecialistJK3MP( role::Default, weapon, false, true, false ) ==
			   ( saber ? role::Jedi : role::Default ) &&
		   jkx::InfantryWeaponJK3MP( weapon ) != saber;
}

static_assert( CheckCultistDispatchJK3MP( "WP_MELEE", false ) );
static_assert( CheckCultistDispatchJK3MP( "WP_BLASTER", false ) );
static_assert( CheckCultistDispatchJK3MP( "WP_SABER", true ) );
