#pragma once

#include "BoltProjectile.h"

// Outcast SP wp_blaster_rifle.cpp and g_combat.cpp, applied to converted E-11 bolts.
namespace jk2 {
inline bool IsBlasterBolt( const idEntity *bolt ) {
	if ( !bolt || !bolt->IsType( jkxBoltProjectile::Type ) ) {
		return false;
	}
	const char *damage = bolt->spawnArgs.GetString( "def_damage" );
	return !idStr::Icmp( damage, "damage_e11_player" ) || !idStr::Icmp( damage, "damage_e11_guard" );
}

inline idVec3 BlasterDirection( const idMat3 &aim, float spread ) {
	idAngles angles = aim[ 0 ].ToAngles( );
	angles.pitch += gameLocal.random.CRandomFloat( ) * spread;
	angles.yaw += gameLocal.random.CRandomFloat( ) * spread;
	return angles.ToForward( );
}

}
