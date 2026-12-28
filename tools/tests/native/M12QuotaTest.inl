// Copyright (C) 2026 JKX
#include "src/game/jkx/entity/TriggerPolicy.h"
#include "src/game/jkx/jk3sp/script/Prisoner.h"

static_assert( jkx::PilotQuotaJK3SP( true, 32, false, 1, 2 ) );
static_assert( !jkx::PilotQuotaJK3SP( true, 32, false, 2, 2 ) );
static_assert( !jkx::PilotQuotaJK3SP( true, 32, false, 0, -1 ) );
static_assert( !jkx::PilotQuotaJK3SP( true, 32, true, 0, 2 ) );
static_assert( jkx::PilotQuotaJK3SP( false, 32, true, 2, 2 ) );
static_assert( jkx::PilotQuotaJK3SP( true, 0, false, 2, 2 ) );
static_assert( jkx::PrisonerTotalJK3( 3.75f ) == 3 );
static_assert( jkx::PrisonerTotalJK3( -2.5f ) == -2 );
