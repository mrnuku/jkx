// Copyright (C) 2026 JKX
#include "../../../src/game/jkx/common/combat/Environment.h"

constexpr bool CheckDrowning( jkx::gameVariant_t variant ) {
	jkx::exposure_t water = { 3, true, false, true, false, false, false };
	const jkx::worldDamage_t breath = jkx::WorldEffects( variant, 12000, 12000, 2, 0, water );
	const jkx::worldDamage_t first = jkx::WorldEffects( variant, 12023, 12000, 2, 0, water );
	const jkx::worldDamage_t final = jkx::WorldEffects( variant, 18023, 18000, 14, 0, water );
	water.noclip = true;
	const jkx::worldDamage_t noclip = jkx::WorldEffects( variant, 18024, 18000, 14, 0, water );
	const jkx::worldDamage_t dry = jkx::WorldEffects( variant, 18025, 18000, 14, 0, { } );
	return !breath.drown && first.drown == 4 && first.airOutTime == 13000 && !first.slime && final.drown == 15 &&
		   noclip.damage == 14 && noclip.airOutTime == 30024 && !noclip.slime && dry.damage == 2 && dry.airOutTime == 30025;
}

constexpr bool CheckSizzle( jkx::gameVariant_t variant, bool multiplayer ) {
	jkx::exposure_t hazard = { 3, false, true, true, false, false, false };
	const jkx::worldDamage_t deep = jkx::WorldEffects( variant, 500, 300, 2, 0, hazard );
	hazard.waterlevel = 2;
	const jkx::worldDamage_t exact = jkx::WorldEffects( variant, 500, 300, 2, 500, hazard );
	const jkx::worldDamage_t after = jkx::WorldEffects( variant, 501, 300, 2, 500, hazard );
	hazard.waterlevel = 3;
	hazard.mouthWet = true;
	hazard.envirosuit = multiplayer;
	hazard.airTank = !multiplayer;
	const jkx::worldDamage_t protectedActor = jkx::WorldEffects( variant, 501, 300, 2, 500, hazard );
	return deep.drown == ( multiplayer ? 4 : 0 ) && exact.lava == ( multiplayer ? 60 : 0 ) &&
		   after.lava == ( multiplayer ? 60 : 30 ) && after.slime == ( multiplayer ? 20 : 1 ) &&
		   protectedActor.airOutTime == ( multiplayer ? 10501 : 12501 ) && protectedActor.suitEvent == multiplayer &&
		   protectedActor.lava == ( multiplayer ? 0 : 45 );
}

static_assert( CheckDrowning( jkx::gameVariant_t::JK2SP ) && CheckSizzle( jkx::gameVariant_t::JK2SP, false ) );
static_assert( CheckDrowning( jkx::gameVariant_t::JK3SP ) && CheckSizzle( jkx::gameVariant_t::JK3SP, false ) );
static_assert( CheckDrowning( jkx::gameVariant_t::JK2MP ) && CheckSizzle( jkx::gameVariant_t::JK2MP, true ) );
static_assert( CheckDrowning( jkx::gameVariant_t::JK3MP ) && CheckSizzle( jkx::gameVariant_t::JK3MP, true ) );
