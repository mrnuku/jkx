// Copyright (C) 2026 JKX
#pragma once

class jkxCeilingTurret : public idAnimatedEntity {
public:
	CLASS_PROTOTYPE( jkxCeilingTurret );

	void Spawn( );
	void Save( idSaveGame *savefile ) const;
	void Restore( idRestoreGame *savefile );
	void Think( ) override;

	idEntity *CurrentEnemy( ) const {
		return enemy.GetEntity( );
	}

	int AttackDebounceTime( ) const {
		return nextFireCheck;
	}

	int ProtectedTeam( ) const {
		return protectedTeam;
	}

	void Damage( idEntity *inflictor, idEntity *attacker, const idVec3 &dir, const char *damageDefName,
				 const float damageScale, const int location ) override;
	void Killed( idEntity *inflictor, idEntity *attacker, int damage, const idVec3 &dir, int location ) override;

	bool Turbo( ) const;

private:
	void PlayTurboAnim( const char *name );
	bool SetTurretEnemy( idEntity *target );
	void Event_SetNamedEnemy( const char *target );
	void Event_Toggle( idEntity *activator );
	void PublishState( );
	void ResolveJoints( );
	void ApplyBarrelPitch( );
	void SetTrackingSound( bool tracking );
	void EndTracking( );
	bool Friendly( const idEntity *entity ) const;
	bool CanSee( idEntity &actor, bool acquiring ) const;
	idActor *FindEnemies( ) const;
	bool GetMuzzle( idVec3 &position, idVec3 &direction );
	void Fire( const idVec3 &position, const idVec3 &direction );
	void ExplosionDamage( idEntity *attacker );

	idEntityPtr<idEntity> enemy;
	bool				  trackingSound	  = false;
	int					  pingUntil		  = 0;
	int					  nextPing		  = 0;
	bool				  enabled		  = false;
	int					  protectedTeam	  = 1;
	int					  nextSearch	  = 0;
	int					  nextShot		  = 0;
	int					  nextFireCheck	  = 0;
	int					  lostTargetUntil = 0;
	int					  shotInterval	  = 150;
	int					  shots			  = 0;
	float				  radius		  = 512.0f;
	float				  currentPitch	  = 0.0f;
	float				  pitchSign		  = -1.0f;
	jointHandle_t		  pitchJoint	  = INVALID_JOINT;
	jointHandle_t		  muzzleJoint	  = INVALID_JOINT;
	float				  yawRate		  = 0.0f;
	float				  previousPitch	  = 0.0f;
	int					  pitchTime		  = -1000;
	idVec3				  muzzleDirection = vec3_origin;
	idVec3				  muzzleOffset	  = vec3_origin;
};
