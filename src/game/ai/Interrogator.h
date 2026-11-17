#pragma once

class idJKXInterrogator : public idAI {
public:
	CLASS_PROTOTYPE( idJKXInterrogator );

	void Spawn( );
	void Think( ) override;

protected:
	bool CheckActions( ) override;
	void OnEnemyChange( idEntity *oldEnemy ) override;
	void OnDeath( ) override;

private:
	void SeekEnemy( const idVec3 &origin, idEntity &target, const idVec3 &targetOrigin, bool inRange );
};
