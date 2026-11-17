#pragma once

class idJKXSecurityCamera : public idCamera {
public:
	CLASS_PROTOTYPE( idJKXSecurityCamera );
	~idJKXSecurityCamera( ) override;

	void Spawn( );
	void Think( ) override;
	void GetViewParms( renderView_t *view ) override;
	void Stop( ) override;
	void Killed( idEntity *inflictor, idEntity *attacker, int damage, const idVec3 &direction, int location ) override;

	bool IsAvailable( ) const;
	int UseDelay( ) const;
	idJKXSecurityCamera *NextCamera( ) const;
	void NotifyView( idPlayer *player, bool enabled );

private:
	void Event_Use( idEntity *activator );
};
