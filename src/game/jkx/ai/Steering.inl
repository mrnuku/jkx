// Copyright (C) 2026 JKX
#include "Steering.h"

static idModeCVar d_altRoutes( "d_altRoutes", "1", CVAR_GAME | CVAR_BOOL | CVAR_CHEAT, "0",
							   CVAR_GAME | CVAR_BOOL | CVAR_CHEAT, "try alternate NPC routes" );

namespace jkx {

static float TraceAhead( jkxNPC &actor, trace_t &trace, const idVec3 &end, int mask, bool retry ) {
	const idVec3 origin = actor.GetPhysics( )->GetOrigin( );
	idBounds	 hull	= actor.GetPhysics( )->GetBounds( );
	if ( hull[ 0 ].z + 18.0f < hull[ 1 ].z ) {
		hull[ 0 ].z += 18.0f;
	}
	if ( jk2::TraceMovementHull( actor, trace, origin, end, hull, mask ) ) {
		// If we started inside a do-not-enter brush, try leaving it.
		if ( !retry || !( mask & CONTENTS_AAS_SOLID ) || !( trace.c.contents & CONTENTS_AAS_SOLID ) ||
			 jk2::TraceMovementHull( actor, trace, origin, end, hull, mask & ~CONTENTS_AAS_SOLID ) ) {
			return 0.0f;
		}
	}
	return trace.fraction;
}

static float AvoidRadius( const idEntity &actor ) {
	return actor.GetPhysics( )->GetBounds( )[ 1 ].ToVec2( ).Length( );
}

static bool Bypass( jkxNPC &actor, idEntity &blocker, const idVec3 &blockerPoint, const idVec3 &direction, int &hold,
					int &last, idVec3 &seek ) {
	const idVec3 origin	  = actor.GetPhysics( )->GetOrigin( );
	const idVec3 right	  = -direction.ToMat3( )[ 1 ];
	const idVec3 velocity = blocker.GetPhysics( )->GetLinearVelocity( );
	const int	 dance	  = DodgeSide( blocker.IsType( idActor::Type ) && velocity != vec3_origin, velocity * right );
	if ( dance ) {
		idVec3 side = direction + right * float( dance );
		side.Normalize( );
		seek = origin + side * 128.0f;
		return true;
	}

	const idVec3 blocked  = blockerPoint - OutcastActorOrigin( actor );
	const float	 distance = blocked.Length( );
	if ( distance <= 0 ) {
		return false;
	}
	const float	 radius	  = AvoidRadius( actor ) + AvoidRadius( blocker );
	const float	 arc	  = SidestepArc( distance, radius );
	const float	 yaw	  = blocked.ToYaw( );
	const idVec3 rightEnd = origin + idAngles( 0, yaw + arc, 0 ).ToForward( ) * distance;
	const idVec3 leftEnd  = origin + idAngles( 0, yaw - arc, 0 ).ToForward( ) * distance;
	const int	 mask	  = actor.GetPhysics( )->GetClipMask( ) | CONTENTS_AAS_SOLID;
	const int	 held	  = hold > gameLocal.time ? last : 0;
	trace_t		 trace;
	const float	 rightFraction = held < 0 ? 0 : TraceAhead( actor, trace, rightEnd, mask, false );
	const float	 leftFraction  = held > 0 || rightFraction >= 1 ? 0 : TraceAhead( actor, trace, leftEnd, mask, false );
	const int	 side		   = Sidestep( rightFraction, leftFraction, distance, radius, held );
	if ( !side ) {
		return false;
	}
	if ( !held ) {
		last = side;
		hold = gameLocal.time + 2000;
	}
	seek = side > 0 ? rightEnd : leftEnd;
	return true;
}
}
