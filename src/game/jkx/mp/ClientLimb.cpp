// Copyright (C) 2026 JKX
#include "../../Game_local.h"
#include "ClientLimb.h"
#include "Player.h"
#include "LimbTrajectory.h"
#include "../weapon/SaberWrist.h"

CLASS_DECLARATION( rvClientModel, jkxClientLimb )
END_CLASS

jkxClientLimb::~jkxClientLimb( ) {
	FreeEntityDef( );
}

void jkxClientLimb::BindSmoke( idActor &actor, jointHandle_t pivot, const idVec3 &center, const idVec3 &point,
							   bool initial ) {
	struct cap_t {
		const char *joint;
		const char *piece;
		const char *stub;
	};

	static const cap_t caps[] = {
		{ "cranium", "head_cap_torso", "torso_cap_head" },	 { "thoracic", "torso_cap_hips", "hips_cap_torso" },
		{ "lradius", "l_arm_cap_torso", "torso_cap_l_arm" }, { "rradius", "r_arm_cap_torso", "torso_cap_r_arm" },
		{ "ltibia", "l_leg_cap_hips", "hips_cap_l_leg" },	 { "rtibia", "r_leg_cap_hips", "hips_cap_r_leg" },
		{ "rhand", "r_wrist", "r_arm_cap_r_hand" },			 { "lhand", "l_wrist", "l_arm_cap_l_hand" } };
	idAnimator			 &animator = *actor.GetAnimator( );
	const renderEntity_t &owner	   = *actor.GetRenderEntity( );
	const idDict		 *markers  = gameLocal.FindEntityDefDict( va( "hitMarkers/%s", owner.hModel->Name( ) ), false );
	const char			 *name = academy ? "effects/jk3/deployables/limb_smoke" : "effects/jk2/deployables/limb_smoke";
	const idDecl		 *effect = declManager->FindType( DECL_EFFECT, name, false );
	if ( !markers || !effect ) {
		return;
	}
	for ( const cap_t &cap : caps ) {
		if ( animator.GetJointHandle( cap.joint ) != pivot ) {
			continue;
		}
		// CG_General emits before SetNewOrigin. Only later puffs follow
		// the recentered, spinning piece. Joining observers skip both bursts.
		idVec3 offset;
		idMat3 axis;
		if ( jkx::SampleActorBolt( animator, gameLocal.time, markers, cap.piece, offset, axis, NULL, NULL, NULL ) ) {
			smoke		   = effect;
			smokeOffset	   = offset - center;
			smokeDirection = -axis[ 1 ];
			if ( !initial ) {
				gameLocal.PlayEffect( effect, point + offset * owner.axis, ( smokeDirection * owner.axis ).ToMat3( ) );
			}
		}
		if ( !initial &&
			 jkx::SampleActorBolt( animator, gameLocal.time, markers, cap.stub, offset, axis, NULL, NULL, NULL ) ) {
			gameLocal.PlayEffect( effect, owner.origin + offset * owner.axis, ( -axis[ 1 ] * owner.axis ).ToMat3( ) );
		}
		return;
	}
}

bool jkxClientLimb::Launch( idActor &actor, idRenderModel &model, int mask, jointHandle_t pivot, const idVec3 &point,
							const idVec3 &velocity, bool waist, const jkx::limbFlight_t *resume ) {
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
	// Academy overrides even custom player colors on detached team limbs.
	if ( academy && actor.IsType( jkxMultiplayerPlayer::Type ) && gameLocal.IsTeamGame( ) ) {
		const int side = static_cast<jkxMultiplayerPlayer &>( actor ).team;
		if ( side == TEAM_MARINE || side == TEAM_STROGG ) {
			renderEntity.shaderParms[ 0 ] = side == TEAM_MARINE ? 1.0f : 0.0f;
			renderEntity.shaderParms[ 1 ] = 0.0f;
			renderEntity.shaderParms[ 2 ] = side == TEAM_STROGG ? 1.0f : 0.0f;
		}
	}
	const bool	   head	  = pivot == animator.GetJointHandle( "cranium" );
	const float	   extent = academy ? 6.0f : 3.0f;
	bounds				  = idBounds( idVec3( -extent, -extent, -3 ), idVec3( extent, extent, extent ) );
	arena				  = actor.GetInstance( );
	BindSmoke( actor, pivot, center, point, resume != NULL );
	if ( !academy && resume ) {
		flight		= *resume;
		worldOrigin = flight.worldOrigin;
		worldAxis	= flight.worldAxis;
		expire		= flight.expire;
		PostEventMS( &EV_Remove, expire - gameLocal.time );
		Present( );
		return true;
	}
	lastPosition		  = point;
	worldOrigin = point;
	worldAxis	= owner.axis;
	// The recipient's life is part of the existing cut event, unlike
	// the local client model index or the time the snapshot arrived.
	const int seed =
		academy ? gameLocal.time ^ entityNumber : static_cast<jkxMultiplayerPlayer &>( actor ).LimbSeedMP( );
	idRandom  random( seed );
	const int lifetime = academy ? 8000 : 4000;
	expire			   = gameLocal.time + lifetime + random.RandomInt( lifetime + 1 );
	PostEventMS( &EV_Remove, expire - gameLocal.time );
	nextStep	  = gameLocal.time + jkx::LIMB_THINK_MSEC;
	worldVelocity = velocity;
	if ( academy ) {
		part	 = jkx::LimbPhysicsJK3MP( head, waist );
	} else {
		flight.LaunchJK2( point, velocity, owner.axis[ 0 ].ToYaw( ), head, waist, random, expire );
		worldAxis = flight.worldAxis;
	}
	Present( );
	return true;
}

void jkxClientLimb::RunExPhysJK3( idClip &clip ) {
	if ( gameLocal.time < nextStep ) {
		return;
	}
	nextStep = gameLocal.time + jkx::EX_PHYS_STEP_MSEC;
	trace_t	   support;
	const bool embedded = clip.TraceBounds( support, lastPosition, lastPosition, bounds, MASK_SOLID, NULL );
	const bool grounded = embedded || clip.TraceBounds( support, lastPosition, lastPosition - idVec3( 0, 0, 0.1f ),
														bounds, MASK_SOLID, NULL );
	gravityPull			= jkx::GravityJK3MP( gravityPull, grounded );
	worldVelocity.z -= gravityPull;
	if ( worldVelocity == vec3_origin ) {
		return;
	}
	const idVec3 end = lastPosition + worldVelocity * 0.1f;
	worldVelocity *= 1.0f - part.mass;
	if ( grounded && worldVelocity.LengthSqr( ) < 1.0f ) {
		worldVelocity.Zero( );
		return;
	}
	if ( embedded ) {
		PostEventMS( &EV_Remove, 0 );
		return;
	}
	trace_t hit;
	if ( clip.TraceBounds( hit, lastPosition, end, bounds, MASK_SOLID, NULL ) ) {
		jkx::ImpactJK3MP( part, hit.c.normal, worldVelocity, gravityPull );
	}
	lastPosition = hit.endpos;
}

void jkxClientLimb::Think( ) {
	// Native client sweeps leave no linked hull or impulses on server
	// entities. Both LimbTouch callbacks are empty, and Outcast push
	// triggers reject a mover without a client.
	idPlayer *local = gameLocal.GetLocalPlayer( );
	if ( !local || local->GetInstance( ) != arena ) {
		PostEventMS( &EV_Remove, 0 );
		return;
	}
	idClip *clip = gameLocal.GetEntityClipWorld( local );
	if ( clip && !flight.settled ) {
		if ( academy ) {
			RunExPhysJK3( *clip );
			const idVec3 delta	   = lastPosition - worldOrigin;
			const float	 timeScale = cvarSystem->GetCVarFloat( "timescale" ) * common->GetGameTimeScale( );
			const float	 blend	   = jkx::LimbBlendJK3MP( delta.LengthSqr( ), timeScale );
			worldOrigin			   = blend == 1.0f ? lastPosition : worldOrigin + delta * blend;
		} else {
			flight.RunObjectJK2( *clip );
			worldOrigin	  = flight.worldOrigin;
			worldVelocity = flight.worldVelocity;
			worldAxis	  = flight.worldAxis;
			if ( flight.settled && flight.expire < expire ) {
				PostEventMS( &EV_Remove, flight.expire - gameLocal.time );
			}
		}
	}
	if ( smoke && gameLocal.isNewFrame &&
		 jkx::LimbSmokeMP( academy, worldVelocity != vec3_origin, smokeTime, gameLocal.time ) ) {
		gameLocal.PlayEffect( smoke, worldOrigin + smokeOffset * worldAxis, ( smokeDirection * worldAxis ).ToMat3( ) );
		smokeTime = gameLocal.time + 400;
	}
	Present( );
}
