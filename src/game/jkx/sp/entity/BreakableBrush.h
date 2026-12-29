// Copyright (C) 2026 JKX
#pragma once

namespace jkx {
bool CrushStickyMissiles( idEntity &host );
} // namespace jkx

class jkxBreakableBrush : public idMover {
public:
	CLASS_PROTOTYPE( jkxBreakableBrush );
	void Spawn( );
	void Think( ) override;
	void ApplyPushImpacts( );
	void Show( ) override;
	void Hide( ) override;
	void Damage( idEntity *inflictor, idEntity *attacker, const idVec3 &dir, const char *damageDefName,
				 float damageScale, int location ) override;
	bool Pain( idEntity *inflictor, idEntity *attacker, int damage, const idVec3 &dir, int location ) override;
	void Killed( idEntity *inflictor, idEntity *attacker, int damage, const idVec3 &dir, int location ) override;

private:
	void Impact( idEntity *obstacle, int amount );
	void Event_Blocked( idEntity *part, idEntity *obstacle );
	void Event_SetUseScript( float selection );
	void Event_Use( idEntity *activator );
	void Die( idEntity *attacker );
	void Event_DieGo( idEntity *attacker );
};
