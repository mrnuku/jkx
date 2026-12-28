// Copyright (C) 2026 JKX
#include "src/game/jkx/jk3mp/ai/Creature.h"
#include "src/game/jkx/jk3mp/ai/Specialist.h"

namespace {

// NPC_RunBehavior admits the two creatures through its enemy branch.
constexpr bool ArenaCreatureN14( bool enemy, bool march, bool saber ) {
	const jkx::weapon_t weapon = saber ? jkx::weapon_t::WP_SABER : jkx::weapon_t::WP_NONE;
	return jkx::SpecialistJK3MP( jkx::specialistMP_t::Creature, weapon, march, enemy, false ) ==
		   jkx::specialistMP_t::Creature;
}

static_assert( !ArenaCreatureN14( false, false, false ) );
static_assert( ArenaCreatureN14( true, false, false ) );
static_assert( !ArenaCreatureN14( true, true, false ) );
static_assert( !ArenaCreatureN14( true, false, true ) );
static_assert( jkx::CreaturePainJK3MP( false, 9 ) == 0 );
static_assert( jkx::CreaturePainJK3MP( false, 10 ) == 2900 );
static_assert( jkx::CreaturePainJK3MP( true, 9 ) == 0 );
static_assert( jkx::CreaturePainJK3MP( true, 10 ) == 1350 );

struct creatureDrawN14_t {
	float rolls[ 3 ];
	int	  next = 0;

	constexpr float operator( )( ) {
		return rolls[ next++ ];
	}
};

constexpr bool StrikeN14( bool mine, float a, float b, float c, int duration, int delay, int damage ) {
	creatureDrawN14_t		draw   = { { a, b, c } };
	const jkx::mineAttack_t attack = jkx::CreatureStrikeJK3MP( mine, 0, draw );
	return attack.duration == duration && attack.impact == delay && attack.damage == damage;
}

static_assert( StrikeN14( false, 0, 0, 0, 1700, 200, 5 ) );
static_assert( StrikeN14( true, 0, 0.6f, 0, 850, 450, 5 ) );
static_assert( StrikeN14( true, 0, 0, 0, 1250, 700, 5 ) );
static_assert( StrikeN14( true, 0, 0.6f, 0.9f, 850, 400, 10 ) );
static_assert( StrikeN14( true, 0.9f, 0, 0, 1750, 950, 10 ) );

} // namespace
