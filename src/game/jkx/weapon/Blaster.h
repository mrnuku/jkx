// Copyright (C) 2026 JKX
#pragma once

#include "BoltProjectile.h"
#include "Bryar.h"
#include "JK2CombatPolicy.h"

// Outcast SP wp_blaster_rifle.cpp and g_combat.cpp, applied to converted E-11 bolts.
namespace jk2 {
// These Outcast splash projectiles trace against CONTENTS_LIGHTSABER.
inline bool ExplodesOnSaberGuard( const idDict &args ) {
	const char *splash = args.GetString( "def_splash_damage" );
	return !idStr::Icmp( splash, "rocket_damage" ) || !idStr::Icmp( splash, "repeater_alt_damage" ) ||
		   args.GetBool( "demp2_alt" );
}

// Resolve direct-fire ammunition from its damage declaration, including inherited projectile defs.
inline jkx::weapon_t SaberMissileWeapon( const idDict &args ) {
	const char *damage = args.GetString( "def_damage" );
	if ( !idStr::Icmp( damage, "demp2_damage" ) ) {
		return jkx::weapon_t::WP_DEMP2;
	}
	if ( !idStr::Icmp( damage, "flechette_pellet_damage" ) || !idStr::Icmp( damage, "flechette_npc_pellet_damage" ) ) {
		return jkx::weapon_t::WP_FLECHETTE;
	}
	if ( !idStr::Icmp( damage, "bowcaster_damage" ) || !idStr::Icmp( damage, "bowcaster_damage_npc_easy" ) ||
		 !idStr::Icmp( damage, "bowcaster_damage_npc_normal" ) ||
		 !idStr::Icmp( damage, "bowcaster_damage_npc_hard" ) ) {
		return jkx::weapon_t::WP_BOWCASTER;
	}
	if ( !idStr::Icmp( damage, "repeater_primary_damage" ) ) {
		return jkx::weapon_t::WP_REPEATER;
	}
	return jkx::weapon_t::WP_NONE;
}

inline bool IsBlasterBolt( const idEntity *bolt ) {
	if ( !bolt || !bolt->IsType( jkxBoltProjectile::Type ) ) {
		return false;
	}
	const char *damage = bolt->spawnArgs.GetString( "def_damage" );
	return !idStr::Icmp( damage, "damage_e11_player" ) || !idStr::Icmp( damage, "damage_e11_guard" );
}

inline bool IsBryarBolt( const idEntity *bolt ) {
	if ( !bolt || !bolt->IsType( jkxBoltProjectile::Type ) ) {
		return false;
	}
	const char *damage = bolt->spawnArgs.GetString( "def_damage" );
	return !idStr::Icmp( damage, "damage_bryar_player" ) || !idStr::Icmp( damage, "damage_bryar_imperial" );
}

inline bool UsesBlasterImpact( const idEntity *bolt ) {
	return IsBlasterBolt( bolt ) || IsBryarBolt( bolt );
}

inline idVec3 BlasterDirection( const idMat3 &aim, float spread ) {
	if ( spread == 0.0f ) {
		// An accurate shot must not advance the gameplay random sequence.
		return aim[ 0 ];
	}
	idAngles angles = aim[ 0 ].ToAngles( );
	angles.pitch += gameLocal.random.CRandomFloat( ) * spread;
	angles.yaw += gameLocal.random.CRandomFloat( ) * spread;
	return angles.ToForward( );
}

}
