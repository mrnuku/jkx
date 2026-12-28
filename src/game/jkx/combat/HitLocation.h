// Copyright (C) 2026 JKX
#pragma once

#include "../weapon/HitLocation.h"

namespace jkx {
inline hitLoc_t PosedHitLocation( idActor &target, int location, const idVec3 *point, const char *surface ) {
	idAnimator			 *animator = target.GetAnimator( );
	const idDeclModelDef *model	   = animator ? animator->ModelDef( ) : NULL;
	if ( !model || !animator->ModelHandle( ) ) {
		return HL_NONE;
	}
	// Only the trace that produced this contact can supply its surface.
	// G_LocationBasedDamageModifier asks for MOD_UNKNOWN even for a saber.
	if ( surface && surface[ 0 ] && point ) {
		const hitLoc_t region = HumanoidHitWeight( target, surface, *point, false ).location;
		if ( region != HL_NONE ) {
			return region;
		}
	}
	// SDK damage callers already decoded the collision id to a joint handle.
	// Never reinterpret INVALID_JOINT as the model root.
	if ( location < 0 || location >= model->NumJoints( ) || location >= animator->NumJoints( ) ) {
		return HL_NONE;
	}
	const char *group = target.GetDamageGroup( location );
	if ( group[ 0 ] ) {
		const hitLoc_t region = JointHitLocation( group );
		if ( region != HL_NONE ) {
			return region;
		}
	}
	const int *parents = model->JointParents( );
	for ( int joint = location; joint >= 0; ) {
		const hitLoc_t region = JointHitLocation( model->GetJointName( joint ) );
		if ( region != HL_NONE ) {
			if ( region == HL_CHEST && point ) {
				const hitLoc_t torso = HumanoidHitWeight( target, "torso", *point, false ).location;
				if ( torso != HL_NONE ) {
					return torso;
				}
			}
			return region;
		}
		if ( !parents || parents[ joint ] >= joint ) {
			break;
		}
		joint = parents[ joint ];
	}
	return HL_NONE;
}

inline hitLoc_t GetHitLocation( idActor &target, int location, const idVec3 *point = NULL,
								const char *surface = NULL ) {
	const gameVariant_t variant = GameVariant( target.GetGameTitle( ), gameLocal.isMultiplayer );
	if ( variant == gameVariant_t::NONE ) {
		return HL_NONE;
	}
	// Outcast MP's surface classifier was commented out. Its dismemberment
	// path uses the bounding-box direction even when a joint is available.
	idStr npcClass = target.spawnArgs.GetString( "npc_class", target.GetEntityDefName( ) );
	npcClass.ToLower( );
	if ( UsesPosedHitLocation( variant, npcClass.c_str( ) ) ) {
		const hitLoc_t posed = PosedHitLocation( target, location, point, surface );
		if ( posed != HL_NONE ) {
			return posed;
		}
	}
	if ( !point || *point == vec3_origin || !target.GetPhysics( ) ) {
		return HL_NONE;
	}
	// Ignore pitch and roll. Q4's second axis points left, Raven's right.
	const idMat3 axes	   = idAngles( 0, target.viewAxis[ 0 ].ToYaw( ), 0 ).ToMat3( );
	idVec3		 direction = *point - target.GetPhysics( )->GetAbsBounds( ).GetCenter( );
	direction.Normalize( );
	return PositionalHitLocation( variant, direction * axes[ 2 ], direction * axes[ 0 ], -( direction * axes[ 1 ] ) );
}
} // namespace jkx
