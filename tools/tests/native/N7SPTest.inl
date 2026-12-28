// Copyright (C) 2026 JKX
#include "src/game/jkx/sp/ai/Companion.h"

namespace {
using matchVariant_t = jkx::gameVariant_t;
using matchWeapon_t	 = jkx::weapon_t;
static_assert( jkx::MatchPlayerWeaponSP( matchVariant_t::JK2SP, true, false ) );
static_assert( !jkx::MatchPlayerWeaponSP( matchVariant_t::JK3SP, true, false ) );
static_assert( jkx::MatchPlayerWeaponSP( matchVariant_t::JK3SP, false, true ) );
static_assert( !jkx::MatchPlayerWeaponSP( matchVariant_t::JK2SP, false, true ) );
static_assert( !jkx::MatchPlayerWeaponSP( matchVariant_t::JK3MP, true, true ) );
static_assert( !jkx::MatchPlayerWeaponSP( matchVariant_t::JK2MP, true, true ) );
static_assert( jkx::MatchedWeaponSP( matchVariant_t::JK2SP, matchWeapon_t::WP_DET_PACK, false, false ) ==
			   matchWeapon_t::WP_DET_PACK );
static_assert( jkx::MatchedWeaponSP( matchVariant_t::JK2SP, matchWeapon_t::WP_STUN_BATON, false, false ) ==
			   matchWeapon_t::WP_BRYAR_PISTOL );
static_assert( jkx::MatchedWeaponSP( matchVariant_t::JK3SP, matchWeapon_t::WP_CONCUSSION, false, false ) ==
			   matchWeapon_t::WP_CONCUSSION );
static_assert( jkx::MatchedWeaponSP( matchVariant_t::JK3SP, matchWeapon_t::WP_MELEE, false, false ) ==
			   matchWeapon_t::WP_BLASTER_PISTOL );
static_assert( jkx::MatchedWeaponSP( matchVariant_t::JK3SP, matchWeapon_t::WP_BRYAR_PISTOL, false, false ) ==
			   matchWeapon_t::WP_BLASTER_PISTOL );
static_assert( jkx::MatchedWeaponSP( matchVariant_t::JK3SP, matchWeapon_t::WP_SABER, false, true ) ==
			   matchWeapon_t::WP_NONE );
static_assert( jkx::MatchedWeaponSP( matchVariant_t::JK3SP, matchWeapon_t::WP_SABER, true, true ) ==
			   matchWeapon_t::WP_SABER );
static_assert( jkx::MatchedWeaponSP( matchVariant_t::JK2SP, matchWeapon_t::WP_NONE, true, false ) ==
			   matchWeapon_t::WP_NONE );
static_assert( jkx::MatchedWeaponSP( matchVariant_t::JK2SP, matchWeapon_t::WP_SABER, false, false, true ) ==
			   matchWeapon_t::WP_BRYAR_PISTOL );
static_assert( jkx::MatchedWeaponSP( matchVariant_t::JK3SP, matchWeapon_t::WP_NONE, false, false, true ) ==
			   matchWeapon_t::WP_BLASTER_PISTOL );
}
