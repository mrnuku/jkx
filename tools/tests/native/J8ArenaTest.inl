#include "src/game/jkx/jk3mp/ai/JediSpecial.h"

static_assert( jkx::JediCloakStateJK3MP( false, false, false, -1 ) );
static_assert( jkx::JediCloakStateJK3MP( true, false, false, 0 ) );
static_assert( !jkx::JediCloakStateJK3MP( false, false, false, 0 ) );
static_assert( !jkx::JediCloakStateJK3MP( true, true, false, -1 ) );
static_assert( !jkx::JediCloakStateJK3MP( true, false, true, -1 ) );
static_assert( !jkx::JediCloakStateJK3MP( true, false, false, 1 ) );
static_assert( !jkx::JediAmbushRangeJK3MP( 0, 0, true ) );
static_assert( !jkx::JediAmbushRangeJK3MP( 513, 0, true ) );
static_assert( jkx::JediAmbushRangeJK3MP( 512, 64 * 64, false ) );
static_assert( !jkx::JediAmbushRangeJK3MP( 1, 65 * 65, false ) );
static_assert( jkx::JediAmbushRangeJK3MP( 1, 384 * 384, true ) );
static_assert( !jkx::JediAmbushRangeJK3MP( 1, 385 * 385, true ) );
static_assert( !jkx::JediVictoryWalkJK3MP( true, 64 * 64 ) );
static_assert( !jkx::JediVictoryWalkJK3MP( false, 65 * 65 ) );
static_assert( jkx::JediVictoryWalkJK3MP( true, 65 * 65 ) );
