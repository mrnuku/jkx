// Copyright (C) 2026 JKX
#include "src/game/jkx/mp/ai/BotObjectiveGoal.h"

static_assert( jkx::BotObjectivePointMP( 0x110000, 0x100000, true ) );
static_assert( !jkx::BotObjectivePointMP( 0x110000, 0x80000, true ) );
static_assert( !jkx::BotObjectivePointMP( 0x110000, 0x100000, false ) );
static_assert( jkx::BotChaseObjectiveWeaponMP( 0, 1000, true ) );
static_assert( jkx::BotChaseObjectiveWeaponMP( 0, 14999, true ) );
static_assert( !jkx::BotChaseObjectiveWeaponMP( 0, 15000, true ) );
static_assert( !jkx::BotChaseObjectiveWeaponMP( 0, 999, true ) );
static_assert( !jkx::BotChaseObjectiveWeaponMP( 0, 1000, false ) );
static_assert( !jkx::BotChaseObjectiveWeaponMP( 1, 1000, true ) );

static_assert( jkx::BotObjectiveActionMP( 1023, true, true, false ) == jkx::botObjectiveAction_t::shoot );
static_assert( jkx::BotObjectiveActionMP( 1024, true, true, false ) == jkx::botObjectiveAction_t::none );
static_assert( jkx::BotObjectiveActionMP( 128, true, false, false ) == jkx::botObjectiveAction_t::none );
static_assert( jkx::BotObjectiveActionMP( 127, true, false, false ) == jkx::botObjectiveAction_t::touch );
static_assert( jkx::BotObjectiveActionMP( 127, false, true, true ) == jkx::botObjectiveAction_t::touch );
static_assert( jkx::BotObjectiveActionMP( 127, true, true, true ) == jkx::botObjectiveAction_t::none );
static_assert( jkx::BotObjectiveDeadlineMP( 11000, 1000, true ) == 1100 );
static_assert( jkx::BotObjectiveDeadlineMP( 1050, 1000, true ) == 1050 );
static_assert( jkx::BotObjectiveDeadlineMP( 11000, 1000, false ) == 11000 );
