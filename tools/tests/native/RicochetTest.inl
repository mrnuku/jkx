// Copyright (C) 2026 JKX
#include "src/game/jkx/weapon/Ricochet.h"

constexpr bool CheckCampaignRicochet( jkx::gameVariant_t variant, jkx::ricochet_t bowWall ) {
	using namespace jkx;
	return Ricochet( variant, weapon_t::WP_BOWCASTER, true, false ) == bowWall &&
		   Ricochet( variant, weapon_t::WP_BOWCASTER, false, false ) == ricochet_t::BOWCASTER &&
		   Ricochet( variant, weapon_t::WP_BOWCASTER, false, true ) == ricochet_t::BOWCASTER &&
		   Ricochet( variant, weapon_t::WP_BLASTER, true, false ) == ricochet_t::BLASTER &&
		   Ricochet( variant, weapon_t::WP_BRYAR_PISTOL, false, false ) == ricochet_t::BLASTER &&
		   Ricochet( variant, weapon_t::WP_FLECHETTE, true, false ) == ricochet_t::FLECHETTE &&
		   Ricochet( variant, weapon_t::WP_FLECHETTE, false, true ) == ricochet_t::BLASTER &&
		   Ricochet( variant, weapon_t::WP_THERMAL, true, false ) == ricochet_t::THERMAL &&
		   Ricochet( variant, weapon_t::WP_REPEATER, false, false ) == ricochet_t::THERMAL;
}

constexpr bool CheckArenaRicochet( jkx::gameVariant_t variant ) {
	using namespace jkx;
	return Ricochet( variant, weapon_t::WP_BOWCASTER, true, false ) == ricochet_t::SILENT &&
		   Ricochet( variant, weapon_t::WP_BOWCASTER, false, true ) == ricochet_t::BLASTER &&
		   Ricochet( variant, weapon_t::WP_FLECHETTE, false, false ) == ricochet_t::SILENT &&
		   Ricochet( variant, weapon_t::WP_THERMAL, true, false ) == ricochet_t::THERMAL;
}

static_assert( CheckCampaignRicochet( jkx::gameVariant_t::JK2SP, jkx::ricochet_t::BOWCASTER ) );
static_assert( CheckCampaignRicochet( jkx::gameVariant_t::JK3SP, jkx::ricochet_t::BOWCASTER_WALL ) );
static_assert( jkx::Ricochet( jkx::gameVariant_t::JK3SP, jkx::weapon_t::WP_BLASTER_PISTOL, false, false ) ==
			   jkx::ricochet_t::BLASTER );
static_assert( CheckArenaRicochet( jkx::gameVariant_t::JK2MP ) );
static_assert( CheckArenaRicochet( jkx::gameVariant_t::JK3MP ) );
static_assert( jkx::ThermalBounceSoundMP( 0.2f, 20.0f ) );
static_assert( jkx::ThermalBounceSoundMP( 0.21f, 40.0f ) );
static_assert( !jkx::ThermalBounceSoundMP( 0.21f, 39.99f ) );

static_assert( jkx::Ricochet( jkx::gameVariant_t::JK3MP, jkx::weapon_t::WP_BOWCASTER, false, false, true ) ==
			   jkx::ricochet_t::BOWCASTER );
static_assert( jkx::Ricochet( jkx::gameVariant_t::JK3MP, jkx::weapon_t::WP_REPEATER, false, false, true ) ==
			   jkx::ricochet_t::BLASTER );
static_assert( jkx::Ricochet( jkx::gameVariant_t::JK2MP, jkx::weapon_t::WP_BOWCASTER, false, false, true ) ==
			   jkx::ricochet_t::SILENT );
