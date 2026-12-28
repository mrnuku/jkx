// Copyright (C) 2026 JKX
#pragma once

class jkxLightSwitch : public idTarget {
public:
	CLASS_PROTOTYPE( jkxLightSwitch );

	void Spawn( );
	bool IsClient( ) const override;
	void WriteToSnapshot( idBitMsgDelta &msg ) const override;
	void ReadFromSnapshot( const idBitMsgDelta &msg ) override;
	void Save( idSaveGame *savefile ) const;
	void Restore( idRestoreGame *savefile );

private:
	bool MiscLight( ) const;
	int Style( ) const;
	jkxLightSwitch *StyleOwner( int style ) const;
	void SetStyle( );
	void FindLights( );
	void ApplyColor( const idVec3 &value );
	void Event_Activate( idEntity *activator );
	void Event_Link( );
	void Event_Sample( );
	void Event_Follow( );

	idEntityPtr<idEntity>		 owner;
	idList<idEntityPtr<idLight>> lights;
	idVec3						 sample	  = vec3_origin;
	bool						 enabled  = false;
	bool						 assigned = false;
};
