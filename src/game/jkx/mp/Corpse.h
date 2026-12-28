// Copyright (C) 2026 JKX
#pragma once

class jkxDisintegration;

namespace jkx {
const char *RagReferenceJK3MP( idAnimatedEntity &actor, const char *fallback );
}

class jkxVisualDeath {
public:
	explicit jkxVisualDeath( int life ) : life( life ) {
	}

	void Present( idPlayer &actor, int start );
	void Capture( idList<idJointMat> &sample ) const;

	bool Active( ) const {
		return figure.IsActive( );
	}

	const int	life;
	const char *reference = NULL;

private:
	idAnimator rig;
	idAF	   figure;
	idVec3	   offset	   = vec3_origin;
	int		   frame	   = -1;
	bool	   unavailable = false;
};

class jkxCorpse : public idAnimatedEntity {
public:
	CLASS_PROTOTYPE( jkxCorpse );
	~jkxCorpse( ) override;
	void Spawn( );
	static void CaptureWeaponMP( idPlayer &actor, bool thrown );
	void SendWeaponMP( int clientNum ) const;
	bool ClientReceiveEvent( int event, int time, const idBitMsg &msg ) override;
	bool ClientStale( ) override;
	void FreeModelDef( ) override;
	static void CopyToBodyQue( idPlayer &actor, int pose, int time, int limb, int life );
	void WriteToSnapshot( idBitMsgDelta &msg ) const override;
	void ReadFromSnapshot( const idBitMsgDelta &msg ) override;
	void Killed( idEntity *inflictor, idEntity *attacker, int damage, const idVec3 &dir, int location ) override;
	void Think( ) override;
	void ClientPredictionThink( ) override;
	bool GetPhysicsToVisualTransform( idVec3 &origin, idMat3 &axis ) override;

private:
	enum {
		EVENT_BODY_WEAPON = idAnimatedEntity::EVENT_MAXEVENTS,
		EVENT_BODY_SIDE
	};

	void ClearWeaponMP( );
	void SendBodyEventMP( int clientNum, int event, const idBitMsg &msg ) const;
	void ClearFadeJK3MP( );
	void PresentFadeJK3MP( );
	int				   sideSequence	  = 0;
	bool			   lightSide	  = false;
	int				   glowHandle	  = -1;
	int				   electricHandle = -1;
	int				   fadeFrame	  = -1;
	bool			   burnSound	  = false;
	int				   humUntil		  = 0;
	jkxDisintegration *fadeShell	  = NULL;
	void PresentWeaponMP( );
	idAnimator weaponPose;
	int		   weaponHandle	  = -1;
	int		   weaponSequence = 0;
	int		   weaponModel	  = -1;
	int		   weaponSkin	  = -1;
	int		   weaponJoint	  = -1;
	idVec3	   weaponOffset	  = vec3_origin;
	idAngles   weaponAngles	  = ang_zero;
	void ApplyAppearance( );
	void BodySink( );
	void ClearFigure( );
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
	int				   start		 = 0;
	int				   limb			 = 0;
	int				   ownerSlot	 = -1;
	int				   ownerSpawn	 = 0;
	int				   ownerLife	 = 0;
	int				   mask			 = 0;
	float			  yaw			= 0;
	int				  sink			= 0;
	idVec3			  offset		= vec3_origin;
	idVec3			  tint			= vec3_origin;
	bool			  academy		= false;
	bool			  active		= false;
};
