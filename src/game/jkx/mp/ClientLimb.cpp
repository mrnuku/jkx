#include "../../Game_local.h"
#include "ClientLimb.h"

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

	const bool	   academy = actor.GetGameTitle( ) == jkx::GAME_JK3;
	const float	   extent  = academy ? 6.0f : 3.0f;
	const idBounds box( idVec3( -extent, -extent, -3 ), idVec3( extent, extent, extent ) );
	worldOrigin = point;
	worldAxis	= owner.axis;
	body.SetSelf( gameLocal.entities[ ENTITYNUM_CLIENT ] );
	body.SetClipModel( new idClipModel( idTraceModel( box ) ), 1.0f, entityNumber );
	body.SetOrigin( point );
	body.SetAxis( worldAxis );
	body.SetGravity( actor.GetPhysics( )->GetGravity( ) );
	body.SetContents( 0 );
	body.SetClipMask( MASK_SOLID );
	if ( academy ) {
		// G_RunExPhys moves by 0.1 * velocity every 50 ms, then loses
		// 'mass' of the velocity. Convert its units and normal impulse to
		// Q4's per-second drag and coefficient of restitution.
		const bool	head   = pivot == animator.GetJointHandle( "cranium" );
		const float drag   = head ? 0.08f : waist ? 0.1f : 0.09f;
		const float bounce = head ? 1.4f : waist ? 1.2f : 1.3f;
		body.SetBouncyness( bounce - 1.0f );
		body.SetFriction( drag / 0.05f, 0.6f, 0.6f, 2.0f );
		body.SetLinearVelocity( velocity * 2.0f );
	} else {
		body.SetBouncyness( 0.5f );
		body.SetFriction( 0.0f, 0.6f, 0.6f );
		body.SetLinearVelocity( velocity );
	}
	idRandom random( gameLocal.time ^ entityNumber );
	if ( !academy ) {
		const int	limit = waist ? 60 : 300;
		const float pitch = random.RandomInt( 2 * limit + 1 ) - limit;
		const float roll  = random.RandomInt( 2 * limit + 1 ) - limit;
		const float yaw	  = random.RandomInt( 2 * limit + 1 ) - limit;
		body.SetAngularVelocity( idVec3( DEG2RAD( roll ), DEG2RAD( pitch ), DEG2RAD( yaw ) ) );
	}
	physics = &body;
	body.Activate( );
	// Both MP titles start the lifetime at launch, not when the limb settles.
	const int lifetime = academy ? 8000 : 4000;
	PostEventMS( &EV_Remove, lifetime + random.RandomInt( lifetime + 1 ) );
	Present( );
	return true;
}

void jkxClientLimb::Think( ) {
	if ( !body.IsAtRest( ) ) {
		RunPhysics( );
		Present( );
	}
}
