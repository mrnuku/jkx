// Copyright (C) 2026 JKX
#pragma once

namespace jkx {
// PM_AdjustStandAnimForSlope needs both foot bolts. Q4's continuous solve
// also needs the calibrated hip and knee chain on this particular mesh.
inline bool CompatibleWalkIK( const idDeclModelDef &model, const idDict &bindings ) {
	const jointInfo_t *waist = model.FindJoint( bindings.GetString( "ik_waist" ) );
	if ( !waist || bindings.GetInt( "ik_numLegs" ) != 2 ) {
		return false;
	}
	const char *const  bones[]	= { "hip", "knee", "ankle", "foot" };
	const jointInfo_t *firstHip = NULL;
	for ( int leg = 1; leg <= 2; ++leg ) {
		const jointInfo_t *parent = waist;
		for ( int i = 0; i < 4; ++i ) {
			const jointInfo_t *joint = model.FindJoint( bindings.GetString( va( "ik_%s%d", bones[ i ], leg ) ) );
			if ( !joint ) {
				return false;
			}
			if ( i == 0 ) {
				if ( firstHip == joint ) {
					return false;
				}
				firstHip = joint;
			}
			// Academy uses the terminal talus for both ankle and floor sampling.
			if ( i == 3 && joint == parent ) {
				continue;
			}
			int ancestor = joint->parentNum;
			while ( ancestor >= 0 && ancestor != parent->num ) {
				if ( ancestor >= model.NumJoints( ) || model.JointParents( )[ ancestor ] >= ancestor ) {
					return false;
				}
				ancestor = model.JointParents( )[ ancestor ];
			}
			if ( ancestor < 0 ) {
				return false;
			}
			parent = joint;
		}
	}
	return true;
}

// A live model swap must preserve indexed joint handles and their parent chains.
// Callers verify both models have the same number of joints before comparing them.
inline int IncompatibleJoint( const idDeclModelDef &current, const idDeclModelDef &next ) {
	for ( int joint = 0; joint < current.NumJoints( ); ++joint ) {
		if ( current.JointParents( )[ joint ] != next.JointParents( )[ joint ] ||
			 idStr::Icmp( current.GetJointName( joint ), next.GetJointName( joint ) ) ) {
			return joint;
		}
	}
	return -1;
}
}
