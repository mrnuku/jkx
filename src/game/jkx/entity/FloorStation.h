// Copyright (C) 2026 JKX
#pragma once

class jkxFloorStation : public idEntity {
public:
	CLASS_PROTOTYPE( jkxFloorStation );
	void Spawn( );
	void Think( ) override;
	void ThinkMatchPaused( int deltaMsec ) override;
	void WriteToSnapshot( idBitMsgDelta &msg ) const override;
	void ReadFromSnapshot( const idBitMsgDelta &msg ) override;
	bool ClientStale( ) override;

	bool DisplaysReserve( ) const {
		return publishReserve && reserveKnown;
	}

private:
	bool publishReserve = false;
	bool reserveKnown	= false;
	void Event_Use( idEntity *activator );
	void Event_Stop( );
	void UseCampaign( idPlayer *player );
	void UseArena( idPlayer &player );
	void CheckRecharge( );
	void BeginLoop( );
	void PlayCue( const char *key );
};
