// Copyright (C) 2026 JKX
#include "Capture.h"

namespace jkx {

static idActor *RancorReplicaHolderJK3MP( const idActor &victim ) {
	idEntity *holder = victim.GetBindMaster( );
	if ( !holder || !holder->IsType( jkxNPC::Type ) || holder->GetGameTitle( ) != GAME_JK3 ||
		 idStr::Icmp( holder->spawnArgs.GetString( "npc_class" ), "rancor" ) ) {
		return NULL;
	}
	idAnimator		   *rig	 = holder->GetAnimator( );
	const jointHandle_t hand = rig->GetJointHandle( holder->spawnArgs.GetString( "r_hand_joint", "r_hand" ) );
	const jointHandle_t jaw	 = rig->GetJointHandle( "jaw_bone" );
	return RancorReplicaJK3MP( victim.GetInstance( ) == holder->GetInstance( ), holder->fl.networkStale,
							   holder->IsHidden( ), holder->health > 0, victim.GetBindJoint( ), hand, jaw )
			   ? static_cast<idActor *>( holder )
			   : NULL;
}

static idAngles RancorViewJK3MP( const idMat3 &axis, bool mouth ) {
	// ReadSkeletalAttachment already presents the hand as -Y, X, Z.
	// The unmodified jaw uses the original +Z forward and -X up.
	idAngles view = axis[ mouth ? 2 : 0 ].ToAngles( );
	view.roll	  = -( mouth ? -axis[ 0 ] : axis[ 2 ] ).ToPitch( );
	return view;
}

bool FollowRancorJK3MP( idPlayer &player ) {
	idActor *holder = RancorReplicaHolderJK3MP( player );
	if ( !holder ) {
		return false;
	}
	const bool mouth = player.GetBindJoint( ) == holder->GetAnimator( )->GetJointHandle( "jaw_bone" );
	idVec3	   point;
	idMat3	   axis;
	idVec3	   origin;
	idMat3	   rotation;
	if ( !MonsterJointJK3( *holder, mouth ? "head_mouth" : "r_hand", point, axis ) ||
		 !holder->GetJointWorldTransform( player.GetBindJoint( ), gameLocal.time, origin, rotation ) ) {
		return false;
	}
	// A snapshot can bind before the holder's final pose is evaluated.
	// Recompute the world vertical feet offset on the posed joint.
	idPhysics *body = player.GetPhysics( );
	point.z -= body->GetBounds( )[ 0 ].z + 24;
	body->SetOrigin( ( point - origin ) * rotation.Transpose( ) );
	body->SetLinearVelocity( vec3_origin );
	player.SetViewAngles( RancorViewJK3MP( axis, mouth ) );
	return true;
}

} // namespace jkx
