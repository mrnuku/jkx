#include "src/game/jkx/jk3mp/ai/Creature.h"

namespace {

// Only an enemy-team profile reaches the two MP specialist combat routines.
static_assert( !jkx::CreatureBehaviorJK3MP( false, false, false, true ) );
static_assert( jkx::CreatureBehaviorJK3MP( true, false, false, true ) );
static_assert( !jkx::CreatureBehaviorJK3MP( true, true, false, true ) );
static_assert( !jkx::CreatureBehaviorJK3MP( true, false, true, true ) );
static_assert( !jkx::CreatureBehaviorJK3MP( true, false, false, false ) );
static_assert( jkx::CreaturePainJK3MP( false, 9 ) == 0 );
static_assert( jkx::CreaturePainJK3MP( false, 10 ) == 2900 );
static_assert( jkx::CreaturePainJK3MP( true, 9 ) == 0 );
static_assert( jkx::CreaturePainJK3MP( true, 10 ) == 1350 );
static_assert( !jkx::CreatureAdvanceJK3MP( 54 * 54, false, true ) );
static_assert( jkx::CreatureAdvanceJK3MP( 54 * 54 + 1, false, true ) );
static_assert( jkx::CreatureAdvanceJK3MP( 0, true, true ) );
static_assert( !jkx::CreatureAdvanceJK3MP( 128 * 128, false, false ) );

constexpr jkx::creatureStrike_t howlerBite = jkx::CreatureStrikeJK3MP( false, false, false, false );
constexpr jkx::creatureStrike_t mineBite1  = jkx::CreatureStrikeJK3MP( true, false, true, false );
constexpr jkx::creatureStrike_t mineBite2  = jkx::CreatureStrikeJK3MP( true, false, false, false );
constexpr jkx::creatureStrike_t mineBite3  = jkx::CreatureStrikeJK3MP( true, false, true, true );
constexpr jkx::creatureStrike_t mineBite4  = jkx::CreatureStrikeJK3MP( true, true, false, false );
static_assert( howlerBite.duration == 1700 && howlerBite.delay == 200 && !howlerBite.heavy );
static_assert( mineBite1.duration == 850 && mineBite1.delay == 450 && !mineBite1.heavy );
static_assert( mineBite2.duration == 1250 && mineBite2.delay == 700 && !mineBite2.heavy );
static_assert( mineBite3.duration == 850 && mineBite3.delay == 400 && mineBite3.heavy );
static_assert( mineBite4.duration == 1750 && mineBite4.delay == 950 && mineBite4.heavy );

} // namespace
