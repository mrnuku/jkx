// Copyright (C) 2026 JKX
#pragma once

namespace jkx {
bool BreakableAttacker( const idEntity &model, const idEntity *attacker );
void BreakableBehavior( idEntity &model, const char *key );
void BreakablePainBehavior( idEntity &model );
void BreakableTarget( idEntity &model, const char *key, idEntity *activator );
void BreakableAlerts( idEntity *attacker, const idVec3 &origin, bool splash );
bool SetModelUseScript( idEntity &model, float selection );
void UseModel( idEntity &model, idEntity *activator );
bool ModelPain( idEntity &model );
void ModelDie( idEntity &model, idEntity *attacker );
} // namespace jkx

class jkxBreakableModel : public idEntity {
public:
	CLASS_PROTOTYPE( jkxBreakableModel );
	void Spawn( );
	void Think( ) override;
	void Damage( idEntity *inflictor, idEntity *attacker, const idVec3 &dir, const char *damageDefName,
				 float damageScale, int location ) override;
	bool Pain( idEntity *inflictor, idEntity *attacker, int damage, const idVec3 &dir, int location ) override;
	void Killed( idEntity *inflictor, idEntity *attacker, int damage, const idVec3 &dir, int location ) override;

private:
	void Event_SetUseScript( float selection );
	void Event_Activate( idEntity *activator );
	void Event_ExplodeDeath( );
};
