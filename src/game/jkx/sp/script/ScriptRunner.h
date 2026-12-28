// Copyright (C) 2026 JKX
#pragma once

class jkxScriptRunner : public idTarget {
public:
	CLASS_PROTOTYPE( jkxScriptRunner );

	void Spawn( );
	void Save( idSaveGame *savefile ) const;
	void Restore( idRestoreGame *savefile );
	static void ActivateFrom( idEntity *target, const idEntity *other, idEntity *activator );
	void UseFrom( const idEntity *other, idEntity *activator );

private:
	int	 nextUseTime;
	bool pending;
	int	 useScriptSelection;

	bool SetScriptEnemy( const idEntity *candidate );
	void Event_SetNamedEnemy( const char *target );
	void Event_Use( idEntity *activator );
	void Event_Run( idEntity *activator );
	void Event_SetUseScript( float selection );
};
