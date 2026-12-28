// Copyright (C) 2026 JKX
#pragma once

#include "../jk3mp/NetHealth.h"

class jkxSiegeBrush : public idEntity {
public:
	CLASS_PROTOTYPE( jkxSiegeBrush );

	enum {
		EVENT_ROFF = idEntity::EVENT_MAXEVENTS
	};
	void Spawn( );
	void Think( ) override;
	void SendRoffJK3MP( int clientNum ) const;
	void ClientPredictionThink( ) override;
	bool ClientReceiveEvent( int event, int time, const idBitMsg &msg ) override;
	void ThinkMatchPaused( int deltaMsec ) override;
	jkx::netHealthJK3MP_t DisplayHealth( ) const;
	void Damage( idEntity *inflictor, idEntity *attacker, const idVec3 &dir, const char *damageDefName,
				 float damageScale, int location ) override;
	bool Pain( idEntity *inflictor, idEntity *attacker, int damage, const idVec3 &dir, int location ) override;
	void Killed( idEntity *inflictor, idEntity *attacker, int damage, const idVec3 &dir, int location ) override;
	void WriteToSnapshot( idBitMsgDelta &msg ) const override;
	void ReadFromSnapshot( const idBitMsgDelta &msg ) override;

private:
	int	 sentRoffToken	  = 0;
	int	 receivedRoffTime = -1;
	int	 painDebounceTime = 0;
	void Event_Use( idEntity *activator );
	void Event_DieGo( idEntity *attacker );
	void Die( idEntity *attacker, bool used );
	void SetBroken( );
};
