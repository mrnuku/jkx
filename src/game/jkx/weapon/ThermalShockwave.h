#pragma once

class jkxThermalShockwave : public rvClientEntity {
public:
	CLASS_PROTOTYPE( jkxThermalShockwave );
	~jkxThermalShockwave( ) override;
	static void Detonate( const idEntity &source, const idVec3 &position );
	void Think( ) override;
	void FreeEntityDef( ) override;
	void Save( idSaveGame *savefile ) const;
	void Restore( idRestoreGame *savefile );

private:
	void DrawCylinder( int ring, const idDict &profile, float age );
	int			   startTime	= 0;
	int			   handles[ 2 ] = { -1, -1 };
	idRenderModel *models[ 2 ]	= { NULL, NULL };
};
