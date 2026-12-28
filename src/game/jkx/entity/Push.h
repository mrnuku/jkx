// Copyright (C) 2026 JKX
#pragma once

class jkxPush : public idEntity {
public:
	CLASS_PROTOTYPE( jkxPush );

	void Spawn( );
	void Save( idSaveGame *savefile ) const;
	void Restore( idRestoreGame *savefile );
	void WriteToSnapshot( idBitMsgDelta &msg ) const override;
	void ReadFromSnapshot( const idBitMsgDelta &msg ) override;

	static void CampaignLaunch( idActor &actor, bool resetJumpStart );
	static bool MassiveMissile( const idEntity &missile );
	static bool MoverTouchPushTriggers( idEntity &mover, const idVec3 &oldOrigin );

private:
	bool Brush( ) const;
	void AimAtTarget( );
	void CheckClear( );
	bool ApplyTouch( idEntity *other );
	void Event_Touch( idEntity *other, trace_t *trace );
	void Event_Activate( idEntity *activator );

	idVec3 origin2 = vec3_origin;
};
