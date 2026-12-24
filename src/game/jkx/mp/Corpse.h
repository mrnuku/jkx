#pragma once

class jkxDisintegration;

class jkxCorpse : public idAnimatedEntity {
public:
	CLASS_PROTOTYPE( jkxCorpse );
	~jkxCorpse( ) override;
	void Spawn( );
	static void CopyToBodyQue( idPlayer &actor, int pose, int time, int limb );
	void WriteToSnapshot( idBitMsgDelta &msg ) const override;
	void ReadFromSnapshot( const idBitMsgDelta &msg ) override;
	void Killed( idEntity *inflictor, idEntity *attacker, int damage, const idVec3 &dir, int location ) override;
	void Think( ) override;
	void ClientPredictionThink( ) override;
	bool GetPhysicsToVisualTransform( idVec3 &origin, idMat3 &axis ) override;

private:
	void ApplyAppearance( );
	void BodySink( );
	void ClearFigure( );
	bool BodyContactJK3MP( );
	void PresentFigureJK3MP( );
	idAF			  figure;
	idVec3			  figureOffset		= vec3_origin;
	bool			  figureUnavailable = false;
	idPhysics_Monster body;
	int				  sequence		= 0;
	int				  timestamp		= 0;
	int				  disintegrated = 0;
	jkxDisintegration *dissolve		 = NULL;
	int				  model			= -1;
	int				  skin			= -1;
	int				  pose			= 0;
	int				  start			= 0;
	int				  limb			= 0;
	int				  ownerSlot		= -1;
	int				  mask			= 0;
	float			  yaw			= 0;
	int				  sink			= 0;
	idVec3			  offset		= vec3_origin;
	idVec3			  tint			= vec3_origin;
	bool			  academy		= false;
	bool			  active		= false;
};
