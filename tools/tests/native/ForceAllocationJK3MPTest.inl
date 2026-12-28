// Copyright (C) 2026 JKX
#include "src/game/jkx/jk3mp/ForceAllocation.h"

namespace {
constexpr bool CheckClassForceRanksJK3MP( ) {
	using power = jkx::forceLoadout_t;
	power powers;
	powers.side							= 2;
	powers.level[ power::SaberOffense ] = 3;
	// Cultist carries powers from the class, independent of user alignment.
	if ( !jkx::ClassForceRanksJK3MP( "010220110000020000", powers ) || powers.side ||
		 powers.level[ power::SaberOffense ] || powers.level[ power::Levitation ] != 1 ||
		 powers.level[ power::Drain ] != 2 || powers.level[ power::Lightning ] != 1 ) {
		return false;
	}
	if ( !jkx::ClassForceRanksJK3MP( "000000000000000000", powers ) || powers.level[ power::Levitation ] ) {
		return false;
	}
	return !jkx::ClassForceRanksJK3MP( "31", powers ) && !jkx::ClassForceRanksJK3MP( "310000000000000005", powers ) &&
		   !powers.level[ power::Heal ] && !powers.level[ power::Levitation ];
}

constexpr bool CheckBotForceRanksJK3MP( ) {
	using power = jkx::forceLoadout_t;
	power light;
	power dark;
	dark.side = 2;
	jkx::BotForceRanksJK3MP( 0, light );
	if ( light.level[ power::Push ] || light.level[ power::Absorb ] ) {
		return false;
	}
	jkx::BotForceRanksJK3MP( 3, light );
	jkx::BotForceRanksJK3MP( 3, dark );
	if ( light.level[ power::Absorb ] != 3 || light.level[ power::Heal ] || dark.level[ power::Drain ] ||
		 light.level[ power::Push ] != 3 || dark.level[ power::Pull ] != 3 ) {
		return false;
	}
	jkx::BotForceRanksJK3MP( 4, light );
	jkx::BotForceRanksJK3MP( 4, dark );
	return light.level[ power::Heal ] == 3 && light.level[ power::Protect ] == 3 && !light.level[ power::Grip ] &&
		   dark.level[ power::Grip ] == 3 && dark.level[ power::Lightning ] == 3 && dark.level[ power::Rage ] == 3 &&
		   dark.level[ power::Drain ] == 3 && !dark.level[ power::Absorb ];
}

static_assert( CheckClassForceRanksJK3MP( ) );
static_assert( CheckBotForceRanksJK3MP( ) );
}
