// Copyright (C) 2026 JKX
#pragma once

class jkxWelder : public idMover {
public:
	CLASS_PROTOTYPE( jkxWelder );
	void Spawn( );
	void Save( idSaveGame *savefile ) const;
	void Restore( idRestoreGame *savefile );

private:
	idEntityPtr<idAnimatedEntity> arm;

	void Event_Activate( idEntity *activator );
	void Event_Weld( );
	void Schedule( int flags, bool spawning );
	bool FlashPoint( idVec3 &point ) const;
};
