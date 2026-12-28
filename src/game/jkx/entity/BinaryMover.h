// Copyright (C) 2026 JKX
#pragma once

class jkxBinaryMover : public idMover_Binary {
public:
	CLASS_PROTOTYPE( jkxBinaryMover );
	~jkxBinaryMover( ) override;
	void Spawn( );
	void Think( ) override;
	void Save( idSaveGame *savefile ) const;
	void Restore( idRestoreGame *savefile );
	void Damage( idEntity *inflictor, idEntity *attacker, const idVec3 &dir, const char *damageDefName,
				 float damageScale, int location ) override;

private:
	idClipModel *trigger = NULL;
	void Event_Reached( );
	void Event_Touch( idEntity *other, trace_t *trace );
	void Event_TeamBlocked( idEntity *part, idEntity *obstacle );
};
