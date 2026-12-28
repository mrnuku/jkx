// Copyright (C) 2026 JKX
#pragma once

#include "SaberWristFrame.h"

namespace jkx {

inline bool SampleActorBolt( idAnimator &animator, int time, const idDict *markers, const char *tag, idVec3 &origin,
							 idMat3 &axis, idActor *actor, const renderEntity_t *body, jointHandle_t *anchor ) {
	if ( !markers ) {
		return false;
	}
	idVec3 points[ 3 ];
	for ( int vertex = 0; vertex < 3; ++vertex ) {
		points[ vertex ].Zero( );
		float total = 0.0f;
		for ( int i = 0; i < 4; ++i ) {
			const idStr key	 = va( "bolt_%s_%d_%d", tag, vertex, i );
			const char *name = markers->GetString( key );
			if ( !*name ) {
				break;
			}
			const jointHandle_t joint = animator.GetJointHandle( name );
			idVec3				offset;
			const float			weight = markers->GetFloat( key + "_weight" );
			if ( joint == INVALID_JOINT || !markers->GetVector( key + "_offset", NULL, offset ) ||
				 !( weight >= 0.0f && weight <= 1.0f ) ) {
				return false;
			}
			idVec3 position;
			idMat3 rotation;
			if ( body ) {
				if ( !body->joints || joint >= body->numJoints ) {
					return false;
				}
				position = body->origin + body->joints[ joint ].ToVec3( ) * body->axis;
				rotation = body->joints[ joint ].ToMat3( ) * body->axis;
			} else if ( actor ) {
				if ( !actor->GetJointWorldTransform( joint, time, position, rotation ) ) {
					return false;
				}
			} else if ( !animator.GetJointTransform( joint, time, position, rotation ) ) {
				return false;
			}
			if ( anchor && vertex == 2 && i == 0 ) {
				*anchor = joint;
			}
			points[ vertex ] += ( position + offset * rotation ) * weight;
			total += weight;
		}
		if ( idMath::Fabs( total - 1.0f ) > 0.0001f ) {
			return false;
		}
	}
	idVec3 basis[ 3 ];
	if ( !SaberWristBasis( points, basis ) ) {
		return false;
	}
	origin = points[ 2 ];
	axis   = idMat3( basis[ 0 ], basis[ 1 ], basis[ 2 ] );
	return true;
}

inline bool SampleSaberBolt( idAnimator &animator, int time, int slot, bool wrist, idVec3 &origin, idMat3 &axis,
							 idActor *actor, const renderEntity_t *body, jointHandle_t *anchor ) {
	if ( slot < 0 || slot > 1 ) {
		return false;
	}
	const idRenderModel *model = animator.ModelHandle( );
	const idDict *markers = model ? gameLocal.FindEntityDefDict( va( "hitMarkers/%s", model->Name( ) ), false ) : NULL;
	const idStr	  tag	  = va( "%s_%s", slot ? "l" : "r", wrist ? "wrist" : "hand" );
	return SampleActorBolt( animator, time, markers, tag, origin, axis, actor, body, anchor );
}

// UI_SaberAttachToChar uses the ordinary hand bolts even for a wrist
// profile. The menu animates its own rig while the game clock is paused.
inline bool SaberPreviewHandPose( idAnimator &animator, int time, int slot, idVec3 &origin, idMat3 &axis ) {
	return SampleSaberBolt( animator, time, slot, false, origin, axis, NULL, NULL, NULL );
}

inline bool SampleSaberWrist( idActor &actor, int slot, idVec3 &origin, idMat3 &axis, const renderEntity_t *body,
							  bool modelSpace, jointHandle_t *anchor ) {
	return SampleSaberBolt( *actor.GetAnimator( ), gameLocal.time, slot, true, origin, axis, modelSpace ? NULL : &actor,
							body, anchor );
}

inline bool SaberWristPose( idActor &actor, int slot, idVec3 &origin, idMat3 &axis,
							const renderEntity_t *body = NULL ) {
	return SampleSaberWrist( actor, slot, origin, axis, body, false, NULL );
}

inline bool SaberWristModelPose( idActor &actor, int slot, idVec3 &origin, idMat3 &axis ) {
	return SampleSaberWrist( actor, slot, origin, axis, NULL, true, NULL );
}

// Bind to the first influence of the bolt origin. A blended tag still needs
// its local pose sampled as the relative forearm rotations change.
inline bool SaberWristLocalPose( idActor &actor, int slot, jointHandle_t &joint, idVec3 &offset, idMat3 &basis ) {
	idVec3		  origin;
	idMat3		  axis;
	idVec3		  position;
	idMat3		  rotation;
	jointHandle_t anchor = INVALID_JOINT;
	if ( !SampleSaberWrist( actor, slot, origin, axis, NULL, true, &anchor ) ||
		 !actor.GetAnimator( )->GetJointTransform( anchor, gameLocal.time, position, rotation ) ) {
		return false;
	}
	joint  = anchor;
	offset = ( origin - position ) * rotation.Transpose( );
	basis  = axis * rotation.Transpose( );
	return true;
}

} // namespace jkx
