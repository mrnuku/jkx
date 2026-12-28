// Copyright (C) 2026 JKX
#include "src/game/jkx/mp/ArenaVoteTargets.h"
#include "src/game/jkx/jk3mp/ai/BotPopulation.h"

static_assert( jkx::SiegeVoteMP( jkx::gameVariant_t::JK3MP, false, jkx::GAME_JK3, true, true ) );
static_assert( !jkx::SiegeVoteMP( jkx::gameVariant_t::JK3MP, true, jkx::GAME_JK3, true, true ) );
static_assert( !jkx::SiegeVoteMP( jkx::gameVariant_t::JK2MP, false, jkx::GAME_JK3, true, true ) );
static_assert( !jkx::SiegeVoteMP( jkx::gameVariant_t::JK3SP, false, jkx::GAME_JK3, true, true ) );
static_assert( !jkx::SiegeVoteMP( jkx::gameVariant_t::JK3MP, false, jkx::GAME_JK2, true, true ) );
static_assert( !jkx::SiegeVoteMP( jkx::gameVariant_t::JK3MP, false, jkx::GAME_JK3, false, true ) );
static_assert( !jkx::SiegeVoteMP( jkx::gameVariant_t::JK3MP, false, jkx::GAME_JK3, true, false ) );

namespace jkx {
// A mode change needs a different, matching map. It must not turn a
// plain team map vote into a change of rules or mix the two titles.
static_assert( TeamRuleVoteMP( gameVariant_t::JK2MP, false, GAME_JK2, true, true, false, true ) );
static_assert( TeamRuleVoteMP( gameVariant_t::JK2MP, true, GAME_JK2, false, false, false, true ) );
static_assert( TeamRuleVoteMP( gameVariant_t::JK3MP, false, GAME_JK3, true, false, true, true ) );
static_assert( TeamRuleVoteMP( gameVariant_t::JK3MP, true, GAME_JK3, false, false, false, true ) );
static_assert( !TeamRuleVoteMP( gameVariant_t::JK2MP, false, GAME_JK2, true, false, true, true ) );
static_assert( !TeamRuleVoteMP( gameVariant_t::JK3MP, true, GAME_JK3, false, false, true, true ) );
static_assert( !TeamRuleVoteMP( gameVariant_t::JK3MP, false, GAME_JK3, false, false, false, true ) );
static_assert( !TeamRuleVoteMP( gameVariant_t::JK2MP, true, GAME_JK2, false, false, false, false ) );
static_assert( !TeamRuleVoteMP( gameVariant_t::JK3MP, false, GAME_JK3, true, true, true, true ) );
static_assert( !TeamRuleVoteMP( gameVariant_t::JK2MP, true, GAME_JK3, false, false, false, true ) );
} // namespace jkx
static_assert( !jkx::CheckMinimumPlayersJK3( 10000, 0, false, true ) );
static_assert( jkx::CheckMinimumPlayersJK3( 10000, 0, false, false ) );
