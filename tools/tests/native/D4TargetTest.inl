// Copyright (C) 2026 JKX
#include "src/game/jkx/mp/ArenaVoteTargets.h"
#include "src/game/jkx/mp/ArenaSpecial.h"

static_assert( jkx::CaptureArenaMP( jkx::gameVariant_t::JK2MP, true, true, true ) );
static_assert( !jkx::CaptureArenaMP( jkx::gameVariant_t::JK2MP, true, true, false ) );
static_assert( !jkx::CaptureArenaMP( jkx::gameVariant_t::JK2MP, true, false, true ) );
static_assert( !jkx::CaptureArenaMP( jkx::gameVariant_t::JK3MP, true, true, true ) );
static_assert( jkx::YsalamiriMP( false, true, true, false ) );
static_assert( jkx::YsalamiriMP( false, true, false, true ) );
static_assert( !jkx::YsalamiriMP( false, true, false, false ) );
static_assert( !jkx::YsalamiriMP( false, false, true, false ) );
static_assert( jkx::YsalamiriMP( true, false, false, false ) );

static_assert( jkx::VoteSelectorsMP( false, true, false, 1, false ).rules == 1 );
static_assert( jkx::VoteSelectorsMP( true, true, false, 2, true ).rules == 2 );
static_assert( !jkx::VoteSelectorsMP( true, true, false, 2, true ).power );
static_assert( !jkx::VoteSelectorsMP( false, false, true, 0, true ).power );
static_assert( jkx::VoteSelectorsMP( true, false, true, 2, true ).power );
static_assert( jkx::VoteSelectorsMP( true, false, true, 2, true ).rules == 0 );
static_assert( !jkx::VoteSelectorsMP( true, false, true, 0, false ).power );
static_assert( !jkx::VoteSelectorsMP( true, false, false, 2, true ).power &&
			   jkx::VoteSelectorsMP( true, false, false, 2, true ).rules == 0 );

static_assert( jkx::VoteCurrentMapMP( true, true ) );
static_assert( !jkx::VoteCurrentMapMP( false, true ) && !jkx::VoteCurrentMapMP( true, false ) );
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
