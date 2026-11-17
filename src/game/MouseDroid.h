#pragma once

class jkxMouseDroid : public idEntity {
public:
	CLASS_PROTOTYPE( jkxMouseDroid );

	jkxMouseDroid( );
	void Spawn( );
	void Save( idSaveGame *savefile ) const;
	void Restore( idRestoreGame *savefile );
	void Think( ) override;
	bool Pain( idEntity *inflictor, idEntity *attacker, int damage, const idVec3 &dir, int location ) override;
	void Killed( idEntity *inflictor, idEntity *attacker, int damage, const idVec3 &dir, int location ) override;
	void SetRemoteCommand( float yaw, float forward, float right, bool run );
	void ClearRemoteCommand( );

private:
	bool GetPhysicsToVisualTransform( idVec3 &origin, idMat3 &axis ) override;

	void Event_Touch( idEntity *other, trace_t *trace );
	void Event_StartNavGoal( const char *goalName );
	void Event_NavGoalStatus( const char *goalName );
	void Event_SetActor( const char *field, float value );

	idEntityPtr<idEntity> navGoal;
	idPhysics_Monster	  physicsObj;
	idVec3				  remoteVelocity;
	float				  walkSpeed;
	float				  runSpeed;
	int					  remoteCommandTime;
	bool				  motorPlaying;
	int					  backAwayUntil = 0;
};
