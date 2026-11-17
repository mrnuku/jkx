#pragma once

class idJKXFixedBeam : public idBeam {
public:
	CLASS_PROTOTYPE( idJKXFixedBeam );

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
