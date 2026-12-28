// Copyright (C) 2026 JKX
#include "../../../src/game/jkx/mp/ArenaVoteLimits.h"

// OpenJK's order is also the numeric server command ABI. Toggling twice
// restores all ten bits without preserving unrelated high bits from -1.
static_assert( jkx::ToggleVoteJK3MP( -1, 0 ) == 1022 );
static_assert( jkx::ToggleVoteJK3MP( -1, 9 ) == 511 );
static_assert( jkx::ToggleVoteJK3MP( 511, 9 ) == 1023 );
static_assert( jkx::ToggleVoteJK3MP( 0, 3 ) == 8 );
static_assert( jkx::ToggleVoteJK3MP( 1, -1 ) == 1 );
static_assert( jkx::ToggleVoteJK3MP( 1, 10 ) == 1 );
static_assert( !jkx::VoteOptionMP( jkx::gameVariant_t::JK2SP, 1, jkx::VOTE_FRAGS_MP, false, false ) );
static_assert( !jkx::VoteOptionMP( jkx::gameVariant_t::JK3SP, -1, jkx::VOTE_WARMUP_MP, false, false ) );
static_assert( jkx::VoteOptionMP( jkx::gameVariant_t::JK2MP, 1, jkx::VOTE_FRAGS_MP, true, false ) );
static_assert( !jkx::VoteOptionMP( jkx::gameVariant_t::JK2MP, 0, jkx::VOTE_TIME_MP, false, false ) );
static_assert( !jkx::VoteOptionMP( jkx::gameVariant_t::JK3MP, 1, jkx::VOTE_FRAGS_MP, false, false ) );
static_assert( jkx::VoteOptionMP( jkx::gameVariant_t::JK3MP, 1, jkx::VOTE_CAPS_MP, true, false ) );
static_assert( !jkx::VoteOptionMP( jkx::gameVariant_t::JK3MP, -1, jkx::VOTE_CAPS_MP, false, false ) );
static_assert( !jkx::VoteOptionMP( jkx::gameVariant_t::JK3MP, -1, jkx::VOTE_FRAGS_MP, true, false ) );
static_assert( !jkx::VoteOptionMP( jkx::gameVariant_t::JK3MP, -1, jkx::VOTE_FRAGS_MP, false, true ) );
static_assert( !jkx::VoteOptionMP( jkx::gameVariant_t::JK3MP, -1, jkx::VOTE_TIME_MP, false, true ) );
static_assert( jkx::VoteOptionMP( jkx::gameVariant_t::JK3MP, 8, jkx::VOTE_WARMUP_MP, false, true ) );
