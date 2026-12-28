// Copyright (C) 2026 JKX
#include "../movement/PushCommand.h"

namespace jkx {
static float PushClearance( idAI &blocker, const idVec3 &offset ) {
	idPhysics *body = blocker.GetPhysics( );
	idBounds   hull = body->GetBounds( );
	hull[ 0 ].z += 18.0f;
	if ( hull[ 0 ].z >= hull[ 1 ].z ) {
		return 0.0f;
	}
	const idVec3 origin = body->GetOrigin( );
	trace_t		 trace;
	// BOTCLIP lives in the converter's filtered AAS solid bit.
	if ( jk2::TraceMovementHull( blocker, trace, origin, origin + offset, hull,
								 body->GetClipMask( ) | CONTENTS_AAS_SOLID ) ) {
		return 0.0f;
	}
	return trace.fraction;
}

// NAVNEW_Bypass only shoves after steering cannot find a route around
// the obstacle. Q4 owns the path search and identifies the actual blocker.
static void PushBlocker( idAI &actor, const idVec3 &goal ) {
	if ( gameLocal.isClient || actor.move.moveType != MOVETYPE_ANIM || !actor.IsType( jkxNPC::Type ) ||
		 actor.health <= 0 || actor.CinematicOwnsBehavior( ) ) {
		return;
	}
	const gameVariant_t variant = GameVariant( actor.GetGameTitle( ), gameLocal.isMultiplayer );
	if ( variant != gameVariant_t::JK2SP && variant != gameVariant_t::JK3MP ) {
		return;
	}
	if ( !actor.move.fl.blocked ) {
		if ( actor.spawnArgs.FindKey( "shoveCount" ) ) {
			actor.spawnArgs.Delete( "shoveCount" );
		}
		return;
	}
	idEntity *other = actor.move.obstacle.GetEntity( );
	if ( !other || other == actor.move.goalEntity.GetEntity( ) || other == actor.GetEnemy( ) || other->health <= 0 ||
		 other->GetGameTitle( ) == TITLE_UNSET ) {
		return;
	}
	const int count = actor.spawnArgs.GetInt( "shoveCount" );
	if ( !PushBlockerAllowed( variant, other->IsType( jkxNPC::Type ),
							  other->spawnArgs.GetVector( "pushVec" ) != vec3_origin, count ) ) {
		return;
	}
	idAI &blocker = *static_cast<idAI *>( other );
	if ( blocker.move.moveType != MOVETYPE_ANIM || blocker.move.fl.disabled || blocker.IsHoldingPosition( ) ||
		 blocker.CinematicOwnsBehavior( ) ) {
		return;
	}
	const idVec3 origin	 = actor.GetPhysics( )->GetOrigin( );
	idVec3		 ahead	 = goal - origin;
	ahead.z				 = 0.0f;
	const float distance = ahead.Normalize( );
	if ( distance == 0.0f ) {
		return;
	}
	// The native steering search can see considerably farther than
	// NAVNEW_AvoidCollision. Require a body on the immediate approach.
	idBounds hull = actor.GetPhysics( )->GetBounds( );
	hull[ 0 ].z += 18.0f;
	trace_t trace;
	if ( hull[ 0 ].z >= hull[ 1 ].z ||
		 jk2::TraceMovementHull( actor, trace, origin, origin + ahead * Min( distance, 128.0f ), hull,
								 CONTENTS_BODY ) ||
		 trace.fraction >= 1.0f || trace.c.entityNum != blocker.entityNumber ) {
		return;
	}
	const idVec3 right( ahead.y, -ahead.x, 0.0f );
	const idVec3 velocity = blocker.GetPhysics( )->GetLinearVelocity( );
	if ( DanceWithBlocker( velocity != vec3_origin, velocity * right ) ) {
		return;
	}
	const float moveamt =
		PushDistance( actor.GetPhysics( )->GetBounds( )[ 1 ].y, blocker.GetPhysics( )->GetBounds( )[ 1 ].y );
	const idVec3 step = right * moveamt;
	const float	 left = PushClearance( blocker, -step );
	const int	 side = PushSide( left, left >= 1.0f ? 0.0f : PushClearance( blocker, step ) );
	if ( side ) {
		blocker.spawnArgs.SetVector( "pushVec", step * float( side ) );
		blocker.spawnArgs.SetInt( "pushVecTime", gameLocal.time + 2000 );
		actor.spawnArgs.SetInt( "shoveCount", count + 1 );
	}
}

static float PushAxis( float dot ) {
	return idMath::Floor( idMath::ClampFloat( -127.0f, 127.0f, dot * 127.0f ) );
}

static void AddPushVecToUcmd( idAI &actor, idVec3 &delta ) {
	if ( gameLocal.isClient || !actor.spawnArgs.FindKey( "pushVec" ) || !actor.IsType( jkxNPC::Type ) ) {
		return;
	}
	const gameVariant_t variant = GameVariant( actor.GetGameTitle( ), gameLocal.isMultiplayer );
	if ( variant == gameVariant_t::JK2MP || variant == gameVariant_t::NONE ) {
		return;
	}
	const idVec3 push = actor.spawnArgs.GetVector( "pushVec" );
	// Raven consumes the first command beyond the deadline, then clears it.
	if ( PushExpired( actor.spawnArgs.GetInt( "pushVecTime" ), gameLocal.time ) || actor.health <= 0 ) {
		actor.spawnArgs.Delete( "pushVec" );
		actor.spawnArgs.Delete( "pushVecTime" );
	}
	if ( push == vec3_origin || actor.health <= 0 || gameLocal.msec <= 0 || actor.move.fl.disabled ||
		 actor.aifl.action || actor.CinematicOwnsBehavior( ) || actor.move.moveCommand == MOVE_SLIDE_TO_POSITION ||
		 !actor.physicsObj.OnGround( ) ) {
		return;
	}
	const float	 dt		 = MS2SEC( gameLocal.msec );
	const idVec3 forward = actor.viewAxis[ 0 ];
	const idVec3 right	 = -actor.viewAxis[ 1 ];
	idVec3		 intent( delta.x, delta.y, 0 );
	const float	 speed		 = intent.Normalize( ) / dt;
	const float	 forwardmove = PushAxis( intent * forward );
	const float	 rightmove	 = PushAxis( intent * right );
	idVec3		 moveDir = forward * PushComponent( forwardmove, speed ) + right * PushComponent( rightmove, speed );
	moveDir += push;
	const float adjusted = ProjectedPushSpeed( variant, moveDir.Normalize( ), speed );

	// G_UcmdMoveForDir also stores combat pursuit direction at full
	// precision. Campaign PM_WalkMove prefers that direction to the bytes.
	idVec3 wish;
	float  wishspeed;
	if ( variant != gameVariant_t::JK3MP && speed > 0.0f && actor.move.moveCommand == MOVE_TO_ENEMY ) {
		wish	  = intent;
		wishspeed = adjusted;
	} else {
		const float fMove = PushAxis( forward * moveDir );
		const float rMove = PushAxis( right * moveDir );
		wish			  = forward * fMove + right * rMove;
		wish.z			  = 0.0f;
		wish.Normalize( );
		wishspeed = adjusted * Max( idMath::Fabs( fMove ), idMath::Fabs( rMove ) ) / 127.0f;
	}
	delta.x = wish.x * wishspeed * dt;
	delta.y = wish.y * wishspeed * dt;
}
} // namespace jkx
