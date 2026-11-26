#pragma once

class jkxFixedBeam : public idBeam {
public:
	CLASS_PROTOTYPE( jkxFixedBeam );

	void Spawn( );
	void Save( idSaveGame *savefile ) const;
	void Restore( idRestoreGame *savefile );
	void Think( ) override;

private:
	void Event_Toggle( idEntity *activator );

	bool				  enabled	   = false;
	int					  nextFire	   = 0;
	int					  visibleUntil = 0;
	idEntityPtr<idEntity> damageOwner;
};
