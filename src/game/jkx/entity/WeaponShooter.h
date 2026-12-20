#pragma once

class jkxWeaponShooter : public idEntity {
public:
	CLASS_PROTOTYPE( jkxWeaponShooter );

	void Spawn( );
	void Save( idSaveGame *savefile ) const;
	void Restore( idRestoreGame *savefile );
	bool ThermalTarget( const idEntity *&entity, idVec3 &target ) const;
	static bool ArenaShooter( const idEntity *owner );

private:
	idAngles viewAngles = ang_zero;
	idEntityPtr<idEntity> enemy;
	idVec3				  pos1		 = vec3_origin;
	bool	 firing		= false;

	void Event_Aim( );
	void Event_Fire( );
	void Event_Use( idEntity *activator );
	bool FireWeapon( );
};
