// Copyright (C) 2026 JKX
#include "../../../src/game/jkx/mp/ai/BotForce.h"

static constexpr bool BotDarkPriorityMP( ) {
	using fp = jkx::forceLoadout_t;
	fp powers;
	powers.side					  = 2;
	powers.level[ fp::Grip ]	  = 3;
	powers.level[ fp::Push ]	  = 1;
	powers.level[ fp::Lightning ] = 2;
	powers.level[ fp::Drain ]	  = 2;
	powers.level[ fp::Rage ]	  = 1;
	jkx::botForceSituation_t s;
	s.hasEnemy = true;
	s.visible  = true;
	s.facing   = true;
	s.gripped  = true;
	s.gripping = true;
	s.distance = 100;
	s.health   = 24;
	s.energy   = 60;
	if ( jkx::BotForceChoiceMP( powers, s ) != fp::Grip ) {
		return false;
	}
	s.academy = true;
	s.facing  = false;
	if ( jkx::BotForceChoiceMP( powers, s ) != fp::Push ) {
		return false;
	}
	s.gripped  = false;
	s.gripping = false;
	s.facing   = true;
	if ( jkx::BotForceChoiceMP( powers, s ) != fp::Lightning ) {
		return false;
	}
	powers.level[ fp::Lightning ] = 0;
	if ( jkx::BotForceChoiceMP( powers, s ) != fp::Rage ) {
		return false;
	}
	s.energy = 61;
	if ( jkx::BotForceChoiceMP( powers, s ) != fp::Grip ) {
		return false;
	}
	s.distance	  = 256;
	s.health	  = 25;
	s.enemySide	  = 1;
	s.enemyEnergy = 11;
	if ( jkx::BotForceChoiceMP( powers, s ) != fp::Drain ) {
		return false;
	}
	s.enemyEnergy = 10;
	return jkx::BotForceChoiceMP( powers, s ) == -1;
}

static constexpr bool BotLightPriorityMP( ) {
	using fp = jkx::forceLoadout_t;
	fp powers;
	powers.side					  = 1;
	powers.level[ fp::Absorb ]	  = 1;
	powers.level[ fp::Protect ]	  = 1;
	powers.level[ fp::Telepathy ] = 1;
	powers.level[ fp::Heal ]	  = 1;
	powers.level[ fp::Pull ]	  = 1;
	powers.level[ fp::See ]		  = 1;
	jkx::botForceSituation_t s;
	s.visible  = true;
	s.hasEnemy = true;
	s.facing   = true;
	s.shocked  = true;
	s.energy   = 76;
	s.health   = 34;
	if ( jkx::BotForceChoiceMP( powers, s ) != fp::Telepathy ) {
		return false;
	}
	s.academy = true;
	if ( jkx::BotForceChoiceMP( powers, s ) != fp::Absorb ) {
		return false;
	}
	s.shocked	= false;
	s.enemySees = true;
	if ( jkx::BotForceChoiceMP( powers, s ) != fp::Protect ) {
		return false;
	}
	s.health  = 35;
	s.tricked = true;
	if ( jkx::BotForceChoiceMP( powers, s ) != fp::See ) {
		return false;
	}
	s.tricked = false;
	if ( jkx::BotForceChoiceMP( powers, s ) != fp::Pull ) {
		return false;
	}
	s.visible = false;
	s.camping = true;
	if ( jkx::BotForceChoiceMP( powers, s ) != -1 ) {
		return false;
	}
	s.hasEnemy = false;
	return jkx::BotForceChoiceMP( powers, s ) == fp::Heal;
}

static_assert( BotDarkPriorityMP( ) );
static_assert( BotLightPriorityMP( ) );
static_assert( jkx::BotForceEnabledMP( false, 1, 4 ) );
static_assert( !jkx::BotForceEnabledMP( true, 1, 4 ) );
static_assert( !jkx::BotForceEnabledMP( false, 0, 0 ) );
static_assert( jkx::BotHostilePowerMP( jkx::forceLoadout_t::Drain ) );
static_assert( !jkx::BotHostilePowerMP( jkx::forceLoadout_t::See ) );
