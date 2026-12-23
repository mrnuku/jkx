#include "src/game/jkx/mp/ArenaVoteTargets.h"
#include "src/game/jkx/jk3mp/ai/BotPopulation.h"

static_assert( jkx::SiegeVoteMP( jkx::gameVariant_t::JK3MP, false, jkx::GAME_JK3, true, true ) );
static_assert( !jkx::SiegeVoteMP( jkx::gameVariant_t::JK3MP, true, jkx::GAME_JK3, true, true ) );
static_assert( !jkx::SiegeVoteMP( jkx::gameVariant_t::JK2MP, false, jkx::GAME_JK3, true, true ) );
static_assert( !jkx::SiegeVoteMP( jkx::gameVariant_t::JK3SP, false, jkx::GAME_JK3, true, true ) );
static_assert( !jkx::SiegeVoteMP( jkx::gameVariant_t::JK3MP, false, jkx::GAME_JK2, true, true ) );
static_assert( !jkx::SiegeVoteMP( jkx::gameVariant_t::JK3MP, false, jkx::GAME_JK3, false, true ) );
static_assert( !jkx::SiegeVoteMP( jkx::gameVariant_t::JK3MP, false, jkx::GAME_JK3, true, false ) );
static_assert( !jkx::CheckMinimumPlayersJK3( 10000, 0, false, true ) );
static_assert( jkx::CheckMinimumPlayersJK3( 10000, 0, false, false ) );
