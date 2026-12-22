#pragma once

class jkxFloorStation : public idEntity {
public:
	CLASS_PROTOTYPE( jkxFloorStation );
	void Spawn( );
	void Think( ) override;
	void ThinkMatchPaused( int deltaMsec ) override;

private:
	void Event_Use( idEntity *activator );
	void Event_Stop( );
	void UseCampaign( idPlayer *player );
	void UseArena( idPlayer &player );
	void CheckRecharge( );
	void BeginLoop( );
	void PlayCue( const char *key );
};
