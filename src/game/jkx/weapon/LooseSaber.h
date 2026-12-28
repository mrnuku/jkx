// Copyright (C) 2026 JKX
#pragma once

// A dropped hilt can outlive the equipped weapon and the wielder's combat state.
class jkxLooseSaber : public idAnimatedEntity {
public:
	CLASS_PROTOTYPE( jkxLooseSaber );
	void Spawn( );
	void Think( ) override;
	void Save( idSaveGame *savefile ) const;
	void Restore( idRestoreGame *savefile );
	static void Release( idActor &owner, const idDict &flight, const char *model );
	static bool Relocate( idPlayer &owner, const idVec3 &position );
	static bool Take( idPlayer &owner, idDict &flight );

private:
	idEntityPtr<idActor> wielder;
	void Finish( bool select );
	void PositionModel( const idVec3 &position );
};
