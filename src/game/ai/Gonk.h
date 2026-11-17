#pragma once

class idJKXGonk : public idAI {
public:
	CLASS_PROTOTYPE( idJKXGonk );

	void Spawn( );
	bool Pain( idEntity *inflictor, idEntity *attacker, int damage, const idVec3 &dir, int location ) override;

protected:
	bool CheckActions( ) override;
	void Postthink( ) override;
	void OnDeath( ) override;

private:
	void Event_Charge( idEntity *activator );
};
