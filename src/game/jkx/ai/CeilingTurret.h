#pragma once

class jkxCeilingTurret : public idAnimatedEntity {
public:
	CLASS_PROTOTYPE( jkxCeilingTurret );

	void Spawn( );
	void Save( idSaveGame *savefile ) const;
	void Restore( idRestoreGame *savefile );
	void Think( ) override;

	int ProtectedTeam( ) const {
		return protectedTeam;
	}
	void Damage( idEntity *inflictor, idEntity *attacker, const idVec3 &dir, const char *damageDefName,
				 const float damageScale, const int location ) override;
	void Killed( idEntity *inflictor, idEntity *attacker, int damage, const idVec3 &dir, int location ) override;

private:
	void Event_Toggle( idEntity *activator );
	void PublishState( );
	void ResolveJoints( );
	void ApplyBarrelPitch( );
	void SetTrackingSound( bool tracking );
	void EndTracking( );
	bool Friendly( const idEntity *entity ) const;
	bool CanSee( idActor &actor, const idVec3 &from ) const;
	bool MuzzleClear( const idVec3 &mount, const idVec3 &muzzle ) const;
	idActor *FindTarget( const idVec3 &from ) const;
	bool GetMuzzle( idVec3 &position );
	void Fire( const idVec3 &position, idActor &target );

	idEntityPtr<idActor> enemy;
	bool				 trackingSound	 = false;
	int					 pingUntil		 = 0;
	int					 nextPing		 = 0;
	bool				 enabled		 = false;
	int					 protectedTeam	 = 1;
	int					 nextSearch		 = 0;
	int					 nextShot		 = 0;
	int					 nextFireCheck	 = 0;
	int					 lostTargetUntil = 0;
	int					 shotInterval	 = 150;
	int					 shots			 = 0;
	float				 radius			 = 512.0f;
	float				 currentPitch	 = 0.0f;
	float				 pitchSign		 = -1.0f;
	jointHandle_t		 pitchJoint		 = INVALID_JOINT;
	jointHandle_t		 muzzleJoint	 = INVALID_JOINT;
	idVec3				 muzzleOffset	 = vec3_origin;
};
