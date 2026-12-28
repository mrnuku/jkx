// Copyright (C) 2026 JKX
#pragma once

struct jkxShieldMeshMP;

class jkxShieldLinesMP {
public:
	~jkxShieldLinesMP( );
	void Draw( int instance );
	void Shift( int deltaMsec );

private:
	struct line_t {
		jkxShieldMeshMP *mesh;
		qhandle_t		 handle;
		int				 start;
	};

	idList<line_t> lines;
	int			   pausedFrame = -1;
	int			   instance	   = -1;
	void ReleaseFirst( );
};

class jkxPortableShield : public idEntity {
public:
	CLASS_PROTOTYPE( jkxPortableShield );
	~jkxPortableShield( ) override;
	static bool Place( idPlayer &player );

	enum {
		EVENT_DEPLOYER = idEntity::EVENT_MAXEVENTS,
		EVENT_FIELD_STATE
	};

	int DeployerIdMP( ) const;
	void SendFieldStateMP( int clientNum ) const;

	bool IsOwner( const idPlayer *player ) const {
		return owner.GetEntity( ) == player;
	}
	void Spawn( );
	void Think( ) override;
	void ThinkMatchPaused( int deltaMsec ) override;
	void ClientPredictionThink( ) override;
	bool ClientReceiveEvent( int event, int time, const idBitMsg &msg ) override;
	bool Pain( idEntity *inflictor, idEntity *attacker, int damage, const idVec3 &dir, int location ) override;
	void Killed( idEntity *inflictor, idEntity *attacker, int damage, const idVec3 &dir, int location ) override;
	void WriteToSnapshot( idBitMsgDelta &msg ) const override;
	void ReadFromSnapshot( const idBitMsgDelta &msg ) override;

private:
	friend class jkxShieldLinesMP;
	void Event_Touch( idEntity *other, trace_t *trace );
	void RemoveField( );
	void CreateShield( );
	void FreeField( );
	void BuildField( );
	void DamageField( bool damaged );
	void SetSolid( bool solid );
	idEntityPtr<idPlayer> owner;
	int					  deployerId  = 0;
	int					  halfWidth	 = 0;
	int					  halfHeight = 0;
	int					  nextThink	 = 0;
	int					  fieldState  = 0;
	bool				  alongX	 = false;
	bool				  siege		  = false;
	jkxShieldMeshMP		 *field		  = NULL;
};
