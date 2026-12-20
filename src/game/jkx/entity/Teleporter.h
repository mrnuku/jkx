#pragma once

class jkxTeleporter : public idEntity {
public:
	CLASS_PROTOTYPE( jkxTeleporter );

	void Spawn( );
	static void Use( idEntity &source, idEntity *activator );
	static bool MapTransfer( const idEntity *source );

private:
	void Event_Touch( idEntity *other, trace_t *trace );
	static void TeleportPlayer( idEntity &source, idActor &actor, const idEntity &dest, bool touch );
};
