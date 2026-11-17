#pragma once

class idJKXProbe : public idAI {
public:
	CLASS_PROTOTYPE( idJKXProbe );

	void Spawn( );
	void Think( ) override;
	bool Pain( idEntity *inflictor, idEntity *attacker, int damage, const idVec3 &direction, int location ) override;

protected:
	bool CheckActions( ) override;
	void OnEnemyChange( idEntity *oldEnemy ) override;
	void OnDeath( ) override;

private:
	void SetFlightClip( const char *clip );
	bool FireBolt( idActor &target, int skill );
};
