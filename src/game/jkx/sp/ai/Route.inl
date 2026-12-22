#include "Route.h"

void jkxNPC::ClearMoveGoalSP( ) {
	idEntity *previous = jkx::ClearGoal( *this );
	StopMove( MOVE_STATUS_DONE );
	if ( previous && !aifl.scripted ) {
		MoveToEntity( previous );
	}
}

namespace jkx {

static bool InSafeRadiusJK3( const idVec3 &point, const wayNodeJK3_t &a, const wayNodeJK3_t &b, int edge ) {
	const idVec3 relative = point - a.point;
	if ( relative.LengthSqr( ) < Square( a.radius ) || ( point - b.point ).LengthSqr( ) < Square( b.radius ) ) {
		return true;
	}
	if ( edge < 0 ) {
		return false;
	}
	idVec3		line   = b.point - a.point;
	const float length = line.Normalize( );
	const float along  = idMath::ClampFloat( 0, length, line * relative );
	return ( relative - line * along ).LengthSqr( ) < Square( a.edges[ edge ].large ? 60.0f : 20.0f );
}

static bool NeighborRouteJK3( jkxNPC &actor, const idVec3 &origin, const idVec3 &destination, bool flyer ) {
	const int from =
		NodeIndexJK3( NearestWaypointJK3( actor, actor.spawnArgs.GetInt( "navWaypoint", "-1" ), origin, flyer ) );
	const int to = NodeIndexJK3( NearestWaypointJK3( actor, -1, destination, flyer ) );
	if ( from < 0 || to < 0 ) {
		return false;
	}
	const wayNodeJK3_t &a	 = wayNodes[ from ];
	const wayNodeJK3_t &b	 = wayNodes[ to ];
	const int			edge = EdgeAcrossJK3( from, to );
	if ( from != to && ( edge < 0 || !NeighborEdgeJK3( ( a.point - b.point ).Length( ), a.edges[ edge ].jump,
													   a.floating || b.floating ) ) ) {
		return false;
	}
	const idVec3 lift( 0, 0, 24 );
	return InSafeRadiusJK3( origin + lift, a, b, edge ) && InSafeRadiusJK3( destination + lift, a, b, edge );
}

static bool ClearPathToGoalJK2( jkxNPC &actor, const idVec3 &end, idEntity *goal ) {
	const idPhysics &body  = *actor.GetPhysics( );
	const idVec3	 delta = end - body.GetOrigin( );
	trace_t			 trace;
	const float		 fraction =
		TraceAhead( actor, trace, end, ( body.GetClipMask( ) & ~CONTENTS_BODY ) | CONTENTS_AAS_SOLID, true );
	if ( fraction >= 1 ) {
		return true;
	}
	idEntity  *blocker = gameLocal.GetTraceEntity( trace );
	const bool door =
		blocker && blocker->IsType( idDoor::Type ) && EntIsUnlockedDoor( *static_cast<idDoor *>( blocker ), false );
	const idVec3 &maxs = body.GetBounds( )[ 1 ];
	return CheckAhead( fraction, delta.z, delta.Length( ), Max( maxs.x, maxs.y ), door, actor.FlyingCreature( ) ) ||
		   ( goal && ( actor.FlyingCreature( ) || idMath::Fabs( delta.z ) <= 48 ) &&
			 goal->spawnArgs.FindKey( "navgoal_half_width" ) &&
			 jkxNPC::NavGoalOverlapsAt( body, *goal, trace.endpos ) );
}
} // namespace jkx

bool jkxNPC::DirectRouteSP( const idVec3 &destination ) {
	if ( !AcademyBehavior( ) ) {
		return jkx::ClearPathToGoalJK2( *this, destination, move.goalEntity.GetEntity( ) );
	}
	const idVec3			 origin	   = physicsObj.GetOrigin( );
	const idVec3			 delta	   = destination - origin;
	const float				 distance  = delta.Length( );
	const int				 now	   = gameLocal.time;
	const bool				 neighbors = distance < 500 && ( distance >= 110 || idMath::Fabs( delta.z ) >= 50 ) &&
										 jkx::NeighborRouteJK3( *this, origin, destination, CanFlyEdgeJK3( ) );
	const jkx::directRoute_t route =
		jkx::DirectRouteJK3( distance, delta.z, neighbors, !jkx::TimerDone( spawnArgs, "SafeToGoToDURATION", now ),
							 jkx::TimerDone( spawnArgs, "SafeToGoToCHECK", now ) );
	if ( route == jkx::directRoute_t::PROBE ) {
		spawnArgs.SetInt( "SafeToGoToCHECK", now + 1500 );
		trace_t	  trace;
		const int mask = ( physicsObj.GetClipMask( ) & ~CONTENTS_BODY ) | CONTENTS_AAS_SOLID;
		if ( jkx::TraceAhead( *this, trace, destination, mask, true ) >= 1 ) {
			spawnArgs.SetInt( "SafeToGoToDURATION", now + 2000 );
		}
	}
	return route == jkx::directRoute_t::DIRECT || route == jkx::directRoute_t::NODE;
}

static bool SteerOutcast( jkxNPC &actor, const idVec3 &destination, idEntity *goal, idVec3 &seek ) {
	const idPhysics &body	   = *actor.GetPhysics( );
	const idVec3	 origin	   = body.GetOrigin( );
	const idVec3	&maxs	   = body.GetBounds( )[ 1 ];
	idDict			&args	   = actor.spawnArgs;
	const bool		 alternate = d_altRoutes.GetBool( );
	bool			 routed	   = !destination.Compare( actor.move.moveDest, 0.1f );
	idVec3			 point	   = destination;
	for ( int attempt = 0; attempt < 2; ++attempt ) {
		idVec3		direction = point - origin;
		const float distance  = Min( direction.Normalize( ), 128.0f );
		trace_t		trace;
		const float fraction = jkx::TraceAhead( actor, trace, origin + direction * distance, CONTENTS_BODY, true );
		if ( jkx::CheckAhead( fraction, direction.z * distance, distance, Max( maxs.x, maxs.y ), false, false ) ) {
			args.Delete( "consecutiveBlockedMoves" );
			seek = point;
			return true;
		}
		idEntity *blocker = gameLocal.GetTraceEntity( trace );
		if ( !blocker ) {
			return false;
		}
		if ( blocker == goal ) {
			seek = point;
			return true;
		}
		const int  blocked	 = args.GetInt( "consecutiveBlockedMoves" );
		const bool exhausted = blocked > jkx::BlockedLimit( routed, alternate );
		if ( gameLocal.time >= args.GetInt( "blockedCheck" ) && !exhausted ) {
			args.SetInt( "blockedCheck", gameLocal.time + 100 );
			args.SetInt( "consecutiveBlockedMoves", blocked + 1 );
		}
		const idVec3 center = blocker->IsType( idActor::Type )
								  ? jkx::OutcastActorOrigin( *static_cast<idActor *>( blocker ) )
								  : blocker->GetPhysics( )->GetOrigin( );
		int			 hold	= args.GetInt( "sideStepHoldTime" );
		int			 side	= args.GetInt( "lastSideStepSide" );
		if ( !exhausted && jkx::Bypass( actor, *blocker, center, direction, hold, side, seek ) ) {
			args.SetInt( "sideStepHoldTime", hold );
			args.SetInt( "lastSideStepSide", side );
			return true;
		}
		if ( routed || !alternate || !jkx::WaypointRoute( actor, origin, actor.move.moveDest, point ) ||
			 !jkx::ClearPathToGoalJK2( actor, point, NULL ) ) {
			// Publish the body that defeated the bypass. The command owner
			// needs that same obstruction to ask a teammate to step aside.
			actor.move.obstacle			 = blocker;
			actor.move.fl.obstacleInPath = true;
			actor.move.fl.blocked		 = true;
			seek						 = origin;
			return true;
		}
		routed = true;
	}
	return false;
}

bool jkxNPC::MoveDirectionSP( const idVec3 &destination, idEntity *goal, idVec3 &seek ) {
	if ( !AcademyBehavior( ) ) {
		return SteerOutcast( *this, destination, goal, seek );
	}
	const idVec3 origin	  = physicsObj.GetOrigin( );
	idVec3		 target	  = destination;
	bool		 pursuing = false;
	if ( goal && goal->IsType( idActor::Type ) && destination.Compare( move.moveDest, 0.1f ) &&
		 ( goal->GetPhysics( )->GetOrigin( ) - destination ).LengthSqr( ) < Square( 24.0f ) ) {
		// STEER::Persue projects a moving client by its distance plus five,
		// not by a fixed look-ahead time. Never project an intermediate hop.
		idVec3 velocity = goal->GetPhysics( )->GetLinearVelocity( );
		if ( velocity.Normalize( ) > 0 ) {
			target += velocity * ( ( destination - origin ).Length( ) + 5.0f );
			pursuing = true;
		}
	}
	idVec3		direction = target - origin;
	const float distance  = direction.Normalize( );
	if ( distance <= 0.01f ) {
		return false;
	}
	const float speed =
		Min( distance, Max( physicsObj.GetLinearVelocity( ).Length( ), spawnArgs.GetFloat( "walkSpeed", "90" ) ) );
	const bool	 left = spawnArgs.GetBool( "avoidSide" );
	const idVec3 side = idAngles( 0, direction.ToYaw( ) + ( left ? 40 : -40 ), 0 ).ToForward( );
	// STEER::AvoidCollisions projects one second ahead and alternates
	// shorter probes left/right. Native physics still owns the actual step.
	seek		  = target;
	bool adjusted = false;
	for ( int probe = 0; probe < 2; ++probe ) {
		const idVec3 end = origin + ( probe ? side * ( speed * 0.3f ) : direction * speed );
		trace_t		 trace;
		const int	 mask	  = physicsObj.GetClipMask( ) | CONTENTS_AAS_SOLID;
		const float	 fraction = jkx::TraceAhead( *this, trace, end, mask, true );
		idEntity	*blocker  = fraction < 1 ? gameLocal.GetTraceEntity( trace ) : NULL;
		if ( !blocker || blocker->IsType( idDoor::Type ) ||
			 ( !aifl.scripted && ( blocker == goal || blocker == GetEnemy( ) ) ) ||
			 ( trace.c.normal.z > 0 && trace.c.normal.z < 0.7f ) ) {
			if ( probe ) {
				spawnArgs.SetBool( "avoidSide", !left );
			}
			continue;
		}
		if ( !probe && blocker->IsType( idActor::Type ) &&
			 blocker->GetPhysics( )->GetLinearVelocity( ) == vec3_origin &&
			 blocker->GetPhysics( )->GetAbsBounds( ).ContainsPoint( target ) ) {
			move.fl.blocked = true;
			move.obstacle	= blocker;
			seek			= origin;
			return true;
		}
		idVec3 tangent( trace.c.normal.y, -trace.c.normal.x, 0 );
		if ( tangent.LengthSqr( ) < 0.001f ) {
			continue;
		}
		const int held	= spawnArgs.GetInt( "lastAvoidSteerSide" );
		const int until = spawnArgs.GetInt( "lastAvoidSteerSideDebouncer" );
		const int sign	= jkx::AvoidSideJK3( held, until, gameLocal.time, tangent * direction );
		if ( held && until < gameLocal.time ) {
			spawnArgs.SetInt( "lastAvoidSteerSideDebouncer",
							  gameLocal.time + 500 + gameLocal.random.RandomInt( 1501 ) );
		}
		spawnArgs.SetInt( "lastAvoidSteerSide", sign );
		const float	 weight = probe ? 0.5f : 1.0f;
		const idVec3 steer	= trace.endpos + tangent * ( sign * speed * weight * 0.5f );
		seek				= adjusted ? ( seek + steer * weight ) / ( 1 + weight ) : steer;
		move.obstacle		= blocker;
		adjusted			= true;
	}
	// A correction can still move this tick. Record the obstruction for
	// blocked-time recovery without forcing Q4's stop-moving flag.
	move.fl.obstacleInPath = adjusted;
	return adjusted || pursuing;
}
