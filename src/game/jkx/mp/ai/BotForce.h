// Copyright (C) 2026 JKX
#pragma once

#include "../../jk2mp/ai/BotTactics.h"
#include "../Enhancement.h"
#include "../HeldForce.h"

namespace jkx {
struct botForceSituation_t {
	bool  academy		 = false;
	bool  visible		 = false;
	bool  facing		 = false;
	bool  pushProjectile = false;
	bool  gripped		 = false;
	bool  crippled		 = false;
	bool  shocked		 = false;
	bool  gripping		 = false;
	bool  tricked		 = false;
	bool  enemySees		 = false;
	int	  enemySide		 = 0;
	int	  enemyEnergy	 = 0;
	float distance		 = 0;
	int	  energy		 = 0;
	int	  health		 = 0;
	bool  hasEnemy		 = false;
	bool  camping		 = false;
};

constexpr bool BotForceEnabledMP( bool academy, int enabled, int disabled ) {
	// Academy checks the whole disable mask here, not just the chosen bit.
	return enabled && ( !academy || !disabled );
}

constexpr bool BotHostilePowerMP( int power ) {
	using fp = forceLoadout_t;
	return power == fp::Grip || power == fp::Lightning || power == fp::Drain || power == fp::Push ||
		   power == fp::Pull || power == fp::Telepathy;
}

constexpr int BotForceChoiceMP( const forceLoadout_t &powers, const botForceSituation_t &s ) {
	using fp		= forceLoadout_t;
	const int *rank = powers.level;
	if ( s.visible ) {
		const bool push = rank[ fp::Push ] && s.energy > 20;
		// Academy moved the grip escape ahead of alignment powers and
		// removed the view test. Outcast only prioritizes incoming missiles.
		if ( push && ( s.academy ? s.pushProjectile || s.gripped : s.pushProjectile && s.facing ) ) {
			return fp::Push;
		}
		if ( powers.side == 2 ) {
			if ( rank[ fp::Grip ] && s.gripping && s.facing ) {
				return fp::Grip;
			}
			if ( rank[ fp::Lightning ] && s.distance < 300 && s.energy > 50 && s.facing ) {
				return fp::Lightning;
			}
			if ( rank[ fp::Grip ] && s.distance < 256 && s.energy > GripReserveMP( rank[ fp::Grip ] ) && s.facing ) {
				return fp::Grip;
			}
			if ( rank[ fp::Rage ] && s.health < 25 && s.energy > 50 ) {
				return fp::Rage;
			}
			if ( rank[ fp::Drain ] && s.distance < 512 && s.energy > 50 && s.facing && s.enemyEnergy > 10 &&
				 s.enemySide == 1 ) {
				return fp::Drain;
			}
		} else if ( powers.side == 1 ) {
			const bool absorb = rank[ fp::Absorb ] && s.energy > EnhancementCostMP( fp::Absorb, rank[ fp::Absorb ] );
			if ( s.academy && absorb && ( s.crippled || s.shocked ) ) {
				return fp::Absorb;
			}
			if ( rank[ fp::Telepathy ] && s.distance < 512 && s.energy > 20 && s.facing && !s.enemySees ) {
				return fp::Telepathy;
			}
			if ( absorb && s.health < 75 && s.enemySide == 2 ) {
				return fp::Absorb;
			}
			if ( rank[ fp::Protect ] && s.health < 35 &&
				 s.energy > EnhancementCostMP( fp::Protect, rank[ fp::Protect ] ) ) {
				return fp::Protect;
			}
		}
		if ( push && s.gripped && s.facing ) {
			return fp::Push;
		}
		if ( rank[ fp::Speed ] && s.health < 25 && s.energy > 50 ) {
			return fp::Speed;
		}
		if ( rank[ fp::See ] && s.tricked && s.energy > 20 ) {
			return fp::See;
		}
		if ( rank[ fp::Pull ] && s.distance < 256 && s.energy > 75 && s.facing ) {
			return fp::Pull;
		}
	}
	return BotMayHeal( s.academy, s.health, rank[ fp::Heal ], s.energy, s.hasEnemy, s.camping ) ? fp::Heal : -1;
}
} // namespace jkx
