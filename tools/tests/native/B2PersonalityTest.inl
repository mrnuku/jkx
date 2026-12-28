// Copyright (C) 2026 JKX
#include "src/game/jkx/jk2mp/ai/BotPersonalityPolicy.h"

static_assert( !jkx::BotProtects( -1, true ) && !jkx::BotProtects( 1, false ) );
static_assert( jkx::BotProtects( 1, true ) && jkx::BotProtects( 2, false ) );
static_assert( !jkx::BotMourns( 1, false, false ) && jkx::BotMourns( 1, true, false ) );
static_assert( !jkx::BotMourns( 2, true, true ) && !jkx::BotMourns( -1, true, false ) );
static_assert( jkx::BotClaimsKill( 7, 7, 7 ) && !jkx::BotClaimsKill( 7, 7, -1 ) );
static_assert( !jkx::BotClaimsKill( 7, 6, 7 ) && !jkx::BotClaimsKill( 4103, 7, 7 ) );
static_assert( jkx::BotChatLine( 3, 0 ) == 0 && jkx::BotChatLine( 3, 1 ) == 0 );
static_assert( jkx::BotChatLine( 3, 2 ) == 1 && jkx::BotChatLine( 3, 3 ) == 2 && jkx::BotChatLine( 3, 4 ) == 2 );
static_assert( jkx::BotTyping( 99, 100, false ) && !jkx::BotTyping( 100, 100, false ) &&
			   !jkx::BotTyping( 99, 100, true ) );
