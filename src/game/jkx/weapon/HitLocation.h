#pragma once

namespace jkx {

// Outcast SP hitLoc_t, hitLocHealthPercentage and damageModifier.
enum hitLoc_t : int {
	HL_NONE,
	HL_FOOT_RT,
	HL_FOOT_LT,
	HL_LEG_RT,
	HL_LEG_LT,
	HL_WAIST,
	HL_BACK_RT,
	HL_BACK_LT,
	HL_BACK,
	HL_CHEST_RT,
	HL_CHEST_LT,
	HL_CHEST,
	HL_ARM_RT,
	HL_ARM_LT,
	HL_HAND_RT,
	HL_HAND_LT,
	HL_HEAD,
	HL_GENERIC1,
	HL_GENERIC2
};

struct hitWeight_t {
	hitLoc_t	  location;
	float		  healthFraction;
	int			  damageQuarters;
	const char	 *attackCounter;
	jointHandle_t damageJoint;
};

inline hitWeight_t HitWeight( hitLoc_t location, jointHandle_t joint = INVALID_JOINT ) {
	switch ( location ) {
		case HL_FOOT_RT:
		case HL_FOOT_LT:
			return { location, 0.05f, 1, "legAttacksCnt", joint };
		case HL_LEG_RT:
		case HL_LEG_LT:
			return { location, 0.20f, 3, "legAttacksCnt", joint };
		case HL_CHEST_RT:
		case HL_CHEST_LT:
		case HL_BACK_RT:
		case HL_BACK_LT:
			return { location, 0.15f, 4, "torsoAttacksCnt", joint };
		case HL_CHEST:
		case HL_BACK:
		case HL_WAIST:
			return { location, 0.30f, 4, "torsoAttacksCnt", joint };
		case HL_ARM_RT:
		case HL_ARM_LT:
			return { location, 0.05f, 2, "armAttacksCnt", joint };
		case HL_HAND_RT:
		case HL_HAND_LT:
			return { location, 0.01f, 1, "armAttacksCnt", joint };
		case HL_HEAD:
			return { location, 0.10f, 8, "otherAttacksCnt", joint };
		default:
			return { location, 0.0f, 4, "otherAttacksCnt", joint };
	}
}

inline bool NearHitMarker( idActor &actor, const char *name, const idVec3 &point, float radius ) {
	const idRenderModel *model = actor.GetAnimator( )->ModelHandle( );
	const idDict *markers = model ? gameLocal.FindEntityDefDict( va( "hitMarkers/%s", model->Name( ) ), false ) : NULL;
	const int	  count	  = markers ? markers->GetInt( name ) : 0;
	if ( count < 1 || count > 4 ) {
		return false;
	}
	idVec3 center = vec3_origin;
	for ( int i = 0; i < count; ++i ) {
		const char		   *bone  = markers->GetString( va( "%s_joint%d", name, i ) );
		const jointHandle_t joint = actor.GetAnimator( )->GetJointHandle( bone );
		idVec3				origin;
		idMat3				axis;
		if ( joint == INVALID_JOINT || !actor.GetJointWorldTransform( joint, gameLocal.time, origin, axis ) ) {
			return false;
		}
		const idVec3 offset = markers->GetVector( va( "%s_offset%d", name, i ) );
		center += ( origin + offset * axis ) * markers->GetFloat( va( "%s_weight%d", name, i ) );
	}
	return ( center - point ).LengthSqr( ) < radius * radius;
}

inline hitWeight_t HumanoidHitWeight( idActor &actor, const char *surface, const idVec3 &point, bool saber ) {
	if ( surface != NULL &&
		 !idStr::Icmp( actor.spawnArgs.GetString( "npc_class", actor.GetEntityDefName( ) ), "galak_mech" ) ) {
		if ( !idStr::Icmp( surface, "torso_antenna" ) || !idStr::Icmp( surface, "torso_antenna_base" ) ) {
			return HitWeight( HL_GENERIC1, actor.GetAnimator( )->GetJointHandle( "SG" ) );
		}
		if ( !idStr::Icmp( surface, "torso_shield_off" ) ) {
			return HitWeight( HL_GENERIC2 );
		}
		return HitWeight( HL_CHEST );
	}
	if ( surface == NULL || actor.GetAnimator( )->GetJointHandle( "cranium" ) == INVALID_JOINT ) {
		return HitWeight( HL_NONE );
	}
	if ( !idStr::Icmpn( surface, "head", 4 ) ) {
		return HitWeight( HL_HEAD );
	}
	if ( !idStr::Icmpn( surface, "l_hand", 6 ) || !idStr::Icmpn( surface, "r_hand", 6 ) ||
		 !idStr::Icmpn( surface, "w_", 2 ) ) {
		return HitWeight( surface[ 0 ] == 'l' ? HL_HAND_LT : HL_HAND_RT );
	}
	if ( !idStr::Icmpn( surface, "r_leg", 5 ) || !idStr::Icmpn( surface, "l_leg", 5 ) ) {
		if ( NearHitMarker( actor, surface[ 0 ] == 'r' ? "*r_leg_foot" : "*l_leg_foot", point, 10.0f ) ) {
			return HitWeight( surface[ 0 ] == 'r' ? HL_FOOT_RT : HL_FOOT_LT );
		}
		return HitWeight( surface[ 0 ] == 'r' ? HL_LEG_RT : HL_LEG_LT );
	}
	if ( !idStr::Icmpn( surface, "r_arm", 5 ) || !idStr::Icmpn( surface, "l_arm", 5 ) ) {
		if ( NearHitMarker( actor, surface[ 0 ] == 'r' ? "*r_hand" : "*l_hand", point, 16.0f ) ) {
			return HitWeight( surface[ 0 ] == 'l' ? HL_HAND_LT : HL_HAND_RT );
		}
		return HitWeight( surface[ 0 ] == 'r' ? HL_ARM_RT : HL_ARM_LT );
	}
	if ( !idStr::Icmpn( surface, "hips", 4 ) ) {
		if ( NearHitMarker( actor, "*hips_l_knee", point, 10.0f ) ) {
			return HitWeight( HL_LEG_LT );
		}
		if ( NearHitMarker( actor, "*hips_r_knee", point, 10.0f ) ) {
			return HitWeight( HL_LEG_RT );
		}
		return HitWeight( HL_WAIST );
	}
	if ( !idStr::Icmpn( surface, "torso", 5 ) ) {
		idVec3				origin;
		idMat3				axis;
		const jointHandle_t chest = actor.GetAnimator( )->GetJointHandle( "thoracic" );
		if ( chest != INVALID_JOINT && actor.GetJointWorldTransform( chest, gameLocal.time, origin, axis ) ) {
			const idMat3 facing = ( -axis[ 2 ] ).ToAngles( ).ToMat3( );
			const idVec3 offset = point - origin;
			const float	 height = offset * facing[ 2 ];
			const float	 side	= -( offset * facing[ 1 ] );
			if ( height < -10.0f ) {
				return HitWeight( HL_WAIST );
			}
			if ( idMath::Fabs( side ) > 4.0f ) {
				return HitWeight( side > 0.0f ? HL_ARM_RT : HL_ARM_LT );
			}
			const bool front = offset * facing[ 0 ] > 0.0f;
			if ( idMath::Fabs( side ) > 2.0f ) {
				if ( front ) {
					return HitWeight( side > 0.0f ? HL_CHEST_RT : HL_CHEST_LT );
				}
				return HitWeight( side > 0.0f ? HL_BACK_RT : HL_BACK_LT );
			}
			if ( saber && height > -3.0f ) {
				return HitWeight( HL_HEAD );
			}
			return HitWeight( front ? HL_CHEST : HL_BACK );
		}
		return HitWeight( HL_CHEST );
	}
	return HitWeight( HL_NONE );
}

} // namespace jkx
