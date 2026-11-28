#pragma once

class jkxMaglock : public idEntity {
public:
	CLASS_PROTOTYPE( jkxMaglock );
	void Spawn( );
	void Save( idSaveGame *savefile ) const;
	void Restore( idRestoreGame *savefile );
	void Damage( idEntity *inflictor, idEntity *attacker, const idVec3 &dir, const char *damageDefName,
				 float damageScale, int location ) override;
	void Killed( idEntity *inflictor, idEntity *attacker, int damage, const idVec3 &dir, int location ) override;

private:
	void Event_Link( );
	idEntityPtr<idEntity> receiver;
};
