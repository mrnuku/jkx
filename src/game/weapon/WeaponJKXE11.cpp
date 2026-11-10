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

private:
	void FireShot( bool alternate, const fireProfile_t &profile );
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

void rvWeaponJKXE11::FireShot( bool alternate, const fireProfile_t &profile ) {
	if ( !AttackWithAmmoCost( alternate, profile.projectiles, profile.spread, 0.0f, 1.0f, profile.cost, true ) ) {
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
		SetState( "Lower", 0 );
		return SRESULT_DONE;
	}
	if ( shotAnimating && AnimDone( ANIMCHANNEL_ALL, 0 ) ) {
		PlayCycle( ANIMCHANNEL_ALL, "idle", 0 );
		shotAnimating = false;
	}
	bool alternate = false;
	if ( owner == NULL || wfl.disabled || IsHidden( ) || !owner->GetJKXHeldWeaponInput( alternate ) ||
		 gameLocal.time < nextAttackTime || ( !alternate && !wsfl.attack ) ) {
		return SRESULT_WAIT;
	}
	// Alternate fire owns the frame even when it is unaffordable.
	const fireProfile_t profile = FireProfile( alternate );
	const int ammo = AmmoAvailable( );
	if ( ammo < 0 || ammo >= profile.cost ) {
		FireShot( alternate, profile );
	}
	return SRESULT_WAIT;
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
