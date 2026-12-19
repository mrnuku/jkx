#pragma once

namespace jkx {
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
