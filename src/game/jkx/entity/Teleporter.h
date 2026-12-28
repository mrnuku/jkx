// Copyright (C) 2026 JKX
#pragma once

class jkxTeleporter : public idEntity {
public:
	CLASS_PROTOTYPE( jkxTeleporter );

	void Spawn( );
	static void Use( idEntity &source, idEntity *activator );
	static bool MapTransfer( const idEntity *source );
	static void SendPulse( idPlayer &actor, bool arriving, const idVec3 &feet, idEntity *source = NULL );
	static void ReceivePulse( const idBitMsg &msg );

private:
	void Event_Touch( idEntity *other, trace_t *trace );
	static void TeleportPlayer( idEntity &source, idActor &actor, const idEntity &dest, bool touch );
};
