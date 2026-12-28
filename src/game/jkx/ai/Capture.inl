// Copyright (C) 2026 JKX
#include "Capture.h"

namespace jkx {

static idActor *MonsterPeerJK3( const idActor &self, const char *key ) {
	idEntityPtr<idEntity> peer;
	int					  id;
	if ( !self.spawnArgs.GetInt( key, "0", id ) || !peer.SetSpawnId( id ) || !peer || !peer->IsType( idActor::Type ) ) {
		return NULL;
	}
	return static_cast<idActor *>( peer.GetEntity( ) );
}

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

const idActor *CapturingMonsterJK3( const idActor &victim ) {
	if ( gameLocal.isClient ) {
		// Native player snapshots already carry the binding, including the
		// joint. Only arena Rancors have a monster attachment in MP.
		return RancorReplicaHolderJK3MP( victim );
	}
	idActor *holder = MonsterPeerJK3( victim, "monsterHolder" );
	return holder && holder->IsType( jkxNPC::Type ) && holder->health > 0 &&
				   holder->GetInstance( ) == victim.GetInstance( ) &&
				   MonsterPeerJK3( *holder, "monsterVictim" ) == &victim
			   ? holder
			   : NULL;
}

bool CapturedJK3( const idActor &victim ) {
	return CapturingMonsterJK3( victim ) != NULL;
}

void ForgetCaptureJK3( idActor &victim ) {
	// Destruction needs only the reciprocal link cleared. A live release
	// can play a pose, change the view, or schedule corpse removal.
	idActor *holder = MonsterPeerJK3( victim, "monsterHolder" );
	if ( holder && MonsterPeerJK3( *holder, "monsterVictim" ) == &victim ) {
		holder->spawnArgs.Delete( "monsterVictim" );
		holder->spawnArgs.Delete( "monsterJoint" );
	}
}

void ClearCaptureJK3( idActor &victim ) {
	idActor *holder = MonsterPeerJK3( victim, "monsterHolder" );
	if ( holder && holder->IsType( jkxNPC::Type ) && MonsterPeerJK3( *holder, "monsterVictim" ) == &victim ) {
		static_cast<jkxNPC *>( holder )->ReleaseVictimJK3( false );
	} else {
		victim.spawnArgs.Delete( "monsterHolder" );
	}
}

static jointHandle_t MonsterBoneJK3( idActor &holder, const char *key ) {
	if ( gameLocal.isMultiplayer && !idStr::Icmp( key, "head_mouth" ) ) {
		return holder.GetAnimator( )->GetJointHandle( "jaw_bone" );
	}
	const char *joint = holder.spawnArgs.GetString( va( "%s_joint", key ), key );
	return holder.GetAnimator( )->GetJointHandle( joint );
}

bool MonsterJointJK3( idActor &holder, const char *joint, idVec3 &origin, idMat3 &axis ) {
	if ( !joint || !*joint ) {
		return false;
	}
	const idStr			key	 = joint[ 0 ] == '*' ? joint + 1 : joint;
	const jointHandle_t bone = MonsterBoneJK3( holder, key );
	if ( bone == INVALID_JOINT || !holder.GetJointWorldTransform( bone, gameLocal.time, origin, axis ) ) {
		return false;
	}
	// BG_AttachToRancor and Rancor_SetBolts use the jaw itself. Only
	// the campaign samples the displaced *head_mouth surface.
	if ( gameLocal.isMultiplayer && key == "head_mouth" ) {
		return true;
	}
	origin += holder.spawnArgs.GetVector( va( "%s_offset", key.c_str( ) ) ) * axis;
	axis = holder.spawnArgs.GetAngles( va( "%s_angles", key.c_str( ) ) ).ToMat3( ) * axis;
	return true;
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

static bool WampaJK3( const idActor &holder ) {
	return !idStr::Icmp( holder.spawnArgs.GetString( "npc_class" ), "wampa" );
}

static void WampaPoseJK3SP( idActor &victim, int anim, const char *clip, bool release ) {
	idAnimator &rig	 = *victim.GetAnimator( );
	const int	now	 = gameLocal.time;
	const bool	idle = !idStr::Icmp( clip, "BOTH_HANG_IDLE" );
	const float rate = GetTimeScaleMod( victim );
	// PM_LockedAnim and the saber, staff and script paths inspect individual
	// parts. A permanent ALL blend would hide both parts even after release.
	rig.Clear( ANIMCHANNEL_ALL, now, 0 );
	rig.PlayAnim( ANIMCHANNEL_LEGS, anim, now, 0 );
	SetBodyPlaybackRate( rig, ANIMCHANNEL_LEGS, anim, rate );
	rig.SyncAnimChannels( ANIMCHANNEL_TORSO, ANIMCHANNEL_LEGS, now, 0 );
	const int end	   = rig.CurrentAnim( ANIMCHANNEL_LEGS )->GetEndTime( );
	const int deadline = WampaHoldEndJK3SP( now, end, idle, release );
	victim.spawnArgs.SetInt( "monsterPoseEnd", end );
	if ( victim.IsType( idPlayer::Type ) ) {
		victim.spawnArgs.Set( "anim_hold_torso_clip", clip );
		victim.spawnArgs.Set( "anim_hold_legs_clip", clip );
	}
	WriteAnimationHold( victim.spawnArgs, { deadline, deadline } );
}

void MonsterPoseJK3( idActor &victim, const char *clip ) {
	idAnimator *animator = victim.GetAnimator( );
	const int	anim	 = animator->GetAnim( clip );
	if ( anim ) {
		if ( !gameLocal.isMultiplayer && victim.GetGameTitle( ) == GAME_JK3 && victim.health > 0 &&
			 animator->ModelDef( )->NumJointsOnChannel( ANIMCHANNEL_LEGS ) &&
			 animator->ModelDef( )->NumJointsOnChannel( ANIMCHANNEL_TORSO ) ) {
			const bool	   release = !idStr::Icmp( clip, "BOTH_RELEASED" );
			const idActor *holder  = CapturingMonsterJK3( victim );
			if ( release || ( holder && WampaJK3( *holder ) ) ) {
				WampaPoseJK3SP( victim, anim, clip, release );
				return;
			}
		}
		animator->PlayAnim( ANIMCHANNEL_ALL, anim, gameLocal.time, 0 );
		victim.spawnArgs.SetInt( "monsterPoseEnd", gameLocal.time + animator->AnimLength( anim ) );
	}
}

static void MonsterClipJK3( idActor &victim, idActor &holder, bool capture ) {
	idPhysics *body = victim.GetPhysics( );
	for ( int i = 0; i < body->GetNumClipModels( ); ++i ) {
		idClipModel *clip = body->GetClipModel( i );
		if ( clip && clip->GetOwner( ) == ( capture ? NULL : &holder ) ) {
			clip->SetOwner( capture ? &holder : NULL );
		}
	}
}

}

jkxNPC::~jkxNPC( ) {
	shieldShell.Clear( );
	bubbleShell.Free( );
	if ( spawnArgs.FindKey( "monsterVictim" ) ) {
		ReleaseVictimJK3( false );
	}
	if ( spawnArgs.FindKey( "monsterHolder" ) ) {
		jkx::ForgetCaptureJK3( *this );
	}
}

idActor *jkxNPC::HeldVictimJK3( ) const {
	idActor *victim = jkx::MonsterPeerJK3( *this, "monsterVictim" );
	return victim && jkx::MonsterPeerJK3( *victim, "monsterHolder" ) == this ? victim : NULL;
}

bool jkxNPC::CaptureVictimJK3( idActor &victim, const char *joint ) {
	idActor *held = HeldVictimJK3( );
	if ( gameLocal.isClient || GetGameTitle( ) != jkx::GAME_JK3 || health <= 0 || !joint || !*joint ||
		 &victim == this || GetInstance( ) != victim.GetInstance( ) || victim.IsInVehicle( ) ||
		 ( held && held != &victim ) || jkx::CapturedJK3( *this ) || victim.spawnArgs.FindKey( "monsterVictim" ) ||
		 ( !held &&
		   ( jkx::CapturedJK3( victim ) || victim.GetBindMaster( ) || victim.spawnArgs.FindKey( "heldByClient" ) ) ) ) {
		return false;
	}
	const idStr			key	 = *joint == '*' ? joint + 1 : joint;
	const jointHandle_t bone = jkx::MonsterBoneJK3( *this, key );
	idVec3				point;
	idMat3				axis;
	if ( !jkx::MonsterJointValidJK3( bone, gameLocal.isMultiplayer ) ||
		 !jkx::MonsterJointJK3( *this, key, point, axis ) ) {
		return false;
	}
	if ( victim.IsType( idPlayer::Type ) && victim.health > 0 &&
		 ( victim.GetBindMaster( ) != this || victim.GetBindJoint( ) != bone ) ) {
		victim.BindToJoint( this, bone, false );
		if ( victim.GetBindMaster( ) != this ) {
			return false;
		}
	}
	spawnArgs.SetInt( "monsterVictim", gameLocal.GetSpawnId( &victim ) );
	spawnArgs.Set( "monsterJoint", key );
	victim.spawnArgs.SetInt( "monsterHolder", gameLocal.GetSpawnId( this ) );
	if ( !held ) {
		if ( jkx::WampaJK3( *this ) ) {
			jkx::MonsterPoseJK3( victim, "BOTH_GRABBED" );
		} else if ( !idStr::Icmp( key, "mouth" ) ) {
			idAnimator *pose  = victim.GetAnimator( );
			const int	legs  = pose->GetAnim( "BOTH_SWIM_IDLE1" );
			const int	torso = pose->GetAnim( "BOTH_FALLDEATH1" );
			if ( legs ) {
				pose->PlayAnim( ANIMCHANNEL_LEGS, legs, gameLocal.time, 0 );
			}
			if ( torso ) {
				pose->PlayAnim( ANIMCHANNEL_TORSO, torso, gameLocal.time, 0 );
			}
		} else if ( victim.health <= 0 ) {
			jkx::MonsterPoseJK3( victim, "BOTH_SWIM_IDLE1" );
		}
	}
	UpdateVictimJK3( );
	return HeldVictimJK3( ) == &victim;
}

bool jkxNPC::CanReleaseVictimJK3( ) const {
	idActor *victim = HeldVictimJK3( );
	if ( !victim ) {
		return true;
	}
	// Wampa_CheckDropVictim sweeps a one-unit slab up the full body,
	// leaving an extra unit of clearance on both horizontal axes.
	const idPhysics *body	= victim->GetPhysics( );
	const idBounds	 box	= body->GetBounds( );
	const idBounds	 world	= body->GetAbsBounds( );
	const idVec3	 origin = body->GetOrigin( );
	const idVec3	 start( origin.x, origin.y, world[ 0 ].z );
	const idVec3	 end( origin.x, origin.y, world[ 1 ].z - 1 );
	const idBounds slab( idVec3( box[ 0 ].x - 1, box[ 0 ].y - 1, 0 ), idVec3( box[ 1 ].x + 1, box[ 1 ].y + 1, 1 ) );
	trace_t		   trace;
	// Both CheckDropVictim paths reject a solid start even if the sweep
	// exits the obstacle. Q4 reports that overlap on a position test.
	const bool solid = gameLocal.TraceBounds( victim, trace, start, start, slab, body->GetClipMask( ), victim );
	gameLocal.TraceBounds( victim, trace, start, end, slab, body->GetClipMask( ), victim );
	return jkx::MonsterReleaseClearJK3( trace.fraction, solid );
}

void jkxNPC::ReleaseVictimJK3( bool dropping ) {
	idActor	  *victim = HeldVictimJK3( );
	const bool mouth  = !idStr::Icmp( spawnArgs.GetString( "monsterJoint" ), "head_mouth" );
	spawnArgs.Delete( "monsterJoint" );
	spawnArgs.Delete( "monsterVictim" );
	spawnArgs.Delete( "clearGrabbed" );
	if ( !victim ) {
		return;
	}
	victim->spawnArgs.Delete( "monsterHolder" );
	victim->spawnArgs.Delete( "monsterPoseEnd" );
	if ( victim->GetBindMaster( ) == this ) {
		victim->Unbind( );
	}
	jkx::MonsterClipJK3( *victim, *this, false );
	victim->GetPhysics( )->SetLinearVelocity( vec3_origin );
	const bool player = victim->IsType( idPlayer::Type );
	const bool wampa  = jkx::WampaJK3( *this );
	const bool rancor = !idStr::Icmp( spawnArgs.GetString( "npc_class" ), "rancor" );
	if ( dropping && health > 0 ) {
		if ( ( rancor || ( wampa && victim->health <= 0 ) ) && enemy.ent.GetEntity( ) == victim ) {
			ClearEnemy( victim->health <= 0 );
		}
		if ( !gameLocal.isMultiplayer && rancor && player ) {
			// Give the player time to get away before the next swing.
			const int limit = jkx::RancorDelayMaxJK3SP( idMath::ClampInt( 0, 2, g_skill.GetInteger( ) ) );
			spawnArgs.SetInt( "attackDebounce",
							  gameLocal.time + 2000 + jk2::RandomInteger( gameLocal.random, limit - 1999 ) );
		}
		if ( wampa && IsType( jkxBeast::Type ) ) {
			static_cast<jkxBeast *>( this )->DropPose( );
		}
	}
	if ( gameLocal.isMultiplayer && rancor && player ) {
		idPlayer &released = *static_cast<idPlayer *>( victim );
		idAngles  view	   = released.viewAngles;
		view.roll		   = 0;
		released.SetViewAngles( view );
	}
	// Wampa_DropVictim starts the release pose and applies the extra
	// half-second before branching on the captive's health.
	if ( wampa && jkx::WampaReleasePoseJK3( gameLocal.isMultiplayer, dropping, victim->health ) ) {
		jkx::MonsterPoseJK3( *victim, "BOTH_RELEASED" );
		const int end = victim->spawnArgs.GetInt( "monsterPoseEnd", va( "%d", gameLocal.time ) );
		victim->spawnArgs.SetInt( "monsterReleaseEnd", end + 500 );
	}
	if ( victim->health <= 0 ) {
		if ( rancor ) {
			const jkx::monsterDrop_t result = jkx::RancorDropJK3( gameLocal.isMultiplayer, player, mouth, true );
			if ( result == jkx::monsterDrop_t::Remove ) {
				victim->PostEventMS( &EV_Remove, 0 );
			} else if ( result == jkx::monsterDrop_t::Hide ) {
				victim->Hide( );
			}
		}
		if ( !gameLocal.isMultiplayer && ( wampa || ( rancor && player ) ) ) {
			idPhysics *body = victim->GetPhysics( );
			body->SetClipMask( body->GetClipMask( ) & ~CONTENTS_BODY );
		}
		return;
	}
	if ( victim->IsHidden( ) ) {
		victim->Show( );
	}
	if ( wampa && player ) {
		static_cast<idPlayer *>( victim )->SetViewAngles(
			idAngles( 30, idMath::AngleNormalize180( move.current_yaw + 180 ), 0 ) );
	}
}

void jkxNPC::UpdateVictimJK3( ) {
	idActor	   *victim = HeldVictimJK3( );
	const idStr key	   = spawnArgs.GetString( "monsterJoint" );
	idVec3		point;
	idMat3		axis;
	if ( !victim || health <= 0 || IsHidden( ) || aifl.scripted || CinematicOwnsBehavior( ) || ForcedMarch( ) ||
		 victim->GetInstance( ) != GetInstance( ) || ( victim->GetBindMaster( ) && victim->GetBindMaster( ) != this ) ||
		 ( victim->health > 0 && victim->IsType( idPlayer::Type ) && victim->GetBindMaster( ) != this ) ||
		 !jkx::MonsterJointJK3( *this, key, point, axis ) ) {
		ReleaseVictimJK3( false );
		return;
	}
	jkx::MonsterClipJK3( *victim, *this, true );
	idPhysics *body = victim->GetPhysics( );
	point.z -= body->GetBounds( )[ 0 ].z + 24;
	if ( victim->GetBindMaster( ) == this ) {
		// A bound player's origin is local to the animated joint. Convert
		// the standing hull offset in world space so the feet stay below it.
		idVec3 origin;
		idMat3 rotation;
		if ( !GetJointWorldTransform( victim->GetBindJoint( ), gameLocal.time, origin, rotation ) ) {
			ReleaseVictimJK3( false );
			return;
		}
		point = ( point - origin ) * rotation.Transpose( );
	}
	body->SetOrigin( point );
	body->SetLinearVelocity( vec3_origin );
	if ( victim->IsType( idPlayer::Type ) && victim->health > 0 && key != "mouth" ) {
		idPlayer &player = *static_cast<idPlayer *>( victim );
		if ( !player.GetPrivateCameraView( ) ) {
			idAngles view( -lookAng.pitch, -move.current_yaw, 0 );
			if ( gameLocal.isMultiplayer ) {
				view = jkx::RancorViewJK3MP( axis, key == "head_mouth" );
			}
			player.SetViewAngles( view );
		}
	}
	if ( jkx::WampaJK3( *this ) && victim->health > 0 ) {
		const int end = victim->spawnArgs.GetInt( "monsterPoseEnd" );
		if ( !gameLocal.isMultiplayer && victim->GetGameTitle( ) == jkx::GAME_JK3 &&
			 !idStr::Icmp( victim->GetAnimator( )->CurrentAnim( ANIMCHANNEL_LEGS )->AnimFullName( ),
						   "BOTH_HANG_IDLE" ) ) {
			const int idle = jkx::WampaHoldEndJK3SP( gameLocal.time, end, true, false );
			jkx::WriteAnimationHold( victim->spawnArgs, { idle, idle } );
		} else if ( gameLocal.time >= end ) {
			jkx::MonsterPoseJK3( *victim, "BOTH_HANG_IDLE" );
		}
	}
	victim->UpdateVisuals( );
}
