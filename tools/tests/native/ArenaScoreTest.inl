// Copyright (C) 2026 JKX
#include "src/game/jkx/mp/ArenaScore.h"

static_assert( jkx::DuelDeathCreditMP( 2, 2, 7 ) == 7 );
static_assert( jkx::DuelDeathCreditMP( 7, 2, 7 ) == 2 );
static_assert( jkx::DuelDeathCreditMP( 0, 0, -1 ) == -1 );
static_assert( jkx::DuelDeathCreditMP( 2, 2, 2 ) == -1 );
static_assert( jkx::DuelDeathCreditMP( 3, 2, 7 ) == -1 );
static_assert( jkx::ChargeTeamExitMP( jkx::gameVariant_t::JK2MP, true, true ) );
static_assert( !jkx::ChargeTeamExitMP( jkx::gameVariant_t::JK3MP, true, true ) );
static_assert( !jkx::ChargeTeamExitMP( jkx::gameVariant_t::JK2MP, true, false ) );
static_assert( !jkx::ChargeTeamExitMP( jkx::gameVariant_t::JK2MP, false, true ) );
static_assert( jkx::CountTeamFragMP( true, false ) );
static_assert( !jkx::CountTeamFragMP( true, true ) );
static_assert( !jkx::CountTeamFragMP( false, false ) );
