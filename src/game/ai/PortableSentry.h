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
	idEntityPtr<idActor> owner;
	int					 count	  = 0;
	int					 deployAt = 0;
	int					 toppleAt = -1;
	idVec3				 uprightOrigin;
	idAngles			 uprightAngles;
};
