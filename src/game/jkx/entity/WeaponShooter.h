#pragma once

class jkxWeaponShooter : public idEntity {
public:
	CLASS_PROTOTYPE( jkxWeaponShooter );

	void Spawn( );
	void Save( idSaveGame *savefile ) const;
	void Restore( idRestoreGame *savefile );

private:
	idAngles viewAngles = ang_zero;
	bool	 firing		= false;

	void Event_Aim( );
	void Event_Fire( );
	void Event_Use( idEntity *activator );
	bool FireWeapon( );
};
