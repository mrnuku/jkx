// Copyright (C) 2026 JKX
#pragma once

class jkxToggleFloor : public idStaticEntity {
public:
	CLASS_PROTOTYPE( jkxToggleFloor );

	~jkxToggleFloor( ) override;
	void Spawn( );
	void Save( idSaveGame *savefile ) const;
	void Restore( idRestoreGame *savefile );
	void Hide( ) override;
	void Show( ) override;

private:
	void SetBlocked( bool blocked );

	aasHandle_t obstacle = -1;
};
