#include "../Game_local.h"
#include "../Weapon.h"
#include "../Projectile.h"

class rvWeaponJKXE11 : public rvWeapon {
public:
	CLASS_PROTOTYPE( rvWeaponJKXE11 );

	void Spawn( );
	void Save( idSaveGame *savefile ) const;
	void Restore( idRestoreGame *savefile );

protected:
	struct fireProfile_t {
		float spread;
		int	  cadence;
		int	  cost;
		int	  projectiles = 1;
	};

	virtual fireProfile_t FireProfile( bool alternate ) const;
	virtual void ProcessTrigger( bool alternate );

	virtual void CancelTrigger( ) {
	}

	void FireShot( bool alternate, const fireProfile_t &profile, float power = 1.0f );

private:
	stateResult_t State_Raise( const stateParms_t &parms );
	stateResult_t State_Lower( const stateParms_t &parms );
	stateResult_t State_Idle( const stateParms_t &parms );
	CLASS_STATES_PROTOTYPE( rvWeaponJKXE11 );

	bool shotAnimating = false;
};

CLASS_DECLARATION( rvWeapon, rvWeaponJKXE11 )
END_CLASS

CLASS_STATES_DECLARATION( rvWeaponJKXE11 )
STATE( "Raise", rvWeaponJKXE11::State_Raise )
STATE( "Lower", rvWeaponJKXE11::State_Lower )
STATE( "Idle", rvWeaponJKXE11::State_Idle )
END_CLASS_STATES

void rvWeaponJKXE11::Spawn( ) {
	SetState( "Raise", 0 );
}

void rvWeaponJKXE11::Save( idSaveGame *savefile ) const {
	savefile->WriteInt( nextAttackTime );
	savefile->WriteBool( shotAnimating );
}

void rvWeaponJKXE11::Restore( idRestoreGame *savefile ) {
	savefile->ReadInt( nextAttackTime );
	savefile->ReadBool( shotAnimating );
}

rvWeaponJKXE11::fireProfile_t rvWeaponJKXE11::FireProfile( bool alternate ) const {
	return alternate ? fireProfile_t{ 1.5f, 150, 2 } : fireProfile_t{ 0.5f, 350, 1 };
}

void rvWeaponJKXE11::FireShot( bool alternate, const fireProfile_t &profile, float power ) {
	if ( !AttackWithAmmoCost( alternate, profile.projectiles, profile.spread, 0.0f, power, profile.cost, true ) ) {
		return;
	}
	nextAttackTime = gameLocal.time + profile.cadence;
	StartSound( alternate ? "snd_alt_fire" : "snd_fire", SND_CHANNEL_WEAPON, 0, false, NULL );
	PlayAnim( ANIMCHANNEL_ALL, alternate ? "altfire" : "fire", 0 );
	shotAnimating = true;
}

stateResult_t rvWeaponJKXE11::State_Raise( const stateParms_t &parms ) {
	if ( parms.stage == 0 ) {
		SetStatus( WP_RISING );
		PlayAnim( ANIMCHANNEL_ALL, "raise", parms.blendFrames );
		return SRESULT_STAGE( 1 );
	}
	if ( wsfl.lowerWeapon ) {
		SetState( "Lower", 0 );
		return SRESULT_DONE;
	}
	if ( AnimDone( ANIMCHANNEL_ALL, 0 ) ) {
		SetState( "Idle", 0 );
		return SRESULT_DONE;
	}
	return SRESULT_WAIT;
}

stateResult_t rvWeaponJKXE11::State_Lower( const stateParms_t &parms ) {
	if ( parms.stage == 0 ) {
		shotAnimating = false;
		SetStatus( WP_LOWERING );
		PlayAnim( ANIMCHANNEL_ALL, "putaway", parms.blendFrames );
		return SRESULT_STAGE( 1 );
	}
	if ( parms.stage == 1 ) {
		if ( AnimDone( ANIMCHANNEL_ALL, 0 ) ) {
			SetStatus( WP_HOLSTERED );
			return SRESULT_STAGE( 2 );
		}
		return SRESULT_WAIT;
	}
	if ( wsfl.raiseWeapon ) {
		SetState( "Raise", parms.blendFrames );
		return SRESULT_DONE;
	}
	return SRESULT_WAIT;
}

stateResult_t rvWeaponJKXE11::State_Idle( const stateParms_t &parms ) {
	if ( parms.stage == 0 ) {
		SetStatus( WP_READY );
		PlayCycle( ANIMCHANNEL_ALL, "idle", parms.blendFrames );
		return SRESULT_STAGE( 1 );
	}
	if ( wsfl.lowerWeapon ) {
		CancelTrigger( );
		SetState( "Lower", 0 );
		return SRESULT_DONE;
	}
	if ( shotAnimating && AnimDone( ANIMCHANNEL_ALL, 0 ) ) {
		PlayCycle( ANIMCHANNEL_ALL, "idle", 0 );
		shotAnimating = false;
	}
	bool alternate = false;
	if ( owner == NULL || wfl.disabled || IsHidden( ) || owner->health <= 0 || !owner->CanFire( ) ||
		 owner->GuiActive( ) ) {
		CancelTrigger( );
		return SRESULT_WAIT;
	}
	if ( !owner->GetJKXHeldWeaponInput( alternate ) ) {
		CancelTrigger( );
		return SRESULT_WAIT;
	}
	ProcessTrigger( alternate );
	return SRESULT_WAIT;
}

void rvWeaponJKXE11::ProcessTrigger( bool alternate ) {
	if ( gameLocal.time < nextAttackTime || ( !alternate && !wsfl.attack ) ) {
		return;
	}
	// Alternate fire owns the frame even when it is unaffordable.
	const fireProfile_t profile = FireProfile( alternate );
	const int ammo = AmmoAvailable( );
	if ( ammo < 0 || ammo >= profile.cost ) {
		FireShot( alternate, profile );
	}
}

class rvWeaponJKXRepeater : public rvWeaponJKXE11 {
public:
	CLASS_PROTOTYPE( rvWeaponJKXRepeater );

protected:
	fireProfile_t FireProfile( bool alternate ) const override;
	void OnLaunchProjectile( idProjectile *projectile ) override;
};

CLASS_DECLARATION( rvWeaponJKXE11, rvWeaponJKXRepeater )
END_CLASS

// JK2 retail ext_data/weapons.dat supplies cadence and ammo costs.
// Raven code/game/g_weapon.cpp supplies spread and the alternate upward kick.
rvWeaponJKXE11::fireProfile_t rvWeaponJKXRepeater::FireProfile( bool alternate ) const {
	return alternate ? fireProfile_t{ 0.0f, 800, 8 } : fireProfile_t{ 1.4f, 50, 1 };
}

void rvWeaponJKXRepeater::OnLaunchProjectile( idProjectile *projectile ) {
	rvWeaponJKXE11::OnLaunchProjectile( projectile );
	if ( projectile == NULL ) {
		return;
	}
	const bool alternate = projectile->spawnArgs.GetBool( "jkx_repeater_alt" );
	idVec3	   velocity	 = projectile->GetPhysics( )->GetLinearVelocity( );
	if ( alternate ) {
		velocity.z += 40.0f;
		projectile->GetPhysics( )->SetLinearVelocity( velocity );
	}
	if ( cvarSystem->GetCVarBool( "developer" ) ) {
		gameLocal.Printf( "JKX_REPEATER_SHOT %d %d %d %.2f %.2f\n", gameLocal.time, int( alternate ), TotalAmmoCount( ),
						  velocity.Length( ), velocity.z );
	}
}

class rvWeaponJKXFlechette : public rvWeaponJKXE11 {
public:
	CLASS_PROTOTYPE( rvWeaponJKXFlechette );

protected:
	fireProfile_t FireProfile( bool alternate ) const override;
	void OnLaunchProjectile( idProjectile *projectile ) override;
};

CLASS_DECLARATION( rvWeaponJKXE11, rvWeaponJKXFlechette )
END_CLASS

rvWeaponJKXE11::fireProfile_t rvWeaponJKXFlechette::FireProfile( bool alternate ) const {
	return alternate ? fireProfile_t{ 0.0f, 400, 8, 2 } : fireProfile_t{ 0.0f, 550, 8, 6 };
}

void rvWeaponJKXFlechette::OnLaunchProjectile( idProjectile *projectile ) {
	rvWeaponJKXE11::OnLaunchProjectile( projectile );
	if ( projectile != NULL && cvarSystem->GetCVarBool( "developer" ) ) {
		const bool	 alternate = projectile->spawnArgs.GetBool( "jkx_flechette_grenade" );
		const idVec3 velocity  = projectile->GetPhysics( )->GetLinearVelocity( );
		gameLocal.Printf( "JKX_FLECHETTE_PROJECTILE %d %d %d %.2f %.2f\n", gameLocal.time, int( alternate ),
						  TotalAmmoCount( ), velocity.Length( ), velocity.z );
	}
}

class rvWeaponJKXRocket : public rvWeaponJKXE11 {
public:
	CLASS_PROTOTYPE( rvWeaponJKXRocket );

	void Think( ) override;
	void Save( idSaveGame *savefile ) const;
	void Restore( idRestoreGame *savefile );

protected:
	fireProfile_t FireProfile( bool alternate ) const override;
	void OnLaunchProjectile( idProjectile *projectile ) override;

private:
	static constexpr int LOCK_FULL_MSEC	 = 1200;
	static constexpr int LOCK_WEDGE_MSEC = LOCK_FULL_MSEC / 8;

	bool IsLockCandidate( const idEntity *target ) const;
	void UpdateLock( );
	void ClearLock( );

	idEntityPtr<idEntity> lockTarget;
	int					  lockMsec	   = 0;
	int					  lockSeenTime = 0;
};

CLASS_DECLARATION( rvWeaponJKXE11, rvWeaponJKXRocket )
END_CLASS

rvWeaponJKXE11::fireProfile_t rvWeaponJKXRocket::FireProfile( bool alternate ) const {
	// Retail ext_data/weapons.dat, WP_ROCKET_LAUNCHER.
	return alternate ? fireProfile_t{ 0.0f, 1000, 1 } : fireProfile_t{ 0.0f, 600, 1 };
}

void rvWeaponJKXRocket::Save( idSaveGame *savefile ) const {
	lockTarget.Save( savefile );
	savefile->WriteInt( lockMsec );
	savefile->WriteInt( lockSeenTime );
}

void rvWeaponJKXRocket::Restore( idRestoreGame *savefile ) {
	lockTarget.Restore( savefile );
	savefile->ReadInt( lockMsec );
	savefile->ReadInt( lockSeenTime );
	lockMsec = idMath::ClampInt( 0, LOCK_FULL_MSEC, lockMsec );
}

bool rvWeaponJKXRocket::IsLockCandidate( const idEntity *target ) const {
	if ( target == NULL || target == owner || target->health <= 0 || target->fl.notarget || target->IsHidden( ) ||
		 !target->IsType( idActor::GetClassType( ) ) ) {
		return false;
	}
	return static_cast<const idActor *>( target )->team != owner->team;
}

void rvWeaponJKXRocket::ClearLock( ) {
	lockTarget	 = NULL;
	lockMsec	 = 0;
	lockSeenTime = 0;
}

void rvWeaponJKXRocket::UpdateLock( ) {
	bool alternate = false;
	if ( owner == NULL || wfl.disabled || IsHidden( ) || !IsReady( ) || !owner->GetJKXHeldWeaponInput( alternate ) ) {
		ClearLock( );
		return;
	}
	const idVec3 start = owner->GetEyePosition( );
	const idVec3 end   = start + owner->viewAngles.ToForward( ) * 8192.0f;
	trace_t		 hit;
	gameLocal.TracePoint( owner, hit, start, end, MASK_SHOT_BOUNDINGBOX, owner );
	idEntity *target = hit.fraction < 1.0f && hit.c.entityNum >= 0 && hit.c.entityNum < ENTITYNUM_WORLD
						   ? gameLocal.entities[ hit.c.entityNum ]
						   : NULL;
	if ( !IsLockCandidate( target ) ) {
		const int grace = lockMsec == LOCK_FULL_MSEC ? 1000 : 500;
		if ( !IsLockCandidate( lockTarget.GetEntity( ) ) || gameLocal.time - lockSeenTime > grace ) {
			ClearLock( );
		}
		return;
	}
	if ( lockTarget.GetEntity( ) != target ) {
		ClearLock( );
		lockTarget = target;
	} else {
		const int previous = lockMsec;
		lockMsec		   = Min( LOCK_FULL_MSEC, lockMsec + gameLocal.msec );
		if ( previous < LOCK_FULL_MSEC && lockMsec == LOCK_FULL_MSEC ) {
			StartSound( "snd_lock", SND_CHANNEL_ITEM, 0, false, NULL );
		}
	}
	lockSeenTime = gameLocal.time;
}

void rvWeaponJKXRocket::Think( ) {
	if ( gameLocal.isNewFrame ) {
		UpdateLock( );
	}
	rvWeaponJKXE11::Think( );
}

void rvWeaponJKXRocket::OnLaunchProjectile( idProjectile *projectile ) {
	rvWeaponJKXE11::OnLaunchProjectile( projectile );
	if ( projectile == NULL ) {
		return;
	}
	const bool alternate = projectile->IsType( idGuidedProjectile::GetClassType( ) );
	idEntity  *target	 = lockTarget.GetEntity( );
	bool	   guided	 = false;
	if ( alternate && IsLockCandidate( target ) ) {
		// Retail code/game/g_weapon.cpp: eight 150 ms wedges, with a
		// partial-lock chance and a guaranteed fully acquired target.
		const int wedges = lockMsec / LOCK_WEDGE_MSEC;
		guided			 = wedges == 8 || gameLocal.random.RandomFloat( ) * float( wedges ) > 2.0f ||
						   gameLocal.random.RandomFloat( ) > 0.97f;
		if ( guided ) {
			static_cast<idGuidedProjectile *>( projectile )->GuideTo( target );
		}
	}
	if ( cvarSystem->GetCVarBool( "developer" ) ) {
		gameLocal.Printf( "JKX_ROCKET_SHOT %d %d %d %.2f %d %s\n", gameLocal.time, int( alternate ), TotalAmmoCount( ),
						  projectile->GetPhysics( )->GetLinearVelocity( ).Length( ), lockMsec,
						  guided ? target->GetName( ) : "-" );
	}
}

class rvWeaponJKXDEMP2 : public rvWeaponJKXE11 {
public:
	CLASS_PROTOTYPE( rvWeaponJKXDEMP2 );

	int JKXChargeStart( ) const override {
		return chargeStart;
	}

	void Save( idSaveGame *savefile ) const;
	void Restore( idRestoreGame *savefile );

protected:
	fireProfile_t FireProfile( bool alternate ) const override;
	void ProcessTrigger( bool alternate ) override;
	void CancelTrigger( ) override;
	void OnLaunchProjectile( idProjectile *projectile ) override;

private:
	int chargeStart	 = -1;
	int firingCharge = 0;
};

CLASS_DECLARATION( rvWeaponJKXE11, rvWeaponJKXDEMP2 )
END_CLASS

void rvWeaponJKXDEMP2::Save( idSaveGame *savefile ) const {
	savefile->WriteInt( chargeStart );
}

void rvWeaponJKXDEMP2::Restore( idRestoreGame *savefile ) {
	savefile->ReadInt( chargeStart );
	chargeStart = idMath::ClampInt( -1, gameLocal.time, chargeStart );
}

rvWeaponJKXE11::fireProfile_t rvWeaponJKXDEMP2::FireProfile( bool alternate ) const {
	// Retail ext_data/weapons.dat; the historical alternate spent one
	// ten-cell packet per admitted charge stage.
	return alternate ? fireProfile_t{ 0.0f, 1200, 10 } : fireProfile_t{ 0.0f, 450, 8 };
}

void rvWeaponJKXDEMP2::ProcessTrigger( bool alternate ) {
	if ( chargeStart >= 0 ) {
		if ( alternate ) {
			return;
		}
		const int charge = idMath::ClampInt( 1, 3, 1 + ( gameLocal.time - chargeStart ) / 500 );
		CancelTrigger( );
		fireProfile_t profile = FireProfile( true );
		profile.cost *= charge;
		firingCharge = charge;
		FireShot( true, profile, float( charge ) );
		firingCharge = 0;
		return;
	}
	if ( alternate ) {
		if ( gameLocal.time >= nextAttackTime && AmmoAvailable( ) >= FireProfile( true ).cost ) {
			chargeStart = gameLocal.time;
			StartSound( "snd_charge", SND_CHANNEL_WEAPON, 0, false, NULL );
		}
		return;
	}
	rvWeaponJKXE11::ProcessTrigger( false );
}

void rvWeaponJKXDEMP2::CancelTrigger( ) {
	if ( chargeStart >= 0 ) {
		chargeStart = -1;
		StopSound( SND_CHANNEL_WEAPON, false );
	}
}

void rvWeaponJKXDEMP2::OnLaunchProjectile( idProjectile *projectile ) {
	rvWeaponJKXE11::OnLaunchProjectile( projectile );
	if ( projectile != NULL && cvarSystem->GetCVarBool( "developer" ) ) {
		gameLocal.Printf( "JKX_DEMP2_SHOT %d %d %d %.2f\n", gameLocal.time, firingCharge, TotalAmmoCount( ),
						  projectile->GetPhysics( )->GetLinearVelocity( ).Length( ) );
	}
}

// Historical Arsenal.h/Arsenal.cpp charge policy for both Thermal modes.
class rvWeaponJKXThermal : public rvWeaponJKXE11 {
public:
	CLASS_PROTOTYPE( rvWeaponJKXThermal );

	void Save( idSaveGame *savefile ) const;
	void Restore( idRestoreGame *savefile );

protected:
	fireProfile_t FireProfile( bool alternate ) const override;
	void ProcessTrigger( bool alternate ) override;
	void CancelTrigger( ) override;
	void OnLaunchProjectile( idProjectile *projectile ) override;

private:
	void Throw( );
	int	 chargeStart	 = -1;
	bool chargeAlternate = false;
	int	 firingUnits	 = 0;
};

CLASS_DECLARATION( rvWeaponJKXE11, rvWeaponJKXThermal )
END_CLASS

void rvWeaponJKXThermal::Save( idSaveGame *savefile ) const {
	savefile->WriteInt( chargeStart );
	savefile->WriteBool( chargeAlternate );
}

void rvWeaponJKXThermal::Restore( idRestoreGame *savefile ) {
	savefile->ReadInt( chargeStart );
	savefile->ReadBool( chargeAlternate );
	chargeStart = idMath::ClampInt( -1, gameLocal.time, chargeStart );
}

rvWeaponJKXE11::fireProfile_t rvWeaponJKXThermal::FireProfile( bool alternate ) const {
	return alternate ? fireProfile_t{ 0.0f, 400, 1 } : fireProfile_t{ 0.0f, 800, 1 };
}

void rvWeaponJKXThermal::ProcessTrigger( bool alternate ) {
	if ( chargeStart >= 0 ) {
		const bool held = chargeAlternate ? alternate : wsfl.attack;
		if ( !held ) {
			Throw( );
		}
		return;
	}
	if ( ( alternate || wsfl.attack ) && gameLocal.time >= nextAttackTime && AmmoAvailable( ) >= 1 ) {
		chargeStart		= gameLocal.time;
		chargeAlternate = alternate;
		StartSound( "snd_charge", SND_CHANNEL_WEAPON, 0, false, NULL );
	}
}

void rvWeaponJKXThermal::Throw( ) {
	const int  units	 = idMath::ClampInt( 1, 3, 1 + ( gameLocal.time - chargeStart ) / 150 );
	const bool alternate = chargeAlternate;
	CancelTrigger( );
	firingUnits = units;
	FireShot( alternate, FireProfile( alternate ) );
	firingUnits = 0;
}

void rvWeaponJKXThermal::CancelTrigger( ) {
	if ( chargeStart >= 0 ) {
		chargeStart = -1;
		StopSound( SND_CHANNEL_WEAPON, false );
	}
}

void rvWeaponJKXThermal::OnLaunchProjectile( idProjectile *projectile ) {
	rvWeaponJKXE11::OnLaunchProjectile( projectile );
	if ( projectile == NULL ) {
		return;
	}
	idVec3 velocity = projectile->GetPhysics( )->GetLinearVelocity( );
	velocity *= float( firingUnits ) / 3.0f;
	velocity.z += 100.0f;
	projectile->GetPhysics( )->SetLinearVelocity( velocity );
	if ( cvarSystem->GetCVarBool( "developer" ) ) {
		gameLocal.Printf( "JKX_THERMAL_SHOT %d %d %d %d %.2f %.2f\n", gameLocal.time,
						  int( projectile->spawnArgs.GetBool( "jkx_thermal_alt" ) ), firingUnits, TotalAmmoCount( ),
						  velocity.Length( ), velocity.z );
	}
}

// Rebuilt from the historical JKX arsenal charge/spread policy (1b7f5a605).
// The shared native helper owns the existing 300-cell campaign reserve.
class rvWeaponJKXBowcaster : public rvWeaponJKXE11 {
public:
	CLASS_PROTOTYPE( rvWeaponJKXBowcaster );

	int JKXChargeStart( ) const override {
		return chargeStart;
	}

	void CleanupWeapon( ) override;
	void Save( idSaveGame *savefile ) const;
	void Restore( idRestoreGame *savefile );

protected:
	void ProcessTrigger( bool alternate ) override;
	void CancelTrigger( ) override;
	void OnLaunchProjectile( idProjectile *projectile ) override;

private:
	int	 chargeStart  = -1;
	bool resumeCharge = false;
};

CLASS_DECLARATION( rvWeaponJKXE11, rvWeaponJKXBowcaster )
END_CLASS

void rvWeaponJKXBowcaster::CancelTrigger( ) {
	if ( chargeStart >= 0 ) {
		StopSound( SND_CHANNEL_ITEM, false );
		chargeStart = -1;
	}
}

void rvWeaponJKXBowcaster::CleanupWeapon( ) {
	CancelTrigger( );
}

void rvWeaponJKXBowcaster::Save( idSaveGame *savefile ) const {
	savefile->WriteInt( chargeStart );
}

void rvWeaponJKXBowcaster::Restore( idRestoreGame *savefile ) {
	savefile->ReadInt( chargeStart );
	resumeCharge = chargeStart >= 0;
}

void rvWeaponJKXBowcaster::ProcessTrigger( bool alternate ) {
	if ( resumeCharge ) {
		resumeCharge = false;
		if ( !wsfl.attack || alternate ) {
			CancelTrigger( );
		}
	}
	if ( alternate ) {
		CancelTrigger( );
		if ( gameLocal.time >= nextAttackTime && AmmoAvailable( ) >= 5 ) {
			FireShot( true, fireProfile_t{ 5.0f, 400, 5 } );
		}
		return;
	}
	if ( chargeStart >= 0 ) {
		if ( wsfl.attack ) {
			return;
		}
		const int elapsed = Max( 0, gameLocal.time - chargeStart );
		const int count	  = 1 + Min( 4, elapsed / 200 );
		CancelTrigger( );
		// Preserve the historical all-or-nothing charged burst. Spending is
		// performed once by AttackWithAmmoCost, never once per projectile.
		const int cost = 5 * count;
		if ( AmmoAvailable( ) >= cost ) {
			FireShot( false, fireProfile_t{ 5.0f, 750, cost, count } );
		}
		return;
	}
	if ( wsfl.attack && gameLocal.time >= nextAttackTime && AmmoAvailable( ) >= 5 ) {
		chargeStart = gameLocal.time;
		StartSound( "snd_charge", SND_CHANNEL_ITEM, 0, false, NULL );
	}
}

void rvWeaponJKXBowcaster::OnLaunchProjectile( idProjectile *projectile ) {
	rvWeaponJKXE11::OnLaunchProjectile( projectile );
	if ( projectile != NULL && cvarSystem->GetCVarBool( "developer" ) ) {
		const idVec3 velocity  = projectile->GetPhysics( )->GetLinearVelocity( );
		idVec3		 direction = velocity;
		direction.Normalize( );
		gameLocal.Printf( "JKX_BOWCASTER_PROJECTILE time=%d alt=%d ammo=%d speed=%.2f direction=%.6f %.6f %.6f\n",
						  gameLocal.time, int( projectile->spawnArgs.GetBool( "jkx_bowcaster_alt" ) ),
						  TotalAmmoCount( ), velocity.Length( ), double( direction.x ), double( direction.y ),
						  double( direction.z ) );
	}
}

// Historical feature/jkx Arsenal.cpp uses zoomed primary hold/release;
// the zoom button itself only controls the SDK's normal zoom state.
class rvWeaponJKXDisruptor : public rvWeaponJKXE11 {
public:
	CLASS_PROTOTYPE( rvWeaponJKXDisruptor );
	void Save( idSaveGame *savefile ) const;
	void Restore( idRestoreGame *savefile );

protected:
	fireProfile_t FireProfile( bool alternate ) const override;
	void ProcessTrigger( bool alternate ) override;
	void CancelTrigger( ) override;

private:
	void ReleaseCharge( );
	int chargeStart = -1;
};

CLASS_DECLARATION( rvWeaponJKXE11, rvWeaponJKXDisruptor )
END_CLASS

void rvWeaponJKXDisruptor::Save( idSaveGame *savefile ) const {
	savefile->WriteInt( chargeStart );
}

void rvWeaponJKXDisruptor::Restore( idRestoreGame *savefile ) {
	savefile->ReadInt( chargeStart );
	chargeStart = idMath::ClampInt( -1, gameLocal.time, chargeStart );
}

rvWeaponJKXE11::fireProfile_t rvWeaponJKXDisruptor::FireProfile( bool alternate ) const {
	return alternate ? fireProfile_t{ 0.0f, 1300, 3 } : fireProfile_t{ 0.0f, 600, 3 };
}

void rvWeaponJKXDisruptor::ProcessTrigger( bool alternate ) {
	if ( chargeStart >= 0 ) {
		if ( !wsfl.attack ) {
			ReleaseCharge( );
		}
		return;
	}
	if ( !wsfl.attack || alternate || gameLocal.time < nextAttackTime ) {
		return;
	}
	if ( owner->IsZoomed( ) ) {
		if ( AmmoAvailable( ) >= 3 ) {
			chargeStart = gameLocal.time;
			StartSound( "snd_charge", SND_CHANNEL_WEAPON, 0, false, NULL );
		}
		return;
	}
	const int before = AmmoAvailable( );
	FireShot( false, FireProfile( false ) );
	if ( AmmoAvailable( ) < before && cvarSystem->GetCVarBool( "developer" ) ) {
		gameLocal.Printf( "JKX_DISRUPTOR_SHOT %d 0 1 %d\n", gameLocal.time, TotalAmmoCount( ) );
	}
}

void rvWeaponJKXDisruptor::ReleaseCharge( ) {
	const int units = idMath::ClampInt( 1, 10, 1 + ( gameLocal.time - chargeStart ) / 150 );
	CancelTrigger( );
	fireProfile_t profile = FireProfile( true );
	profile.cost *= units;
	const bool full = units == 10;
	// The mutable attack dictionary is selected only for this synchronous shot.
	attackAltDict.SetFloat( "penetrate", full ? 1.0f : 0.0f );
	attackAltDict.SetBool( "penetrate_damageable", full );
	attackAltDict.SetInt( "penetrate_max_hits", full ? 3 : 0 );
	attackAltDict.SetBool( "hide_killed", full );
	const int before = AmmoAvailable( );
	FireShot( true, profile, float( units ) );
	if ( AmmoAvailable( ) < before && cvarSystem->GetCVarBool( "developer" ) ) {
		gameLocal.Printf( "JKX_DISRUPTOR_SHOT %d 1 %d %d\n", gameLocal.time, units, TotalAmmoCount( ) );
	}
}

void rvWeaponJKXDisruptor::CancelTrigger( ) {
	if ( chargeStart >= 0 ) {
		chargeStart = -1;
		StopSound( SND_CHANNEL_WEAPON, false );
	}
}

class rvWeaponJKXTripMine : public rvWeaponJKXE11 {
public:
	CLASS_PROTOTYPE( rvWeaponJKXTripMine );

protected:
	fireProfile_t FireProfile( bool alternate ) const override;
	void ProcessTrigger( bool alternate ) override;
	void OnLaunchProjectile( idProjectile *projectile ) override;
};

CLASS_DECLARATION( rvWeaponJKXE11, rvWeaponJKXTripMine )
END_CLASS

rvWeaponJKXE11::fireProfile_t rvWeaponJKXTripMine::FireProfile( bool alternate ) const {
	return alternate ? fireProfile_t{ 0.0f, 400, 1 } : fireProfile_t{ 0.0f, 800, 1 };
}

void rvWeaponJKXTripMine::ProcessTrigger( bool alternate ) {
	if ( idJKXDeployedCharge::CountOwned( owner ) < 16 ) {
		rvWeaponJKXE11::ProcessTrigger( alternate );
	}
}

void rvWeaponJKXTripMine::OnLaunchProjectile( idProjectile *projectile ) {
	rvWeaponJKXE11::OnLaunchProjectile( projectile );
	if ( projectile != NULL && cvarSystem->GetCVarBool( "developer" ) ) {
		gameLocal.Printf( "JKX_DEPLOY_SHOT name=%s role=%d proximity=%d ammo=%d\n", projectile->GetName( ),
						  projectile->spawnArgs.GetInt( "jkx_deploy" ),
						  int( projectile->spawnArgs.GetBool( "jkx_proximity" ) ), TotalAmmoCount( ) );
	}
}

class rvWeaponJKXDetPack : public rvWeaponJKXTripMine {
public:
	CLASS_PROTOTYPE( rvWeaponJKXDetPack );

	void Save( idSaveGame *savefile ) const;
	void Restore( idRestoreGame *savefile );

protected:
	void ProcessTrigger( bool alternate ) override;

private:
	bool remoteAnimating = false;
};

CLASS_DECLARATION( rvWeaponJKXTripMine, rvWeaponJKXDetPack )
END_CLASS

void rvWeaponJKXDetPack::Save( idSaveGame *savefile ) const {
	savefile->WriteBool( remoteAnimating );
}

void rvWeaponJKXDetPack::Restore( idRestoreGame *savefile ) {
	savefile->ReadBool( remoteAnimating );
}

void rvWeaponJKXDetPack::ProcessTrigger( bool alternate ) {
	if ( remoteAnimating && AnimDone( ANIMCHANNEL_ALL, 0 ) ) {
		PlayCycle( ANIMCHANNEL_ALL, "idle", 0 );
		remoteAnimating = false;
	}
	if ( alternate ) {
		if ( gameLocal.time >= nextAttackTime ) {
			const int count = idJKXDeployedCharge::DetonateOwned( owner );
			nextAttackTime	= gameLocal.time + 400;
			StartSound( "snd_alt_fire", SND_CHANNEL_WEAPON, 0, false, NULL );
			PlayAnim( ANIMCHANNEL_ALL, "altfire", 0 );
			remoteAnimating = true;
			if ( cvarSystem->GetCVarBool( "developer" ) ) {
				gameLocal.Printf( "JKX_DETPACK_REMOTE count=%d ammo=%d\n", count, TotalAmmoCount( ) );
			}
		}
		return;
	}
	rvWeaponJKXTripMine::ProcessTrigger( false );
}
