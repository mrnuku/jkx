// Copyright (C) 2026 JKX
#include "src/game/jkx/mp/ai/BotOrders.h"

static_assert( jkx::BotAttackFlagMP( 1 ) == 0x100000 && jkx::BotAttackFlagMP( 2 ) == 0x80000 );
static_assert( !jkx::BotAttackFlagMP( 0 ) );
static_assert( jkx::BotChooseObjectiveMP( true, 1, 0, 0 ) == 1 );
static_assert( jkx::BotChooseObjectiveMP( false, 1, 1, 0 ) == 2 );
static_assert( jkx::BotChooseObjectiveMP( false, 2, 1, 0 ) == 1 );
static_assert( jkx::BotChooseObjectiveMP( false, 6, 2, 0 ) == 2 );
static_assert( jkx::BotChooseObjectiveMP( false, 6, 3, 0 ) == 1 );
static_assert( jkx::BotChooseObjectiveMP( true, 6, 3, 2 ) == 2 );
static_assert( jkx::BotChooseObjectiveMP( false, 1, 1, 1 ) == 1 );
static_assert( jkx::BotIssueObjectiveMP( 4, 2 ) && !jkx::BotIssueObjectiveMP( 4, 3 ) );
static_assert( jkx::BotIssueObjectiveMP( 5, 2 ) && !jkx::BotIssueObjectiveMP( 5, 3 ) );
static_assert( jkx::BotDefendObjectiveMP( 1, false ) && !jkx::BotDefendObjectiveMP( 1, true ) );
static_assert( jkx::BotDefendObjectiveMP( 2, true ) && !jkx::BotDefendObjectiveMP( 0, false ) );
