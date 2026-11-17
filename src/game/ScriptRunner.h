#pragma once

class idTarget_JKXScriptRunner : public idTarget {
public:
	CLASS_PROTOTYPE( idTarget_JKXScriptRunner );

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
