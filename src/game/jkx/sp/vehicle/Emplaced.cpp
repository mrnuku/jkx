// Copyright (C) 2026 JKX
#include "../../../Game_local.h"
#include "../../../vehicle/VehicleStatic.h"
#include "Emplaced.h"
#include "../camera/Interface.h"
#include "../../vehicle/Boarding.h"
#include "WeaponEmplaced.h"
#include "../../common/entity/BreakableCallbacks.h"
#include "EmplacedPolicy.h"

static const idEventDef EV_EmplacedBlow( "<emplacedBlow>", NULL );
static const idEventDef EV_EmplacedSmoke( "<emplacedSmoke>", NULL );


CLASS_DECLARATION( rvVehicleStatic, jkxEmplaced )
EVENT( EV_EmplacedBlow, jkxEmplaced::Event_Blow )
EVENT( EV_EmplacedSmoke, jkxEmplaced::Event_Smoke )
EVENT( EV_Activate, jkxEmplaced::Event_Mount )
END_CLASS

void jkxEmplaced::Spawn( ) {
	if ( gameLocal.world == NULL || gameLocal.isMultiplayer || GetGameTitle( ) == jkx::TITLE_UNSET ||
		 ( spawnArgs.GetBool( "emplaced_eweb" ) && !EWeb( ) ) ) {
		PostEventMS( &EV_Remove, 0 );
		return;
	}
	const int skill = idMath::ClampInt( 0, 2, g_skill.GetInteger( ) );
	if ( spawnArgs.GetInt( "spawn_excluded_skills" ) & ( 1 << skill ) ) {
		spawnArgs.Delete( "source_targetname" );
		PostEventMS( &EV_Remove, 0 );
		return;
	}
	const char *binding = spawnArgs.GetString( "def_emplaced" );
	if ( *binding ) {
		const idDict *args = gameLocal.FindEntityDefDict( binding, false );
		if ( !args ) {
			gameLocal.Error( "JKX: mounted gun '%s' lacks binding '%s'", GetName( ), binding );
			return;
		}
		spawnArgs.SetDefaults( args );
	}
	if ( GetNumPositions( ) != 1 ) {
		gameLocal.Error( "JKX: mounted gun '%s' requires one seat", GetName( ) );
		return;
	}
	rvVehiclePosition *seat = GetPosition( 0 );
	seat->mDriverJoint		= animator.GetJointHandle( spawnArgs.GetString( "seat_bone" ) );
	if ( seat->mDriverJoint == INVALID_JOINT || !spawnArgs.GetVector( "seat_offset", NULL, seat->mDriverOffset ) ) {
		gameLocal.Error( "JKX: mounted gun '%s' has no converted seat", GetName( ) );
		return;
	}
	const int idle = animator.GetAnim( "idle" );
	if ( idle == 0 ) {
		gameLocal.Error( "JKX: mounted gun '%s' has no converted rest pose", GetName( ) );
		return;
	}
	animator.CycleAnim( ANIMCHANNEL_ALL, idle, gameLocal.time, 0 );
	idVec3 neutralOrigin;
	idVec3 neutralForward;
	idMat3 neutralSwivel;
	if ( !animator.GetJointTransform( seat->mDriverJoint, gameLocal.time, neutralOrigin, neutralSwivel ) ||
		 !EmplacedMuzzleRay( *this, 0, neutralOrigin, neutralForward ) ) {
		gameLocal.Error( "JKX: mounted gun '%s' has no converted aim basis", GetName( ) );
		return;
	}
	spawnArgs.SetMatrix( "emplaced_rest_swivel", neutralSwivel );
	spawnArgs.SetVector( "emplaced_rest_forward", neutralForward * GetPhysics( )->GetAxis( ).Transpose( ) );
	const idAngles start = spawnArgs.FindKey( "source_angles" ) ? spawnArgs.GetAngles( "source_angles" )
																: GetPhysics( )->GetAxis( ).ToAngles( );
	spawnArgs.SetAngles( "emplaced_start_aim", start );
	spawnArgs.SetFloat( "emplaced_last_pitch", start.pitch );
	if ( EWeb( ) ) {
		const jointHandle_t yaw = animator.GetJointHandle( "cannon_Yrot" );
		idMat3				swivel;
		if ( yaw == INVALID_JOINT || !animator.GetJointTransform( yaw, gameLocal.time, neutralOrigin, swivel ) ) {
			gameLocal.Error( "JKX: E-Web '%s' lacks cannon_Yrot", GetName( ) );
			return;
		}
		spawnArgs.SetMatrix( "emplaced_rest_yaw", swivel );
		GetPhysics( )->SetClipBox( idBounds( idVec3( -12, -12, -24 ), idVec3( 12, 12, 24 ) ), 1 );
	} else {
		GetPhysics( )->SetClipBox( idBounds( idVec3( -30, -30, -5 ), idVec3( 30, 30, 60 ) ), 1 );
	}
	GetPhysics( )->SetContents( CONTENTS_BODY | CONTENTS_RENDERMODEL );
	fl.usable		= true;
	const int flags = spawnArgs.GetInt( "spawnflags" );
	fl.takedamage	= health > 0 && ( jkx::EmplacedVulnerable( EWeb( ), flags ) ||
									  ( !EWeb( ) && spawnArgs.GetBool( "emplaced_vulnerable" ) ) );
	SetPowered( !( flags & 1 ) && !spawnArgs.GetBool( "inactive" ) );
}

void jkxEmplaced::SetPowered( bool powered ) {
	spawnArgs.SetBool( "inactive", !powered );
	SetShaderParm( 10, powered && health > 0 ? 0.0f : 1.0f );
}

bool jkxEmplaced::EWeb( ) const {
	return GetGameTitle( ) == jkx::GAME_JK3 && spawnArgs.GetBool( "emplaced_eweb" );
}

bool jkxEmplaced::CanDismount( ) const {
	return jkx::EmplacedUseReady( gameLocal.time, spawnArgs.GetInt( "emplaced_delay" ) );
}

bool jkxEmplaced::CanMount( const idActor &driver ) const {
	if ( gameLocal.isMultiplayer || !CanDismount( ) || driver.IsInVehicle( ) || !GetNumPositions( ) ||
		 GetPosition( 0 )->IsOccupied( ) ||
		 !jkx::CanBoardDriverSeat( 0, true, driver.health, health, spawnArgs.GetBool( "inactive" ) ) ) {
		return false;
	}
	const bool player = driver.IsType( idPlayer::Type );
	idVec3	   view	  = player ? static_cast<const idPlayer &>( driver ).viewAngles.ToForward( ) : driver.viewAxis[ 0 ];
	idVec3	   aim	  = spawnArgs.GetAngles( "emplaced_start_aim", "0 0 0" ).ToForward( );
	if ( EWeb( ) ) {
		view.z = 0.0f;
		aim.z  = 0.0f;
	}
	return jkx::EmplacedFacing( EWeb( ), player, driver.IsCrouching( ), spawnArgs.GetInt( "spawnflags" ), view * aim );
}

int jkxEmplaced::AddDriver( int position, idActor *driver ) {
	if ( position != 0 || !driver || !CanMount( *driver ) ) {
		return -1;
	}
	const int added = rvVehicleStatic::AddDriver( position, driver );
	if ( added < 0 ) {
		return added;
	}
	if ( driver == gameLocal.GetLocalPlayer( ) ) {
		// Outcast's original RunEmplacedWeapon ignores Jump despite the
		// shared camera prompt. Back exits the chair in both campaigns.
		jkx::CenterPrintSP( GetGameTitle( ) == jkx::GAME_JK3 ? "#str_91130204" : "#str_990002",
							jkx::ExitViewYSP( false ) );
	}
	spawnArgs.SetInt( "emplaced_delay", gameLocal.time );
	const rvVehiclePosition *seat	= GetPosition( added );
	rvVehicleWeapon			*weapon = GetPosition( added )->GetActiveWeapon( );
	if ( weapon && weapon->IsType( jkxWeaponEmplaced::Type ) ) {
		static_cast<jkxWeaponEmplaced *>( weapon )->Load( *driver );
	}
	const bool	player = driver->IsType( idPlayer::Type );
	idAnimator *body   = driver->GetAnimator( );
	body->ClearAllAnims( gameLocal.time, 0 );
	const int sit = body->GetAnim( "BOTH_GUNSIT1" );
	if ( sit ) {
		body->CycleAnim( EWeb( ) ? ANIMCHANNEL_TORSO : ANIMCHANNEL_ALL, sit, gameLocal.time, 0 );
	}
	if ( EWeb( ) ) {
		const int stand = body->GetAnim( "BOTH_STAND1" );
		if ( stand ) {
			body->CycleAnim( ANIMCHANNEL_LEGS, stand, gameLocal.time, 0 );
		}
		spawnArgs.SetVector( "emplaced_last_stance", driver->GetPhysics( )->GetOrigin( ) );
	} else {
		// The chair follows its seat bolt. An E-Web operator remains on the
		// floor and moves around the gun instead.
		driver->BindToJoint( this, seat->mDriverJoint, false );
		driver->GetPhysics( )->SetOrigin( seat->mDriverOffset );
		if ( player ) {
			static_cast<idPlayer *>( driver )->SetViewAngles( spawnArgs.GetAngles( "emplaced_start_aim", "0 0 0" ) );
		}
	}
	StartSound( "snd_mount", SND_CHANNEL_ANY, 0, false, NULL );
	if ( jkx::EmplacedUseScript( GetGameTitle( ) == jkx::GAME_JK3, player, spawnArgs.GetInt( "spawnflags" ) ) ) {
		jkx::BreakableBehavior( *this, "function" );
	}
	return added;
}

bool jkxEmplaced::RemoveDriver( int position, bool force ) {
	const rvVehiclePosition *seat = position == 0 ? GetPosition( position ) : NULL;
	if ( !seat || !seat->GetDriver( ) ) {
		return false;
	}
	idAngles   last	 = seat->fl.inputValid ? seat->mInputAngles : spawnArgs.GetAngles( "emplaced_start_aim", "0 0 0" );
	idPlayer  *local = gameLocal.GetLocalPlayer( );
	const bool localDriver = seat->GetDriver( ) == local;
	if ( !rvVehicleStatic::RemoveDriver( position, force ) ) {
		return false;
	}
#ifndef _XENON
	// A forced dismount can hand control straight to a cinematic,
	// before the player's on-foot sensitivity update runs.
	if ( localDriver ) {
		pm_isZoomed.SetInteger( local->IsZoomed( ) ? pm_zoomedSlow.GetInteger( ) : 0 );
	}
#endif
	if ( !EWeb( ) ) {
		last.pitch = 0.0f;
	}
	spawnArgs.SetAngles( "emplaced_start_aim", last );
	spawnArgs.SetInt( "emplaced_delay", gameLocal.time );
	spawnArgs.Delete( "emplaced_moving_until" );
	StopSound( SND_CHANNEL_BODY, false );
	StartSound( "snd_dismount", SND_CHANNEL_ANY, 0, false, NULL );
	return true;
}

void jkxEmplaced::PositionEWebUser( idActor &driver, const idAngles &angles ) {
	idVec3 pivot;
	idMat3 axis;
	if ( !GetJointWorldTransform( GetPosition( 0 )->mDriverJoint, gameLocal.time, pivot, axis ) ) {
		return;
	}
	// EWebPositionUser first steps up, tries the desired endpoint, and
	// only sweeps sideways if a player would end up inside an obstruction.
	const idVec3	   step( 0, 0, 18 );
	idPhysics		  *body	  = driver.GetPhysics( );
	const idVec3	   start  = body->GetOrigin( );
	const int		   mask	  = body->GetClipMask( );
	const idClipModel *clip	  = body->GetClipModel( );
	const bool		   player = driver.IsType( idPlayer::Type );
	idVec3			   end	  = pivot - idAngles( 0, angles.yaw, 0 ).ToForward( ) * 44.0f;
	trace_t			   trace;
	if ( !player || !gameLocal.Contents( &driver, start, clip, mat3_identity, mask, &driver ) ) {
		gameLocal.Translation( &driver, trace, start, start + step, clip, mat3_identity, mask, &driver );
		const idVec3 raised = trace.endpos;
		end.z				= raised.z;
		if ( !player || gameLocal.Contents( &driver, end, clip, mat3_identity, mask, &driver ) ) {
			gameLocal.Translation( &driver, trace, raised, end, clip, mat3_identity, mask, &driver );
			if ( trace.fraction <= 0.0f ) {
				return;
			}
			end = trace.endpos;
		}
	} else {
		// With the starting hull embedded, Raven uses the joint height
		// directly. Translate its center anchor to the native hull origin.
		end.z -= 24.0f + body->GetBounds( )[ 0 ].z;
	}
	if ( gameLocal.Contents( &driver, end, clip, mat3_identity, mask, &driver ) ) {
		return;
	}
	gameLocal.Translation( &driver, trace, end, end - step, clip, mat3_identity, mask, &driver );
	const idVec3 travel	  = trace.endpos - spawnArgs.GetVector( "emplaced_last_stance" );
	idAnimator	*bodyAnim = driver.GetAnimator( );
	if ( travel.LengthSqr( ) > 16.0f ) {
		spawnArgs.SetVector( "emplaced_last_stance", trace.endpos );
		const int strafe =
			bodyAnim->GetAnim( travel * angles.ToMat3( )[ 1 ] < 0 ? "BOTH_STRAFE_RIGHT1" : "BOTH_STRAFE_LEFT1" );
		if ( strafe ) {
			bodyAnim->PlayAnim( ANIMCHANNEL_LEGS, strafe, gameLocal.time, 0 );
		}
	} else if ( bodyAnim->CurrentAnim( ANIMCHANNEL_LEGS )->IsDone( gameLocal.time ) ) {
		const int stand = bodyAnim->GetAnim( "BOTH_STAND1" );
		if ( stand ) {
			bodyAnim->CycleAnim( ANIMCHANNEL_LEGS, stand, gameLocal.time, 0 );
		}
	}
	body->SetOrigin( trace.endpos );
}

void jkxEmplaced::SetInput( int position, const usercmd_t &cmd, const idAngles &angles ) {
	const rvVehiclePosition *seat = GetPosition( position );
	if ( !seat->fl.inputValid || seat->mInputAngles != angles ) {
		spawnArgs.SetFloat( "emplaced_last_pitch", angles.pitch );
		// Raven applies yaw to the chair and pitch to its authored swivel.
		const idVec3 neutralForward = spawnArgs.GetVector( "emplaced_rest_forward", "1 0 0" );
		const float	 neutralYaw		= neutralForward.ToYaw( );
		const idMat3 chairAxis		= idAngles( 0.0f, angles.yaw - neutralYaw, 0.0f ).ToMat3( );
		if ( EWeb( ) ) {
			// Its tripod stays planted. Rotate the cannon in model space.
			const idMat3 yaw = spawnArgs.GetMatrix( "emplaced_rest_yaw" );
			animator.SetJointAxis( animator.GetJointHandle( "cannon_Yrot" ), JOINTMOD_WORLD_OVERRIDE,
								   yaw * chairAxis * GetPhysics( )->GetAxis( ).Transpose( ) );
		} else {
			SetAxis( chairAxis );
		}
		const idMat3 modelAim	   = angles.ToMat3( ) * GetPhysics( )->GetAxis( ).Transpose( );
		const idMat3 neutralAim	   = neutralForward.ToMat3( );
		const idMat3 neutralSwivel = spawnArgs.GetMatrix( "emplaced_rest_swivel" );
		animator.SetJointAxis( seat->mDriverJoint, JOINTMOD_WORLD_OVERRIDE,
							   neutralSwivel * ( neutralAim.Transpose( ) * modelAim ) );
		animator.ForceUpdate( );
		UpdateVisuals( );
		if ( !spawnArgs.GetInt( "emplaced_moving_until" ) ) {
			StartSound( "snd_move", SND_CHANNEL_BODY, 0, false, NULL );
		}
		spawnArgs.SetInt( "emplaced_moving_until", gameLocal.time + 100 );
	} else if ( spawnArgs.GetInt( "emplaced_moving_until" ) &&
				gameLocal.time >= spawnArgs.GetInt( "emplaced_moving_until" ) ) {
		StopSound( SND_CHANNEL_BODY, false );
		spawnArgs.Delete( "emplaced_moving_until" );
	}
	if ( EWeb( ) && seat->GetDriver( ) ) {
		PositionEWebUser( *seat->GetDriver( ), angles );
	}
	rvVehicleStatic::SetInput( position, cmd, angles );
}

void jkxEmplaced::GetEyePosition( int position, idVec3 &origin, idMat3 &axis ) {
	const rvVehiclePosition *seat = GetPosition( position );
	if ( EWeb( ) && seat->GetDriver( ) ) {
		origin = seat->GetDriver( )->GetEyePosition( );
		axis   = seat->fl.inputValid ? seat->mInputAngles.ToMat3( ) : GetPhysics( )->GetAxis( );
		return;
	}
	if ( !GetJointWorldTransform( seat->mDriverJoint, gameLocal.time, origin, axis ) ) {
		rvVehicleStatic::GetEyePosition( position, origin, axis );
		return;
	}
	origin += seat->mDriverOffset * axis;
	const idMat3 aim = seat->fl.inputValid ? seat->mInputAngles.ToMat3( ) : GetPhysics( )->GetAxis( );
	// CG_RunEmplacedWeapon keeps the backoff for a remote view, but
	// only lifts the local operator above the seat.
	const idActor *driver = seat->GetDriver( );
	const bool	   remote = driver && driver->IsType( idPlayer::Type ) &&
							static_cast<const idPlayer *>( driver )->GetPrivateCameraView( ) != NULL;
	const float	   lift	  = remote ? 0.0f : 35.0f;
	idMat3		   seatTag;
	if ( spawnArgs.GetMatrix( "seat_axis", NULL, seatTag ) ) {
		const idMat3 seatWorld = seatTag * axis;
		origin -= seatWorld[ 1 ] * 20.0f + seatWorld[ 2 ] * lift;
	} else {
		origin -= aim[ 0 ] * 20.0f;
		origin += aim[ 2 ] * lift;
	}
	axis = aim;
}

bool jkxEmplaced::GetNominalShotRay( idVec3 &origin, idVec3 &forward ) {
	rvVehicleWeapon *active = GetPosition( 0 )->GetActiveWeapon( );
	return active != NULL && active->IsType( jkxWeaponEmplaced::Type ) &&
		   static_cast<jkxWeaponEmplaced *>( active )->GetNominalShotRay( origin, forward );
}

void jkxEmplaced::Damage( idEntity *inflictor, idEntity *attacker, const idVec3 &dir, const char *damageDefName,
						  float damageScale, int location ) {
	if ( !fl.takedamage ) {
		return;
	}
	// noDamageTeam informs targeting while the gun is occupied. Both
	// campaigns apply health loss to a non-client before comparing teams.
	idEntity::Damage( inflictor, attacker, dir, damageDefName, damageScale, location );
}

bool jkxEmplaced::Pain( idEntity *inflictor, idEntity *attacker, int damage, const idVec3 &dir, int location ) {
	if ( health <= 0 ) {
		return false;
	}
	idEntityPtr<idEntity> self( this );
	jkx::BreakableTarget( *this, "source_paintarget", GetPosition( 0 )->GetDriver( ) );
	if ( self.GetEntity( ) && health > 0 ) {
		jkx::BreakableBehavior( *this, "pain_function" );
	}
	return true;
}

void jkxEmplaced::Killed( idEntity *inflictor, idEntity *attacker, int damage, const idVec3 &dir, int location ) {
	if ( !fl.takedamage ) {
		return;
	}
	fl.takedamage = false;
	fl.usable	  = false;
	health		  = 0;
	// Both death paths stop the firing sequence on the lethal hit,
	// including the chair's three seconds before the delayed blast.
	animator.CycleAnim( ANIMCHANNEL_ALL, animator.GetAnim( "idle" ), gameLocal.time, 0 );
	animator.ForceUpdate( );
	UpdateVisuals( );
	spawnArgs.SetInt( "emplaced_attacker", attacker ? gameLocal.GetSpawnId( attacker ) : 0 );
	const int delay = jkx::EmplacedBlastDelay( EWeb( ) );
	if ( delay ) {
		// Raven gives the player time to climb out of the chair before the
		// blast. E-Web operators have no such grace period.
		PostEventMS( &EV_EmplacedBlow, delay );
	} else {
		Event_Blow( );
	}
}

void jkxEmplaced::Event_Blow( ) {
	idEntityPtr<idEntity> self( this );
	idEntityPtr<idEntity> attacker;
	attacker.SetSpawnId( spawnArgs.GetInt( "emplaced_attacker" ) );
	idActor *driver = GetPosition( 0 )->GetDriver( );
	SetShaderParm( 10, 1.0f );
	if ( driver ) {
		idEntityPtr<idActor> rider( driver );
		driver->spawnArgs.SetInt( "ammo_emplaced", 0 );
		driver->ProcessEvent( &AI_PostExitVehicle, true );
		if ( !self.GetEntity( ) ) {
			return;
		}
		if ( rider.GetEntity( ) && !driver->IsType( idPlayer::Type ) && driver->health > 0 ) {
			idVec3 velocity = driver->GetPhysics( )->GetLinearVelocity( ) - GetPhysics( )->GetAxis( )[ 1 ] * 140.0f;
			velocity.z		= -100.0f;
			driver->GetPhysics( )->SetLinearVelocity( velocity );
			driver->ApplyDamage( this, attacker.GetEntity( ), velocity, driver->health, INVALID_JOINT );
			if ( !self.GetEntity( ) ) {
				return;
			}
		}
	}
	jkx::BreakableTarget( *this, "source_target", attacker.GetEntity( ) );
	if ( !self.GetEntity( ) ) {
		return;
	}
	const idVec3 origin = GetPhysics( )->GetOrigin( );
	gameLocal.ExplosionDamage( *this, this, this, "emplaced_splash", origin );
	if ( !self.GetEntity( ) ) {
		return;
	}
	if ( EWeb( ) ) {
		const char *broken = spawnArgs.GetString( "broken_model" );
		if ( *broken ) {
			SetModel( broken );
		}
	} else {
		// The chair remains solid with a visibly bent swivel.
		idAngles bent;
		bent.yaw   = 4;
		bent.pitch = spawnArgs.GetFloat( "emplaced_last_pitch" ) * 0.8f + gameLocal.random.CRandomFloat( ) * 6;
		bent.roll  = gameLocal.random.CRandomFloat( ) * 7;
		animator.SetJointAxis( GetPosition( 0 )->mDriverJoint, JOINTMOD_WORLD, bent.ToMat3( ) );
		animator.ForceUpdate( );
		UpdateVisuals( );
	}
	if ( *spawnArgs.GetString( "fx_emplaced_explode" ) ) {
		gameLocal.PlayEffect( spawnArgs, "fx_emplaced_explode", origin + idVec3( 0, 0, 20 ), mat3_identity );
	}
	if ( *spawnArgs.GetString( "fx_emplaced_smoke" ) ) {
		PostEventMS( &EV_EmplacedSmoke, 50 );
	}
	jkx::BreakableBehavior( *this, "death_function" );
}

void jkxEmplaced::Event_Smoke( ) {
	const idVec3 origin = GetPhysics( )->GetOrigin( ) + idVec3( 0, 0, 35 );
	gameLocal.PlayEffect( spawnArgs, "fx_emplaced_smoke", origin, idAngles( -90, 0, 0 ).ToMat3( ) );
	PostEventMS( &EV_EmplacedSmoke, 200 + int( gameLocal.random.RandomFloat( ) * 100 ) );
}

void jkxEmplaced::Event_Mount( idEntity *activator ) {
	if ( activator && activator->IsType( idActor::Type ) ) {
		activator->ProcessEvent( &AI_EnterVehicle, this );
	}
}

#include "EmplacedExit.inl"
