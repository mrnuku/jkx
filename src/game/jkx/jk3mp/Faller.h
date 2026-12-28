// Copyright (C) 2026 JKX
#pragma once

class jkxFaller : public idAnimatedEntity {
public:
	CLASS_PROTOTYPE( jkxFaller );
	~jkxFaller( ) override;
	void Spawn( );
	void Think( ) override;
	void ClientPredictionThink( ) override;
	void WriteToSnapshot( idBitMsgDelta &msg ) const override;
	void ReadFromSnapshot( const idBitMsgDelta &msg ) override;
	bool GetPhysicsToVisualTransform( idVec3 &origin, idMat3 &axis ) override;

private:
	void RunExPhys( );
	void Touch( );
	void PresentFaller( );
	idPhysics_Static hull;
	idAF			 ragdoll;
	idVec3			 velocity  = vec3_origin;
	idVec3			 smoothed  = vec3_origin;
	float			 gravity   = 0.0f;
	int				 nextThink = 0;
	int				 endTime   = 0;
	int				 debounce  = 0;
	int				 tint[ 3 ] = { };
	bool			 falling   = false;
	bool			 onEntity  = false;
	bool			 presented = false;
	bool			 figureAttempted = false;
};
