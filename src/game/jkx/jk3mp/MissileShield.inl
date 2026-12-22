#pragma once

#include "BrushDamage.h"
#include "../entity/Maglock.h"
#include "../mp/SiegeBrush.h"

namespace jkx {
inline bool MissileBarrierJK3MP( const idEntity &target ) {
	return target.IsType( jkxMaglock::Type ) ||
		   ( target.IsType( jkxSiegeBrush::Type ) &&
			 !idStr::Icmp( target.spawnArgs.GetString( "damage_filter" ), "heavy" ) );
}

inline bool DeflectsBoltJK3MP( const idEntity &target, const char *damage ) {
	if ( !damage || !damage[ 0 ] || BrushDamageAllowed( damage, true ) ) {
		return false;
	}
	// The maglock has a shield, not the heavy-only mover flag. Ion
	// fire crosses a shield even when it cannot break the lock.
	return MissileBarrierJK3MP( target ) &&
		   ( !target.IsType( jkxMaglock::Type ) ||
			 ( idStr::Icmp( damage, "demp2_damage" ) && idStr::Icmp( damage, "demp2_pulse_damage" ) ) );
}

inline idVec3 DeflectMissileJK3MP( const idEntity &target, const idVec3 &normal ) {
	// G_DeflectMissile scatters about the mover plane or shield facing.
	const idVec3 axis	   = target.IsType( jkxMaglock::Type ) ? target.GetPhysics( )->GetAxis( )[ 0 ] : normal;
	idVec3		 direction = axis;
	for ( int i = 0; i < 3; ++i ) {
		direction[ i ] += gameLocal.random.CRandomFloat( );
	}
	return direction.Normalize( ) > 0.0f ? direction : axis;
}
} // namespace jkx
