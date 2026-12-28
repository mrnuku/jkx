// Copyright (C) 2026 JKX
#include "../../../src/game/jkx/weapon/Bryar.h"

static_assert( jkx::BryarPistol( jkx::weapon_t::WP_BRYAR_PISTOL ) );
static_assert( jkx::BryarPistol( jkx::weapon_t::WP_BLASTER_PISTOL ) );
static_assert( !jkx::BryarPistol( jkx::weapon_t::WP_BLASTER ) );
static_assert( jkx::PistolDamageSourceSP( jkx::gameVariant_t::JK3SP, jkx::weapon_t::WP_BLASTER_PISTOL ) ==
			   jkx::weapon_t::WP_BRYAR_PISTOL );
static_assert( jkx::PistolDamageSourceSP( jkx::gameVariant_t::JK2SP, jkx::weapon_t::WP_BLASTER_PISTOL ) ==
			   jkx::weapon_t::WP_BLASTER_PISTOL );
static_assert( jkx::PistolDamageSourceSP( jkx::gameVariant_t::JK3SP, jkx::weapon_t::WP_BLASTER ) ==
			   jkx::weapon_t::WP_BLASTER );

static constexpr bool CheckBryarProjectile( ) {
	constexpr int length = sizeof( "bryar_player_projectile_alt" ) - 1;
	if ( jkx::BryarProjectileMP( 1 )[ length ] != '\0' ) {
		return false;
	}
	for ( int charge = 2; charge <= 5; ++charge ) {
		const char *name = jkx::BryarProjectileMP( charge );
		if ( name[ length ] != '_' || name[ length + 1 ] != '0' + charge || name[ length + 2 ] != '\0' ) {
			return false;
		}
	}
	return true;
}

static_assert( CheckBryarProjectile( ) );
static_assert( jkx::BlasterSpread( jkx::gameVariant_t::JK2MP, false, false, 0 ) == 0.0f );
static_assert( jkx::BlasterSpread( jkx::gameVariant_t::JK2MP, true, false, 0 ) == 1.6f );
static_assert( jkx::BlasterSpread( jkx::gameVariant_t::JK3MP, false, false, 0 ) == 0.0f );
static_assert( jkx::BlasterSpread( jkx::gameVariant_t::JK3MP, true, true, 3 ) == 1.6f );
static_assert( jkx::BlasterSpread( jkx::gameVariant_t::JK2SP, false, true, 2 ) == 0.5f );
static_assert( jkx::BlasterSpread( jkx::gameVariant_t::JK2SP, true, false, 0 ) == 1.5f );
static_assert( jkx::BlasterSpread( jkx::gameVariant_t::JK3SP, false, false, 1 ) == 0.5f );
static_assert( jkx::BlasterSpread( jkx::gameVariant_t::JK3SP, true, false, 1 ) == 1.5f );
static_assert( jkx::BlasterSpread( jkx::gameVariant_t::JK3SP, false, false, 2 ) == 0.0f );
static_assert( jkx::BlasterSpread( jkx::gameVariant_t::JK3SP, true, false, 3 ) == 0.0f );
static_assert( jkx::BlasterSpread( jkx::gameVariant_t::JK3SP, true, true, 0 ) == 0.0f );
static_assert( jkx::PistolSpreadSP( 4, false, 1 ) == 0.25f );
static_assert( jkx::PistolSpreadSP( 4, true, 1 ) == 1.0f );
static_assert( jkx::PistolSpreadSP( 4, true, 2 ) == 0.0f );
static_assert( jkx::PistolSpreadSP( 5, true, 0 ) == 0.0f );
