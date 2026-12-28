// Copyright (C) 2026 JKX
#pragma once

class jkxThrownModel : public idMoveable {
public:
	CLASS_PROTOTYPE( jkxThrownModel );
	void Spawn( );
	void Think( ) override;
	void ChangeGravity( const idVec3 &gravity );
	using idMoveable::ApplyImpulse;
	void ApplyImpulse( idEntity *ent, int id, const idVec3 &point, const idVec3 &impulse,
					   bool splash = false ) override;
	bool Collide( const trace_t &collision, const idVec3 &velocity ) override;
	void Damage( idEntity *inflictor, idEntity *attacker, const idVec3 &dir, const char *damageDefName,
				 float damageScale, int location ) override;
	bool Pain( idEntity *inflictor, idEntity *attacker, int damage, const idVec3 &dir, int location ) override;
	void Killed( idEntity *inflictor, idEntity *attacker, int damage, const idVec3 &dir, int location ) override;

private:
	// One native evaluation, consumed before Think returns. Nothing here
	// crosses a frame, a checkpoint or a change of map.
	idVec3				  impactNormal	 = vec3_origin;
	idVec3				  impactEnd		 = vec3_origin;
	float				  impactFraction = 1.0f;
	idEntityPtr<idEntity> impactTarget;
	bool				  impactHurt = false;
	void RememberTrajectory( const idVec3 &velocity );
	bool PrepareSweep( idVec3 &incoming, idVec3 &endVelocity );
	idVec3 Trajectory( ) const;
	void Event_SetLinearVelocity( const idVec3 &velocity );
	void FreeFlight( );
	void DoImpact( idEntity &other );
	void Settle( const idVec3 &normal );
	void Event_SetUseScript( float selection );
	void Event_Activate( idEntity *activator );
	void ThrowAtTarget4( idEntity *activator, const char *targetName );
};
