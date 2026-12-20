#include "../../Game_local.h"
#include "ClientLimb.h"
#include "../entity/ItemMotion.h"
#include "../entity/ObjectMotion.h"

CLASS_DECLARATION( rvClientModel, jkxClientLimb )
END_CLASS

jkxClientLimb::~jkxClientLimb( ) {
	FreeEntityDef( );
}

bool jkxClientLimb::Launch( idActor &actor, idRenderModel &model, int mask, jointHandle_t pivot, const idVec3 &point,
							const idVec3 &velocity, bool waist ) {
	idAnimator &animator = *actor.GetAnimator( );
	idVec3		center;
	idMat3		axis;
	if ( !animator.GetJointTransform( pivot, gameLocal.time, center, axis ) ) {
		return false;
	}
	pose.SetNum( animator.NumJoints( ) );
	for ( int i = 0; i < pose.Num( ); ++i ) {
		idVec3 offset;
		if ( !animator.GetJointTransform( static_cast<jointHandle_t>( i ), gameLocal.time, offset, axis ) ) {
			return false;
		}
		pose[ i ].SetRotation( axis );
		pose[ i ].SetTranslation( offset - center );
	}
	const renderEntity_t &owner		 = *actor.GetRenderEntity( );
	renderEntity.hModel				 = &model;
	renderEntity.suppressSurfaceMask = mask;
	renderEntity.customSkin			 = owner.customSkin;
	for ( int i = 0; i < 4; ++i ) {
		renderEntity.shaderParms[ i ] = owner.shaderParms[ i ];
	}
	renderEntity.numJoints = pose.Num( );
	renderEntity.joints	   = pose.Ptr( );
	if ( !animator.GetPresentationBounds( &model, renderEntity.joints, renderEntity.bounds ) ) {
		renderEntity.bounds = owner.bounds.Translate( -center );
	}

	academy				  = actor.GetGameTitle( ) == jkx::GAME_JK3;
	const bool	   head	  = pivot == animator.GetJointHandle( "cranium" );
	const float	   extent = academy ? 6.0f : 3.0f;
	const idBounds box( idVec3( -extent, -extent, -3 ), idVec3( extent, extent, extent ) );
	worldOrigin = point;
	worldAxis	= owner.axis;
	body.SetSelf( gameLocal.entities[ ENTITYNUM_CLIENT ] );
	body.SetClipModel( new idClipModel( idTraceModel( box ) ), 1.0f, entityNumber );
	body.SetOrigin( point );
	body.SetAxis( mat3_identity );
	body.SetGravity( academy ? vec3_origin : actor.GetPhysics( )->GetGravity( ) );
	body.SetContents( 0 );
	body.SetClipMask( MASK_SOLID );
	body.SetFriction( 0.0f, 0.0f, 0.0f );
	idRandom  random( gameLocal.time ^ entityNumber );
	const int lifetime = academy ? 8000 : 4000;
	expire			   = gameLocal.time + lifetime + random.RandomInt( lifetime + 1 );
	PostEventMS( &EV_Remove, expire - gameLocal.time );
	launchTime	  = gameLocal.time;
	worldVelocity = velocity;
	if ( academy ) {
		part	 = jkx::LimbPhysicsJK3MP( head, waist );
		nextStep = launchTime + jkx::EX_PHYS_STEP_MSEC;
	} else {
		bounces		 = head ? 2 : 1;
		launchAngles = idAngles( 0, owner.axis[ 0 ].ToYaw( ), 90 );
		spin.pitch	 = random.RandomInt( 601 ) - 300;
		spin.roll	 = random.RandomInt( 601 ) - 300;
		spin.yaw	 = random.RandomInt( 601 ) - 300;
		if ( waist ) {
			spin.pitch = random.RandomInt( 121 ) - 60;
			spin.roll  = random.RandomInt( 121 ) - 60;
			spin.yaw   = random.RandomInt( 121 ) - 60;
		}
		worldAxis = launchAngles.ToMat3( );
		body.SetLinearVelocity( velocity );
	}
	physics = &body;
	body.Activate( );
	Present( );
	return true;
}

bool jkxClientLimb::Collide( const trace_t &collision, const idVec3 &velocity ) {
	if ( !limbContact ) {
		return false;
	}
	*limbContact = collision;
	return true;
}

void jkxClientLimb::RunObjectJK2( ) {
	if ( body.IsAtRest( ) ) {
		return;
	}
	const idVec3 incoming = body.GetLinearVelocity( );
	const idVec3 gravity  = body.GetGravity( );
	trace_t		 hit;
	hit.fraction = 1.0f;
	worldAxis.Identity( );
	limbContact = &hit;
	RunPhysics( );
	limbContact			  = NULL;
	const idAngles angles = launchAngles + spin * MS2SEC( gameLocal.time - launchTime );
	worldAxis			  = angles.ToMat3( );

	// G_RunMissile probes one unit below a spent limb before impact.
	// World support stops it flat, even if the primary trace missed.
	if ( !bounces ) {
		trace_t		 ground;
		const idVec3 end = worldOrigin - idVec3( 0, 0, 1 );
		gameLocal.TraceBounds( gameLocal.entities[ ENTITYNUM_CLIENT ], ground, worldOrigin, end, body.GetBounds( ),
							   MASK_SOLID, NULL );
		if ( ground.fraction < 1.0f && ground.c.entityNum == ENTITYNUM_WORLD ) {
			worldOrigin = ground.endpos;
			worldAxis	= idAngles( 0, launchAngles.yaw, 0 ).ToMat3( );
			body.PutToRest( );
			if ( expire - gameLocal.time > 5000 ) {
				PostEventMS( &EV_Remove, 5000 );
			}
			return;
		}
	}
	if ( hit.fraction == 1.0f ) {
		return;
	}
	const int		elapsed	 = static_cast<int>( ( gameLocal.time - gameLocal.previousTime ) * hit.fraction );
	const idVec3	velocity = incoming + gravity * MS2SEC( elapsed );
	const idVec3	rebound	 = jkx::BounceItem( velocity, hit.c.normal, 0.65f );
	const idEntity *other =
		hit.c.entityNum >= 0 && hit.c.entityNum < ENTITYNUM_NONE ? gameLocal.entities[ hit.c.entityNum ] : NULL;
	if ( bounces && !( other && other->fl.takedamage ) &&
		 !jkx::LimbStopsJK2MP( hit.c.normal.z, rebound.LengthSqr( ) ) ) {
		--bounces;
		worldOrigin = hit.endpos + hit.c.normal;
		body.SetAngularVelocity( vec3_origin );
		body.SetLinearVelocity( rebound );
		return;
	}

	// G_RunObject follows the missile pass. Only a remaining gravitational
	// contact may align to the slope, never a successful missile rebound.
	worldOrigin = hit.endpos;
	if ( jkx::LimbSlopeJK2MP( hit.c.normal.z, gravity.z ) ) {
		worldAxis = jkx::PitchRollForSlope( hit.c.normal, angles ).ToMat3( );
		body.PutToRest( );
		if ( expire - gameLocal.time > 5000 ) {
			PostEventMS( &EV_Remove, 5000 );
		}
	} else {
		body.SetAngularVelocity( vec3_origin );
		body.SetLinearVelocity( vec3_origin );
	}
}

void jkxClientLimb::RunExPhysJK3( ) {
	if ( gameLocal.time < nextStep ) {
		return;
	}
	nextStep		 = gameLocal.time + jkx::EX_PHYS_STEP_MSEC;
	idEntity *client = gameLocal.entities[ ENTITYNUM_CLIENT ];
	trace_t	  support;
	gameLocal.TraceBounds( client, support, worldOrigin, worldOrigin - idVec3( 0, 0, 0.1f ), body.GetBounds( ),
						   MASK_SOLID, NULL );
	const bool grounded = support.fraction < 1.0f;
	gravityPull			= jkx::GravityJK3MP( gravityPull, grounded );
	idVec3 velocity		= worldVelocity;
	velocity.z -= gravityPull;
	if ( velocity == vec3_origin ) {
		return;
	}
	idVec3 next = velocity * ( 1.0f - part.mass );
	if ( grounded && next.LengthSqr( ) < 1.0f ) {
		worldVelocity.Zero( );
		return;
	}
	if ( gameLocal.Contents( client, worldOrigin, body.GetClipModel( ), mat3_identity, MASK_SOLID, NULL ) ) {
		// Academy requests autoKill when a part starts embedded.
		PostEventMS( &EV_Remove, 0 );
		return;
	}
	// G_RunExPhys asks for 0.1 * velocity in one 50 ms step. Let the
	// native collision world sweep the box before applying drag and recoil.
	const idMat3 orientation = worldAxis;
	worldAxis.Identity( );
	body.SetAngularVelocity( vec3_origin );
	body.SetLinearVelocity( velocity * 2.0f );
	trace_t hit;
	hit.fraction = 1.0f;
	limbContact	 = &hit;
	RunPhysics( jkx::EX_PHYS_STEP_MSEC );
	limbContact = NULL;
	worldAxis	= orientation;
	if ( hit.fraction < 1.0f ) {
		worldOrigin = hit.endpos;
		jkx::ImpactJK3MP( part, hit.c.normal, next, gravityPull );
	}
	worldVelocity = next;
}

void jkxClientLimb::Think( ) {
	if ( academy ) {
		RunExPhysJK3( );
	} else {
		RunObjectJK2( );
	}
	Present( );
}
