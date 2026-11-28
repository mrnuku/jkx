#include "../../Game_local.h"
#include "SeveredHand.h"
#include "SaberBlade.h"
#include "WeaponSaber.h"
#include "../ai/Jedi.h"

CLASS_DECLARATION( idAnimatedEntity, jkxSeveredHand )
END_CLASS

static idCVar g_dismemberment( "g_dismemberment", "3", CVAR_GAME | CVAR_INTEGER | CVAR_ARCHIVE,
							   "Outcast dismemberment level (0 disables severed limbs)" );

void jkxSeveredHand::Capture( idActor &actor, pose_t &frame ) {
	if ( !g_dismemberment.GetInteger( ) || cvarSystem->GetCVarBool( "ui_iscensored" ) ) {
		return;
	}
	idAnimator &pose = *actor.GetAnimator( );
	frame.joints.SetNum( pose.NumJoints( ) );
	for ( int i = 0; i < frame.joints.Num( ); ++i ) {
		idVec3 pos;
		idMat3 orientation;
		pose.GetJointTransform( static_cast<jointHandle_t>( i ), gameLocal.time, pos, orientation );
		frame.joints[ i ].SetRotation( orientation );
		frame.joints[ i ].SetTranslation( pos );
	}
	frame.origin	  = actor.GetRenderEntity( )->origin;
	frame.axis		  = actor.GetRenderEntity( )->axis;
	frame.velocity	  = actor.GetPhysics( )->GetLinearVelocity( );
	frame.actorOrigin = jkx::OutcastActorOrigin( actor );
	if ( actor.IsType( idPlayer::Type ) && !actor.spawnArgs.GetBool( "saber_inflight" ) ) {
		rvWeapon *weapon = static_cast<idPlayer &>( actor ).weapon;
		if ( weapon && weapon->IsType( jkxWeaponSaber::Type ) ) {
			idAnimatedEntity *hilt = weapon->GetWorldModel( );
			if ( hilt && hilt->GetBindMaster( ) == &actor && hilt->GetBindJoint( ) != INVALID_JOINT &&
				 weapon->spawnArgs.GetVector( "saber_hand_origin", NULL, frame.hiltOrigin ) &&
				 weapon->spawnArgs.GetMatrix( "saber_hand_axis", NULL, frame.hiltAxis ) ) {
				frame.hiltModel = weapon->spawnArgs.GetString( "model_world" );
				frame.hiltJoint = hilt->GetBindJoint( );
			}
		}
	}
}

void jkxSeveredHand::Detach( idActor &actor, const pose_t &frame ) {
	renderEntity_t	   &visual = *actor.GetRenderEntity( );
	idAnimator		   &pose   = *actor.GetAnimator( );
	const jointHandle_t wrist  = pose.GetJointHandle( "rhand" );
	if ( wrist == INVALID_JOINT || !visual.hModel || visual.hModel != pose.ModelHandle( ) ||
		 frame.joints.Num( ) != pose.NumJoints( ) ) {
		return;
	}
	idStr stem = visual.hModel->Name( );
	stem.StripFileExtension( );
	const idStr	   handPath	  = stem + "_hand.md5mesh";
	const idStr	   wristPath  = stem + "_wrist.md5mesh";
	idRenderModel *handModel  = renderModelManager->CheckModel( handPath );
	idRenderModel *wristModel = renderModelManager->CheckModel( wristPath );
	if ( !handModel || !wristModel || handModel->NumJoints( ) != pose.NumJoints( ) ||
		 wristModel->NumJoints( ) != pose.NumJoints( ) ) {
		gameLocal.Warning( "No matching hand and wrist meshes for %s", stem.c_str( ) );
		return;
	}
	const idVec3	  local = frame.joints[ wrist ].ToVec3( );
	const idBounds	  bounds( idVec3( -3, -3, -6 ), idVec3( 3, 3, 6 ) );
	idVec3			  point = frame.origin + local * frame.axis;
	const idClipModel clearance( ( idTraceModel( bounds ) ) );
	for ( int i = 0; i < 3; ++i ) {
		if ( gameLocal.Contents( &actor, point, &clearance, mat3_identity, MASK_SOLID, &actor ) == 0 ) {
			break;
		}
		if ( i == 2 ) {
			return;
		}
		point.z += i == 0 ? 6.0f : -12.0f;
	}
	idDict args;
	// The animator needs the actor's model declaration for its joints and channel bindings.
	args.Set( "model", pose.ModelDef( )->GetName( ) );
	args.SetVector( "origin", point );
	jkxSeveredHand *hand = static_cast<jkxSeveredHand *>( gameLocal.SpawnEntityType( GetClassType( ), &args ) );
	if ( !hand ) {
		return;
	}
	hand->renderEntity.hModel = handModel;
	hand->modelOffset		  = -local;
	hand->wielder			  = &actor;
	for ( int i = 0; i < pose.NumJoints( ); ++i ) {
		const jointHandle_t joint = static_cast<jointHandle_t>( i );
		hand->animator.SetJointPos( joint, JOINTMOD_WORLD_OVERRIDE, frame.joints[ i ].ToVec3( ) );
		hand->animator.SetJointAxis( joint, JOINTMOD_WORLD_OVERRIDE, frame.joints[ i ].ToMat3( ) );
	}
	idPhysics_RigidBody &physics = hand->body;
	physics.SetSelf( hand );
	physics.SetClipModel( new idClipModel( idTraceModel( bounds ) ), 1.0f );
	physics.SetOrigin( point );
	physics.SetAxis( frame.axis );
	physics.SetGravity( actor.GetPhysics( )->GetGravity( ) );
	physics.SetContents( CONTENTS_CORPSE );
	physics.SetClipMask( MASK_SOLID );
	physics.SetBouncyness( 0.5f );
	physics.SetFriction( 0.6f, 0.6f, 0.6f );
	hand->SetPhysics( &physics );
	idVec3 direction = point - frame.actorOrigin;
	direction.Normalize( );
	physics.SetLinearVelocity( frame.velocity + direction * 200.0f );
	const float pitch = gameLocal.random.RandomInt( 601 ) - 300;
	const float yaw	  = gameLocal.random.RandomInt( 1601 ) - 800;
	physics.SetAngularVelocity( idVec3( 0, DEG2RAD( pitch ), DEG2RAD( yaw ) ) );
	hand->BecomeActive( TH_THINK | TH_PHYSICS );
	hand->UpdateVisuals( );
	visual.hModel = wristModel;
	actor.UpdateVisuals( );
	bool heldHilt = actor.IsType( jkxJedi::Type ) && static_cast<jkxJedi &>( actor ).TransferHeldHilt( *hand );
	if ( !frame.hiltModel.IsEmpty( ) ) {
		idDict hiltArgs;
		hiltArgs.Set( "model", frame.hiltModel );
		idEntity *hilt = gameLocal.SpawnEntityType( idAnimatedEntity::GetClassType( ), &hiltArgs );
		if ( hilt ) {
			hilt->BindToJoint( hand, frame.hiltJoint, true );
			hilt->GetPhysics( )->SetContents( 0 );
			hilt->GetPhysics( )->SetOrigin( frame.hiltOrigin );
			hilt->GetPhysics( )->SetAxis( frame.hiltAxis );
			heldHilt = true;
		}
	}
	if ( cvarSystem->GetCVarBool( "d_saberBattleLog" ) ) {
		idVec3 sample;
		idMat3 sampleAxis;
		hand->GetJointWorldTransform( wrist, gameLocal.time, sample, sampleAxis );
		gameLocal.Printf( "SABER_HAND_DETACH actor=%s hand=%s wrist=%s joints=%d origin=%s poseError=%.4f hilt=%d\n",
						  actor.GetName( ), handModel->Name( ), wristModel->Name( ), hand->animator.NumJoints( ),
						  point.ToString( 2 ), ( sample - point ).Length( ), int( heldHilt ) );
	}
}

bool jkxSeveredHand::GetPhysicsToVisualTransform( idVec3 &origin, idMat3 &axis ) {
	origin = modelOffset;
	axis.Identity( );
	return true;
}

void jkxSeveredHand::Think( ) {
	idAnimatedEntity::Think( );
	if ( body.IsAtRest( ) ) {
		PostEventMS( &EV_Remove, 5000 + gameLocal.random.RandomInt( 10001 ) );
		BecomeInactive( TH_THINK );
	}
}

void jkxSeveredHand::Save( idSaveGame *savefile ) const {
	savefile->WriteStaticObject( body );
	savefile->WriteVec3( modelOffset );
	wielder.Save( savefile );
	if ( cvarSystem->GetCVarBool( "d_saberBattleLog" ) && wielder.GetEntity( ) &&
		 wielder.GetEntity( )->GetRenderEntity( )->hModel ) {
		gameLocal.Printf( "SABER_HAND_SAVE wrist=%s origin=%s velocity=%s\n",
						  wielder.GetEntity( )->GetRenderEntity( )->hModel->Name( ), body.GetOrigin( ).ToString( 3 ),
						  body.GetLinearVelocity( ).ToString( 3 ) );
	}
}

void jkxSeveredHand::Restore( idRestoreGame *savefile ) {
	savefile->ReadPhysicsObject( body, this );
	savefile->ReadVec3( modelOffset );
	wielder.Restore( savefile );
	RestorePhysics( &body );
	if ( cvarSystem->GetCVarBool( "d_saberBattleLog" ) && wielder.GetEntity( ) &&
		 wielder.GetEntity( )->GetRenderEntity( )->hModel ) {
		gameLocal.Printf( "SABER_HAND_RESTORE wrist=%s origin=%s velocity=%s\n",
						  wielder.GetEntity( )->GetRenderEntity( )->hModel->Name( ), body.GetOrigin( ).ToString( 3 ),
						  body.GetLinearVelocity( ).ToString( 3 ) );
	}
}
