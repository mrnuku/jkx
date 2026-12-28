// Copyright (C) 2026 JKX
#pragma once

class jkxSecurityViewCamera : public idCamera {
public:
	CLASS_PROTOTYPE( jkxSecurityViewCamera );
	~jkxSecurityViewCamera( ) override;

	void Spawn( );
	void Think( ) override;
	void GetViewParms( renderView_t *view ) override;
	void Stop( ) override;
	void Killed( idEntity *inflictor, idEntity *attacker, int damage, const idVec3 &direction, int location ) override;

	bool IsAvailable( ) const;

	bool HasNextCamera( ) const {
		const idEntity *next = FindTarget( "source_target2", "security_next_entity" );
		return next && next != this && next->IsType( jkxSecurityViewCamera::Type );
	}
	int UseDelay( ) const;
	bool GetPhysicsToVisualTransform( idVec3 &origin, idMat3 &axis ) override;
	void UpdateCommand( const usercmd_t &cmd );
	bool FireViewTarget( idPlayer *player, bool enabled );
	void NotifyView( idPlayer *player, bool enabled );

private:
	idEntity *FindTarget( const char *key, const char *entityKey ) const;
	void Aim( );
	void Event_Sparks( );
	bool firingTarget = false;
	void Event_Use( idEntity *activator );
};
