// Copyright (C) 2026 JKX
#pragma once

class jkxThermalShockwave : public rvClientEntity {
public:
	CLASS_PROTOTYPE( jkxThermalShockwave );
	~jkxThermalShockwave( ) override;
	static void Detonate( const idEntity &source, const idVec3 &position, const idVec3 *shipNormal = NULL,
						  const char *impactProfile = NULL );
	void Think( ) override;
	void FreeEntityDef( ) override;
	void Save( idSaveGame *savefile ) const;
	void Restore( idRestoreGame *savefile );

	void ShiftRingStart( int delta ) {
		startTime += delta;
	}

protected:
	void DrawRings( const idDict *profile, bool impact, int seed = 0 );
	int startTime = 0;

private:
	void DrawCylinder( int ring, const idDict &profile, float age, bool impact );
	int			   handles[ 4 ] = { -1, -1, -1, -1 };
	idRenderModel *models[ 4 ]	= { NULL, NULL, NULL, NULL };
};
