#pragma once

class jkxSpotlight : public idEntity {
public:
	CLASS_PROTOTYPE( jkxSpotlight );

	~jkxSpotlight( ) override;
	void Spawn( );
	void Save( idSaveGame *savefile ) const;
	void Restore( idRestoreGame *savefile );
	void Think( ) override;

private:
	void Event_Link( );
	void Event_Track( );
	void Event_Activate( idEntity *activator );
	void ClearSignal( );
	void DrawSignal( const idMat3 &axis );

	idEntityPtr<idEntity> enemy;
	bool				  linked	  = false;
	bool				  enabled	  = false;
	bool				  visibleBeam = false;
	float				  radius	  = 0.0f;
	idAngles			  previous	  = idAngles( 0, 0, 0 );
	idAngles			  aim		  = idAngles( 0, 0, 0 );
	int					  aimTime	  = 0;
	int					  light		  = -1;
	int					  cone		  = -1;
	int					  flares[ 5 ] = { -1, -1, -1, -1, -1 };
};
