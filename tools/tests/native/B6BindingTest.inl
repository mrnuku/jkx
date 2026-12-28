// Copyright (C) 2026 JKX
#include "../../../src/game/jkx/mp/ai/BotObjectiveBinding.h"

static_assert( jkx::BotAttackFlagMP( 1 ) == 0x100000 );
static_assert( jkx::BotAttackFlagMP( 2 ) == 0x80000 );

constexpr bool B6ObjectiveLinks( ) {
	const int links[]  = { 2, -1, 1, 4, 3 };
	int		  terminal = -1;
	return jkx::BotObjectiveTerminalMP( links, 0, terminal ) && terminal == 1 &&
		   jkx::BotObjectiveTerminalMP( links, 1, terminal ) && terminal == 1 &&
		   !jkx::BotObjectiveTerminalMP( links, 3, terminal );
}

static_assert( B6ObjectiveLinks( ) );
