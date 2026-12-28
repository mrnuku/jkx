// Copyright (C) 2026 JKX
#pragma once

class jkxMultiplayerPlayer;

class jkxEWeb : public idAnimatedEntity {
public:
	CLASS_PROTOTYPE( jkxEWeb );

	static bool Use( jkxMultiplayerPlayer &player );
	static bool Active( const jkxMultiplayerPlayer &player );
	static void Command( jkxMultiplayerPlayer &player, usercmd_t &cmd );
	static void Reset( jkxMultiplayerPlayer &player );
	static const char *Legs( const jkxMultiplayerPlayer &player );
	jkxMultiplayerPlayer *ResolveOwner( ) const;

	void Spawn( );
	~jkxEWeb( ) override;
	void Think( ) override;
	void ClientPredictionThink( ) override;
	bool ClientStale( ) override;
	void ResolveUser( );
	void WriteToSnapshot( idBitMsgDelta &msg ) const override;
	void ReadFromSnapshot( const idBitMsgDelta &msg ) override;
	bool GetPhysicsToVisualTransform( idVec3 &origin, idMat3 &axis ) override;
	bool Pain( idEntity *inflictor, idEntity *attacker, int damage, const idVec3 &dir, int location ) override;
	void Killed( idEntity *inflictor, idEntity *attacker, int damage, const idVec3 &dir, int location ) override;

	static jkxEWeb *Current( const jkxMultiplayerPlayer &player );
	bool Muzzle( idVec3 &point, idVec3 &direction );

private:
	static bool Create( jkxMultiplayerPlayer &player );
	void Attach( jkxMultiplayerPlayer &player );
	void ClearUser( );
	void Disattach( );
	void SetBoneAnim( int clip, int startTime );
	void SetBoneAngles( );
	bool PositionUser( jkxMultiplayerPlayer &player );
	void Fire( jkxMultiplayerPlayer &player );
	void RunExPhys( );

	int			  ownerSpawnId = 0;
	int			  ownerLife	   = 0;
	int			  readyTime	   = 0;
	int			  nextThink	   = 0;
	int			  nextShot	   = 0;
	int			  animState	   = -1;
	int			  animTime	   = 0;
	int			  strafe	   = 0;
	float		  baseYaw	   = 0;
	float		  yaw		   = 0;
	float		  pitch		   = 0;
	float		  gravity	   = 0;
	idVec3		  velocity	   = vec3_origin;
	bool		  attack	   = false;
	bool		  removed	   = false;
	jointHandle_t seat		   = INVALID_JOINT;
	jointHandle_t cannon	   = INVALID_JOINT;
	jointHandle_t muzzle	   = INVALID_JOINT;
	idVec3		  offset	   = vec3_origin;
	idMat3		  muzzleAxis   = mat3_identity;
};
