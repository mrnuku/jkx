// Copyright (C) 2026 JKX
#pragma once

class jkxGasTank : public idDamagable {
public:
	CLASS_PROTOTYPE( jkxGasTank );
	void Spawn( );
	bool Pain( idEntity *inflictor, idEntity *attacker, int damage, const idVec3 &dir, int location ) override;
	void Killed( idEntity *inflictor, idEntity *attacker, int damage, const idVec3 &dir, int location ) override;

private:
	void Event_RandomJet( );
	void Event_Activate( idEntity *activator );
	void BreakTank( idEntity *activator );
};
