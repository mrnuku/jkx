#pragma once

class jkxScriptRunner : public idTarget {
public:
	CLASS_PROTOTYPE( jkxScriptRunner );

	void Spawn( );
	void Save( idSaveGame *savefile ) const;
	void Restore( idRestoreGame *savefile );

private:
	int	 remaining;
	int	 nextUse;
	bool pending;
	int	 useScriptSelection;

	void Event_Activate( idEntity *activator );
	void Event_Run( idEntity *activator );
	void Event_SetUseScript( float selection );
};
