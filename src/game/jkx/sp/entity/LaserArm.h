// Copyright (C) 2026 JKX
#pragma once

class jkxLaserArm : public idEntity {
public:
	CLASS_PROTOTYPE( jkxLaserArm );

	~jkxLaserArm( ) override;
	void Spawn( );
	void Save( idSaveGame *savefile ) const;
	void Restore( idRestoreGame *savefile );

private:
	void Event_Start( );
	void Event_Use( idEntity *actor );
	void Event_Fire( );

	idEntityPtr<idEntity> arm;
	idEntityPtr<idEntity> head;
	idEntityPtr<idEntity> activator;
	idAngles			  armAngles			 = idAngles( 0, 0, 0 );
	idAngles			  headAngles		 = idAngles( 0, 0, 0 );
	int					  attackDebounceTime = -1;
};
