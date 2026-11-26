#pragma once

class jkxPortableSentry : public idAnimatedEntity {
public:
	CLASS_PROTOTYPE( jkxPortableSentry );

	static bool Place( idPlayer &player );
	void Spawn( );
	void Think( ) override;
	void Save( idSaveGame *savefile ) const;
	void Restore( idRestoreGame *savefile );
	void KnockDown( );

	int Ammo( ) const {
		return count;
	}

	idActor *Owner( ) const {
		return owner.GetEntity( );
	}

private:
	bool ReadMuzzle( idVec3 &origin, idVec3 &direction );
	void Track( );
	idActor *FindEnemy( const idVec3 &muzzle );
	bool Visible( const idActor &actor, const idVec3 &muzzle, bool acquiring ) const;
	void Fire( const idVec3 &position, const idVec3 &direction );
	idEntityPtr<idActor> enemy;
	int					 nextTrack		 = 0;
	int					 attackDebounce	 = 0;
	int					 lostTargetUntil = 0;
	int					 pingUntil		 = 0;
	int					 nextPing		 = 0;
	float				 yaw			 = 0.0f;
	float				 pitch			 = 0.0f;
	idEntityPtr<idActor> owner;
	int					 count	  = 0;
	int					 deployAt = 0;
	int					 toppleAt = -1;
	idVec3				 uprightOrigin;
	idAngles			 uprightAngles;
};
