// Copyright (C) 2026 JKX
#include "../../vehicle/EmplacedControl.h"

bool jkxEmplaced::FindClearExitPoint( int pos, idVec3 &origin, idMat3 &axis ) const {
	if ( !EWeb( ) ) {
		return rvVehicleStatic::FindClearExitPoint( pos, origin, axis );
	}
	const rvVehiclePosition *seat	= pos == 0 ? GetPosition( pos ) : NULL;
	const idActor			*driver = seat ? seat->GetDriver( ) : NULL;
	if ( !driver ) {
		return false;
	}
	// Academy ExitEmplacedWeapon has no reserved placeholder for an E-Web.
	// Trace away from the gun, keeping it solid so we cannot step into it.
	const idPhysics *body	 = driver->GetPhysics( );
	const idVec3	&start	 = body->GetOrigin( );
	idVec3			 backDir = start - GetPhysics( )->GetOrigin( );
	backDir.z				 = 0.0f;
	const float	  minRadius	 = backDir.Normalize( ) - 8.0f;
	const idVec3 &rider		 = body->GetBounds( )[ 1 ];
	const idVec3 &gun		 = GetPhysics( )->GetBounds( )[ 1 ];
	const float	  maxRadius	 = jkx::EWebExitRadius( minRadius, rider.x + rider.y, gun.x + gun.y );
	const idVec3  step( 0, 0, 18 );
	for ( float radius = minRadius; radius <= maxRadius; radius += 4.0f ) {
		const idVec3 point = start + radius * backDir;
		trace_t		 trace;
		gameLocal.Translation( driver, trace, point + step, point - step, body->GetClipModel( ), mat3_identity,
							   MASK_PLAYERSOLID, driver );
		if ( trace.fraction > 0.0f ) {
			origin = trace.endpos;
			axis   = seat->GetEyeAxis( );
			return true;
		}
	}
	return false;
}
