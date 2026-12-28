// Copyright (C) 2026 JKX
#pragma once

class jkxFixedBeam : public idBeam {
public:
	CLASS_PROTOTYPE( jkxFixedBeam );

	void Spawn( );
	void Save( idSaveGame *savefile ) const;
	void Restore( idRestoreGame *savefile );
	void Think( ) override;

private:
	void Event_Toggle( idEntity *activator );
	bool IsTargetBeam( ) const;
	void LinkTargetBeam( );
	void UseTargetBeam( idEntity *activator );
	void ThinkTargetBeam( );
	void FireTargetBeam( );

	bool				  enabled	   = false;
	int					  nextFire	   = 0;
	int					  visibleUntil = 0;
	idEntityPtr<idEntity> damageOwner;
};
