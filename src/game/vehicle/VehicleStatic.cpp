//----------------------------------------------------------------
// VehicleStatic.cpp
//
// Copyright 2002-2004 Raven Software
//----------------------------------------------------------------




#include "../Game_local.h"
#include "VehicleStatic.h"
#include "../Projectile.h"

CLASS_DECLARATION( rvVehicle, rvVehicleStatic )
	EVENT( AI_ScriptedAnim, rvVehicleStatic::Event_ScriptedAnim )
	EVENT( AI_ScriptedDone,	rvVehicleStatic::Event_ScriptedDone )
	EVENT( AI_ScriptedStop,	rvVehicleStatic::Event_ScriptedStop )
END_CLASS

rvVehicleStatic::rvVehicleStatic ( void ) {
}

rvVehicleStatic::~rvVehicleStatic ( void ) {
}

/*
================
rvVehicleStatic::Spawn
================
*/
void rvVehicleStatic::Spawn( void ) {
	BecomeActive( TH_THINK );		
}

/*
================
rvVehicleStatic::AddDriver
================
*/
int rvVehicleStatic::AddDriver ( int position, idActor* driver ) {
	int pos = rvVehicle::AddDriver( position, driver );
	
	if( pos < 0 ) {
		return pos;
	}

	if( GetHud() ) {
		GetHud()->HandleNamedEvent( "hideGunInfo" );
	}

	return pos;
}

/*
================
rvVehicleStatic::RemoveDriver
================
*/
bool rvVehicleStatic::RemoveDriver ( int position, bool force ) {
	bool result = rvVehicle::RemoveDriver( position, force );

	if( !result ) {
		return result;
	}

	if( GetHud() ) {
		GetHud()->HandleNamedEvent( "showGunInfo" );
	}

	return result;
}

/*
================
rvVehicleStatic::UpdateHUD
================
*/
void rvVehicleStatic::UpdateHUD( idActor* driver, idUserInterface* gui ) {
	if( driver && driver->IsType( idPlayer::GetClassType() ) ) {
		static_cast<idPlayer*>(driver)->UpdateHudStats( gui );
	}
}

/*
================
rvVehicleStatic::Event_ScriptedAnim
================
*/
void rvVehicleStatic::Event_ScriptedAnim( const char* animname, int blendFrames, bool loop, bool endWithIdle ) {
	vfl.endWithIdle = endWithIdle;
	if ( loop ) {
		PlayCycle ( ANIMCHANNEL_TORSO, animname, blendFrames );
	} else {
		PlayAnim ( ANIMCHANNEL_TORSO, animname, blendFrames );
	}
	vfl.scripted = true;
}

/*
================
rvVehicleStatic::Event_ScriptedDone
================
*/
void rvVehicleStatic::Event_ScriptedDone( void ) {
	idThread::ReturnInt( !vfl.scripted );
}

/*
================
rvVehicleStatic::Event_ScriptedStop
================
*/
void rvVehicleStatic::Event_ScriptedStop( void ) {
	vfl.scripted = false;

	if ( vfl.endWithIdle ) {
		PlayCycle( ANIMCHANNEL_TORSO, spawnArgs.GetString( "idle" ), 2 );
	}
}

class rvWeaponJKXEmplaced : public rvVehicleWeapon {
public:
	CLASS_PROTOTYPE( rvWeaponJKXEmplaced );

	void Spawn( );
	void RunPostPhysics( ) override;
	bool Fire( ) override;
	bool GetNominalShotRay( idVec3 &muzzle, idVec3 &forward ) const;
};

CLASS_DECLARATION( rvVehicleWeapon, rvWeaponJKXEmplaced )
END_CLASS

void rvWeaponJKXEmplaced::Spawn( ) {
	currentAmmo = idMath::ClampInt( 0, 1000000, parent->spawnArgs.GetInt( "jkx_emplaced_ammo", "999" ) );
	const char *convertedName = spawnArgs.GetString( "def_jkx_projectile" );
	if ( convertedName[ 0 ] != '\0' ) {
		const idDict *converted = gameLocal.FindEntityDefDict( convertedName, false );
		if ( converted != NULL ) {
			projectileDef = converted;
			spawnArgs.Set( "def_projectile", convertedName );
		}
	}
}

void rvWeaponJKXEmplaced::RunPostPhysics( ) {
	if ( !IsActive( ) || !position->IsOccupied( ) ||
		 ( position->mInputCmd.buttons & ( BUTTON_ATTACK | BUTTON_ZOOM ) ) == 0 || gameLocal.time < nextFireTime ) {
		return;
	}
	if ( Fire( ) ) {
		nextFireTime = gameLocal.time + fireDelay;
	}
}

bool rvWeaponJKXEmplaced::Fire( ) {
	rvVehicle *gun	  = parent.GetEntity( );
	idActor	  *driver = position->GetDriver( );
	if ( gun == NULL || driver == NULL || driver->health <= 0 || currentAmmo <= 0 || !gun->IsShootingEnabled( ) ||
		 gun->spawnArgs.GetBool( "jkx_inactive" ) || projectileDef == NULL ) {
		return false;
	}
	const int barrel = jointIndex & 1;
	idVec3	  muzzle;
	idVec3	  forward;
	if ( !GetNominalShotRay( muzzle, forward ) ) {
		gameLocal.Warning( "JKX: mounted gun '%s' has no valid converted muzzle %d", gun->GetName( ), barrel + 1 );
		currentAmmo = 0;
		return false;
	}
	idEntity *entity = NULL;
	if ( !gameLocal.SpawnEntityDef( *projectileDef, &entity ) || entity == NULL ||
		 !entity->IsType( idProjectile::Type ) ) {
		if ( entity != NULL ) {
			entity->PostEventMS( &EV_Remove, 0 );
		}
		gameLocal.Warning( "JKX: mounted gun '%s' cannot create its projectile", gun->GetName( ) );
		currentAmmo = 0;
		return false;
	}
	idProjectile *projectile = static_cast<idProjectile *>( entity );
	projectile->Create( driver, muzzle, forward, gun, driver );
	projectile->Launch( muzzle, forward, vec3_origin );
	idAnimator *gunAnimator	  = gun->GetAnimator( );
	const int	fireAnimation = gunAnimator->GetAnim( "fire" );
	if ( fireAnimation != 0 ) {
		gunAnimator->PlayAnim( ANIMCHANNEL_ALL, fireAnimation, gameLocal.time, 0 );
		gunAnimator->ForceUpdate( );
		gun->UpdateVisuals( );
	}
	const idSoundShader *shot = declManager->FindSound( "jkx_emplaced_fire", false );
	if ( shot != NULL ) {
		gun->StartSoundShader( shot, SND_CHANNEL_WEAPON, 0, false, NULL );
	}
	gameLocal.AlertAI( driver );

	jointIndex = 1 - barrel;
	--currentAmmo;
	gun->spawnArgs.SetInt( "jkx_emplaced_shots", gun->spawnArgs.GetInt( "jkx_emplaced_shots" ) + 1 );
	gun->spawnArgs.SetInt( "jkx_emplaced_last_barrel", barrel + 1 );
	gun->spawnArgs.SetVector( "jkx_emplaced_last_muzzle", muzzle );
	return true;
}

static bool JKXEmplacedMuzzleRay( rvVehicle &gun, int barrel, idVec3 &muzzle, idVec3 &forward ) {
	const char *const	boneKeys[]	 = { "jkx_muzzle1_bone", "jkx_muzzle2_bone" };
	const char *const	offsetKeys[] = { "jkx_muzzle1_offset", "jkx_muzzle2_offset" };
	const char *const	axisKeys[]	 = { "jkx_muzzle1_axis", "jkx_muzzle2_axis" };
	const jointHandle_t joint = gun.GetAnimator( )->GetJointHandle( gun.spawnArgs.GetString( boneKeys[ barrel ] ) );
	idVec3				offset;
	idMat3				tagAxis;
	idMat3				jointAxis;
	if ( joint == INVALID_JOINT || !gun.spawnArgs.GetVector( offsetKeys[ barrel ], NULL, offset ) ||
		 !gun.spawnArgs.GetMatrix( axisKeys[ barrel ], NULL, tagAxis ) ||
		 !gun.GetJointWorldTransform( joint, gameLocal.time, muzzle, jointAxis ) ) {
		return false;
	}
	muzzle += offset * jointAxis;
	forward = tagAxis[ 1 ] * jointAxis;
	return forward.Normalize( ) > 0.001f;
}

bool rvWeaponJKXEmplaced::GetNominalShotRay( idVec3 &muzzle, idVec3 &forward ) const {
	rvVehicle *gun = parent.GetEntity( );
	return gun != NULL && JKXEmplacedMuzzleRay( *gun, jointIndex & 1, muzzle, forward );
}

CLASS_DECLARATION( rvVehicleStatic, rvJKXEmplaced )
EVENT( EV_Activate, rvJKXEmplaced::Event_Mount )
END_CLASS

void rvJKXEmplaced::Spawn( ) {
	if ( gameLocal.world == NULL || gameLocal.isMultiplayer ||
		 idStr::Icmp( gameLocal.world->spawnArgs.GetString( "jkx_title" ), "jk2" ) != 0 ) {
		PostEventMS( &EV_Remove, 0 );
		return;
	}
	if ( GetNumPositions( ) != 1 ) {
		gameLocal.Error( "JKX: mounted gun '%s' requires one seat", GetName( ) );
		return;
	}
	rvVehiclePosition *seat = GetPosition( 0 );
	seat->mDriverJoint		= animator.GetJointHandle( spawnArgs.GetString( "jkx_seat_bone" ) );
	if ( seat->mDriverJoint == INVALID_JOINT || !spawnArgs.GetVector( "jkx_seat_offset", NULL, seat->mDriverOffset ) ) {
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
		 !JKXEmplacedMuzzleRay( *this, 0, neutralOrigin, neutralForward ) ) {
		gameLocal.Error( "JKX: mounted gun '%s' has no converted aim basis", GetName( ) );
		return;
	}
	spawnArgs.SetMatrix( "jkx_emplaced_rest_swivel", neutralSwivel );
	spawnArgs.SetVector( "jkx_emplaced_rest_forward", neutralForward * GetPhysics( )->GetAxis( ).Transpose( ) );
	spawnArgs.SetAngles( "jkx_emplaced_start_aim", GetPhysics( )->GetAxis( ).ToAngles( ) );
	GetPhysics( )->SetClipBox( idBounds( idVec3( -30, -30, -5 ), idVec3( 30, 30, 60 ) ), 1 );
	GetPhysics( )->SetContents( CONTENTS_BODY | CONTENTS_RENDERMODEL );
	fl.usable	  = true;
	fl.takedamage = health > 0 && spawnArgs.GetBool( "jkx_emplaced_vulnerable" );
	SetJKXPowered( !spawnArgs.GetBool( "jkx_inactive" ) );
}

void rvJKXEmplaced::SetJKXPowered( bool powered ) {
	spawnArgs.SetBool( "jkx_inactive", !powered );
	SetShaderParm( 10, powered && health > 0 ? 0.0f : 1.0f );
}

int rvJKXEmplaced::AddDriver( int position, idActor *driver ) {
	if ( position != 0 || driver == NULL || driver != gameLocal.GetLocalPlayer( ) || driver->health <= 0 ||
		 health <= 0 || spawnArgs.GetBool( "jkx_inactive" ) ) {
		return -1;
	}
	const int added = rvVehicleStatic::AddDriver( position, driver );
	if ( added >= 0 ) {
		const rvVehiclePosition *seat = GetPosition( added );
		// Raven follows the seat bolt for position and player aim for body yaw.
		driver->BindToJoint( this, seat->mDriverJoint, false );
		driver->GetPhysics( )->SetOrigin( seat->mDriverOffset );
		idAnimator *driverAnimator = driver->GetAnimator( );
		const int	sit			   = driverAnimator->GetAnim( "BOTH_GUNSIT1" );
		if ( sit != 0 ) {
			driverAnimator->ClearAllAnims( gameLocal.time, 0 );
			driverAnimator->CycleAnim( ANIMCHANNEL_ALL, sit, gameLocal.time, 0 );
		}
		static_cast<idPlayer *>( driver )->SetViewAngles( spawnArgs.GetAngles( "jkx_emplaced_start_aim", "0 0 0" ) );
	}
	return added;
}

void rvJKXEmplaced::SetInput( int position, const usercmd_t &cmd, const idAngles &angles ) {
	const rvVehiclePosition *seat = GetPosition( position );
	if ( !seat->fl.inputValid || seat->mInputAngles != angles ) {
		// Raven applies yaw to the chair and pitch to its authored swivel.
		const idVec3 neutralForward = spawnArgs.GetVector( "jkx_emplaced_rest_forward", "1 0 0" );
		const float	 neutralYaw		= neutralForward.ToYaw( );
		const idMat3 chairAxis		= idAngles( 0.0f, angles.yaw - neutralYaw, 0.0f ).ToMat3( );
		SetAxis( chairAxis );
		const idMat3 modelAim	   = angles.ToMat3( ) * chairAxis.Transpose( );
		const idMat3 neutralAim	   = neutralForward.ToMat3( );
		const idMat3 neutralSwivel = spawnArgs.GetMatrix( "jkx_emplaced_rest_swivel" );
		animator.SetJointAxis( seat->mDriverJoint, JOINTMOD_WORLD_OVERRIDE,
							   neutralSwivel * ( neutralAim.Transpose( ) * modelAim ) );
		animator.ForceUpdate( );
		UpdateVisuals( );
	}
	rvVehicleStatic::SetInput( position, cmd, angles );
}

void rvJKXEmplaced::GetEyePosition( int position, idVec3 &origin, idMat3 &axis ) {
	const rvVehiclePosition *seat = GetPosition( position );
	if ( !GetJointWorldTransform( seat->mDriverJoint, gameLocal.time, origin, axis ) ) {
		rvVehicleStatic::GetEyePosition( position, origin, axis );
		return;
	}
	origin += seat->mDriverOffset * axis;
	const idMat3 aim = seat->fl.inputValid ? seat->mInputAngles.ToMat3( ) : GetPhysics( )->GetAxis( );
	idMat3		 seatTag;
	if ( spawnArgs.GetMatrix( "jkx_seat_axis", NULL, seatTag ) ) {
		const idMat3 seatWorld = seatTag * axis;
		origin -= seatWorld[ 1 ] * 20.0f + seatWorld[ 2 ] * 35.0f;
	} else {
		origin -= aim[ 0 ] * 20.0f;
		origin += aim[ 2 ] * 35.0f;
	}
	axis = aim;
}

bool rvJKXEmplaced::GetNominalShotRay( idVec3 &origin, idVec3 &forward ) {
	rvVehicleWeapon *active = GetPosition( 0 )->GetActiveWeapon( );
	return active != NULL && active->IsType( rvWeaponJKXEmplaced::Type ) &&
		   static_cast<rvWeaponJKXEmplaced *>( active )->GetNominalShotRay( origin, forward );
}

void rvJKXEmplaced::Damage( idEntity *inflictor, idEntity *attacker, const idVec3 &dir, const char *damageDefName,
							float damageScale, int location ) {
	if ( !fl.takedamage ) {
		return;
	}
	const idActor *driver = GetPosition( 0 )->GetDriver( );
	if ( driver != NULL && attacker != NULL && attacker->IsType( idActor::Type ) &&
		 static_cast<const idActor *>( attacker )->team == driver->team ) {
		return;
	}
	idEntity::Damage( inflictor, attacker, dir, damageDefName, damageScale, location );
}

void rvJKXEmplaced::Killed( idEntity *inflictor, idEntity *attacker, int damage, const idVec3 &dir, int location ) {
	fl.takedamage = false;
	SetShaderParm( 10, 1.0f );
	idActor *driver = GetPosition( 0 )->GetDriver( );
	if ( driver != NULL && driver->IsType( idPlayer::Type ) ) {
		// The scripted exit queues an event for living riders. The stock
		// destruction path would kill a rider still seated when it runs.
		static_cast<idPlayer *>( driver )->ExitVehicle( true );
	}
	rvVehicleStatic::Killed( inflictor, attacker, damage, dir, location );
}

void rvJKXEmplaced::Event_Mount( idEntity *activator ) {
	if ( activator != NULL && activator == gameLocal.GetLocalPlayer( ) ) {
		static_cast<idPlayer *>( activator )->EnterVehicle( this );
	}
}
