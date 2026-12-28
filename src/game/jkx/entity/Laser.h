// Copyright (C) 2026 JKX
#pragma once

class jkxLaser : public idBeam {
public:
	CLASS_PROTOTYPE( jkxLaser );

	void Spawn( );
	void Save( idSaveGame *savefile ) const;
	void Restore( idRestoreGame *savefile );
	void WriteToSnapshot( idBitMsgDelta &msg ) const override;
	void ReadFromSnapshot( const idBitMsgDelta &msg ) override;

private:
	void Event_Start( );
	void Event_Use( idEntity *activator );
	void SetEnabled( bool active );
	void Event_Pulse( );

	idEntityPtr<idEntity> enemy;
	idEntityPtr<idEntity> activator;
	idVec3				  movedir = vec3_origin;
	bool				  ready	  = false;
	bool				  enabled = false;
};
