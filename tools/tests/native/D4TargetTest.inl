#include "src/game/jkx/mp/ArenaVoteTargets.h"

static_assert( jkx::VoteModeMP( jkx::gameVariant_t::JK2MP, 0 ) == jkx::voteModeMP_t::FFA );
static_assert( jkx::VoteModeMP( jkx::gameVariant_t::JK3MP, 3 ) == jkx::voteModeMP_t::DUEL );
static_assert( jkx::VoteModeMP( jkx::gameVariant_t::JK2MP, 5 ) == jkx::voteModeMP_t::TEAM );
static_assert( jkx::VoteModeMP( jkx::gameVariant_t::JK3MP, 5 ) == jkx::voteModeMP_t::INVALID );
static_assert( jkx::VoteModeMP( jkx::gameVariant_t::JK3MP, 6 ) == jkx::voteModeMP_t::TEAM );
static_assert( jkx::VoteModeMP( jkx::gameVariant_t::JK2MP, 7 ) == jkx::voteModeMP_t::CTF );
static_assert( jkx::VoteModeMP( jkx::gameVariant_t::JK3MP, 7 ) == jkx::voteModeMP_t::INVALID );
static_assert( jkx::VoteModeMP( jkx::gameVariant_t::JK3MP, 8 ) == jkx::voteModeMP_t::CTF );
static_assert( jkx::VoteModeMP( jkx::gameVariant_t::JK3MP, 4 ) == jkx::voteModeMP_t::INVALID );
static_assert( jkx::VoteModeMP( jkx::gameVariant_t::JK3SP, 0 ) == jkx::voteModeMP_t::INVALID );
static_assert( jkx::StrippedVoteNameJK3MP( "Kyle", "^2Ky^3le" ) );
static_assert( !jkx::StrippedVoteNameJK3MP( "kyle", "^2Kyle" ) );
static_assert( jkx::StrippedVoteNameJK3MP( "Kyle", "K^yle" ) );
static_assert( !jkx::StrippedVoteNameJK3MP( "Kyle", "K^2yle2" ) );
static_assert( jkx::StrippedVoteNameJK3MP( "0123456789012345678901234567890a", "0123456789012345678901234567890b" ) );
