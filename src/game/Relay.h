#pragma once

class idTarget_JKXRelay : public idTarget {
public:
	CLASS_PROTOTYPE( idTarget_JKXRelay );

	void Spawn( );
	void Save( idSaveGame *savefile ) const;
	void Restore( idRestoreGame *savefile );

private:
	int	 nextUse;
	bool firing;

	void Event_Activate( idEntity *activator );
	void Event_Relay( idEntity *activator );
};
