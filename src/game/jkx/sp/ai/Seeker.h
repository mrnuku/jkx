// Copyright (C) 2026 JKX
#pragma once

class jkxSeeker : public idEntity {
public:
	CLASS_PROTOTYPE( jkxSeeker );
	static void Use( idPlayer &player );
	void Spawn( );
	void Save( idSaveGame *savefile ) const;
	void Restore( idRestoreGame *savefile );
	void Think( ) override;
	void Killed( idEntity *inflictor, idEntity *attacker, int damage, const idVec3 &dir, int location ) override;
	bool Pain( idEntity *inflictor, idEntity *attacker, int damage, const idVec3 &dir, int location ) override;

private:
	idEntityPtr<idPlayer> owner;
	idEntityPtr<idActor>  enemy;
	int					  attackDelay			 = 0;
	int					  enemyCheckDebounceTime = 0;
	int					  count					 = 30;
	float				  phase					 = 0.0f;
	bool Visible( idActor &actor );
	idActor *FindEnemy( );
	void Fire( idActor &target );
	void Strafe( idVec3 &velocity );
	void MaintainHeight( idActor *target, idVec3 &velocity );
	void Navigate( idActor &target, idVec3 &velocity, bool pursuit );
	void Fly( idVec3 velocity );
};
