#pragma once

class jkxScriptRunner : public idTarget {
public:
	CLASS_PROTOTYPE( jkxScriptRunner );

	void Spawn( );
	void Save( idSaveGame *savefile ) const;
	void Restore( idRestoreGame *savefile );

private:
	int	 count;
	int	 nextUseTime;
	bool pending;
	int	 useScriptSelection;

	void Event_SetNamedEnemy( const char *target );
	void Event_Use( idEntity *activator );
	void Event_Run( idEntity *activator );
	void Event_SetUseScript( float selection );
};
