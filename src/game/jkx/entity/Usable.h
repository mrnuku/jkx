// Copyright (C) 2026 JKX
#pragma once

extern const idEventDef EV_UsableThink;

namespace jkx {
void SpawnUsable( idEntity &brush );
bool UseBrush( idEntity &brush, idEntity *activator );
bool DamageUsable( idEntity &brush, idEntity *other, idEntity *attacker, bool killed );
void UsableThink( idEntity &brush, idEntity *activator );
bool IsRemovableUsable( const idEntity &brush );
void SetUsableVisibleJK3MP( idEntity &brush, bool visible );
} // namespace jkx

class jkxUsable : public idStaticEntity {
public:
	CLASS_PROTOTYPE( jkxUsable );

	~jkxUsable( ) override;
	void Spawn( );
	void Think( ) override;
	void Save( idSaveGame *savefile ) const;
	void Restore( idRestoreGame *savefile );
	void Hide( ) override;
	void Show( ) override;
	void Damage( idEntity *inflictor, idEntity *attacker, const idVec3 &dir, const char *damageDefName,
				 float damageScale, int location ) override;
	bool Pain( idEntity *inflictor, idEntity *attacker, int damage, const idVec3 &dir, int location ) override;
	void Killed( idEntity *inflictor, idEntity *attacker, int damage, const idVec3 &dir, int location ) override;
	void WriteToSnapshot( idBitMsgDelta &msg ) const override;
	void ReadFromSnapshot( const idBitMsgDelta &msg ) override;
	bool ClientReceiveEvent( int event, int time, const idBitMsg &msg ) override;
	static void WriteInitialState( const idMessageSender &sender, int clientNum );

private:
	friend void jkx::SetUsableVisibleJK3MP( idEntity &brush, bool visible );

	enum {
		EVENT_CLIP_OVERRIDE = idEntity::EVENT_MAXEVENTS
	};

	void SetClipOverride( bool absent );
	bool clipOverride = false;
	void Event_Activate( idEntity *activator );
	void Event_UsableThink( idEntity *activator );
	void SetBlocked( bool blocked );

	aasHandle_t obstacle = -1;
};
