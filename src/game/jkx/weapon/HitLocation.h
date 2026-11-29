#pragma once

namespace jkx {

// G_GetHitLocFromSurfName, hitLocHealthPercentage and damageModifier (Outcast SP).
struct hitWeight_t {
	float healthFraction;
	int	  damageQuarters;
	const char *attackCounter = "otherAttacksCnt";
	jointHandle_t damageJoint	= INVALID_JOINT;
};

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
			return { 0.0f, 4, "otherAttacksCnt", actor.GetAnimator( )->GetJointHandle( "SG" ) };
		}
		if ( !idStr::Icmp( surface, "torso_shield_off" ) ) {
			return { 0.0f, 4 };
		}
		return { 0.30f, 4, "torsoAttacksCnt" };
	}
	if ( surface == NULL || actor.GetAnimator( )->GetJointHandle( "cranium" ) == INVALID_JOINT ) {
		return { 0.0f, 4 };
	}
	if ( !idStr::Icmpn( surface, "head", 4 ) ) {
		return { 0.10f, 8 };
	}
	if ( !idStr::Icmpn( surface, "l_hand", 6 ) || !idStr::Icmpn( surface, "r_hand", 6 ) ||
		 !idStr::Icmpn( surface, "w_", 2 ) ) {
		return { 0.01f, 1, "armAttacksCnt" };
	}
	if ( !idStr::Icmpn( surface, "r_leg", 5 ) || !idStr::Icmpn( surface, "l_leg", 5 ) ) {
		if ( NearHitMarker( actor, surface[ 0 ] == 'r' ? "*r_leg_foot" : "*l_leg_foot", point, 10.0f ) ) {
			return { 0.05f, 1, "legAttacksCnt" };
		}
		return { 0.20f, 3, "legAttacksCnt" };
	}
	if ( !idStr::Icmpn( surface, "r_arm", 5 ) || !idStr::Icmpn( surface, "l_arm", 5 ) ) {
		if ( NearHitMarker( actor, surface[ 0 ] == 'r' ? "*r_hand" : "*l_hand", point, 16.0f ) ) {
			return { 0.01f, 1, "armAttacksCnt" };
		}
		return { 0.05f, 2, "armAttacksCnt" };
	}
	if ( !idStr::Icmpn( surface, "hips", 4 ) ) {
		if ( NearHitMarker( actor, "*hips_l_knee", point, 10.0f ) ||
			 NearHitMarker( actor, "*hips_r_knee", point, 10.0f ) ) {
			return { 0.20f, 3, "legAttacksCnt" };
		}
		return { 0.30f, 4, "torsoAttacksCnt" };
	}
	if ( !idStr::Icmpn( surface, "torso", 5 ) ) {
		idVec3				origin;
		idMat3				axis;
		const jointHandle_t chest = actor.GetAnimator( )->GetJointHandle( "thoracic" );
		if ( chest != INVALID_JOINT && actor.GetJointWorldTransform( chest, gameLocal.time, origin, axis ) ) {
			const idMat3 facing = ( -axis[ 2 ] ).ToAngles( ).ToMat3( );
			const idVec3 offset = point - origin;
			const float	 height = offset * facing[ 2 ];
			const float	 side	= idMath::Fabs( offset * facing[ 1 ] );
			if ( height >= -10.0f ) {
				if ( side > 4.0f ) {
					return { 0.05f, 2, "armAttacksCnt" };
				}
				if ( side > 2.0f ) {
					return { 0.15f, 4, "torsoAttacksCnt" };
				}
				if ( saber && height > -3.0f ) {
					return { 0.10f, 8 };
				}
			}
		}
		return { 0.30f, 4, "torsoAttacksCnt" };
	}
	return { 0.0f, 4 };
}

} // namespace jkx
