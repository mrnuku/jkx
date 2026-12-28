// Copyright (C) 2026 JKX
#pragma once

class jkxPanelTurret : public idCamera {
public:
	CLASS_PROTOTYPE( jkxPanelTurret );
	~jkxPanelTurret( ) override;

	void Spawn( );
	void GetViewParms( renderView_t *view ) override;
	bool GetPhysicsToVisualTransform( idVec3 &origin, idMat3 &axis ) override;
	void Stop( ) override;
	void Killed( idEntity *inflictor, idEntity *attacker, int damage, const idVec3 &direction, int location ) override;
	void UpdateCommand( idPlayer &player, const usercmd_t &cmd );

private:
	void Event_Use( idEntity *activator );
	void FireTarget( const char *key, idPlayer &player );
	void Shoot( const idVec3 &dir );
	idAngles Aim( const usercmd_t &cmd );
};
