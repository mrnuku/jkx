// Copyright (C) 2026 JKX
#pragma once

namespace jkx {
void DisruptorContact( idVec3 &point, idVec3 &normal );
}

class jkxDisruptorSmoke : public rvClientEntity {
public:
	CLASS_PROTOTYPE( jkxDisruptorSmoke );
	~jkxDisruptorSmoke( ) override;
	static void Emit( const idVec3 &point, const idVec3 &normal );
	static void PauseMP( int milliseconds );
	void Think( ) override;
	void FreeEntityDef( ) override;
	void Save( idSaveGame *savefile ) const;
	void Restore( idRestoreGame *savefile );

private:
	int			   startTime = 0;
	int			   handle	 = -1;
	idRenderModel *model	 = NULL;
};
