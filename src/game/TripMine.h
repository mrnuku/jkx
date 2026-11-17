#pragma once

class idJKXTripMine : public idEntity {
public:
	CLASS_PROTOTYPE( idJKXTripMine );

	idJKXTripMine( );
	void Spawn( );
	void Save( idSaveGame *savefile ) const;
	void Restore( idRestoreGame *savefile );
	void Think( ) override;
	void Killed( idEntity *inflictor, idEntity *attacker, int damage, const idVec3 &dir, int location ) override;

private:
	void Event_Mount( );
	void Event_Toggle( idEntity *activator );
	void SetArmed( bool enabled );
	void Detonate( bool shotByPlayer );

	idVec3				beamStart;
	idEntityPtr<idBeam> beam;
	bool				mounted;
	bool				armed;
	int					nextTrace;
};
