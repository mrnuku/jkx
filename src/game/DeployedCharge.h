#pragma once

class idJKXDeployedCharge : public idProjectile {
public:
	CLASS_PROTOTYPE( idJKXDeployedCharge );
	~idJKXDeployedCharge( ) override;
	void Save( idSaveGame *savefile ) const;
	void Restore( idRestoreGame *savefile );
	bool Collide( const trace_t &collision, const idVec3 &velocity, bool &hitTeleporter ) override;
	void Think( ) override;
	void Present( ) override;
	void Hide( ) override;
	bool GetPhysicsToVisualTransform( idVec3 &origin, idMat3 &axis ) override;

	static int CountOwned( const idEntity *owner );
	static int DetonateOwned( idEntity *owner );

private:
	bool ActiveDeployment( ) const;
	void ClearBeam( );
	int		  armedAt	 = 0;
	idVec3	  beamEnd	 = vec3_origin;
	bool	  beamValid	 = false;
	qhandle_t beamHandle = -1;
};
