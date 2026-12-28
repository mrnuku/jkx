// Copyright (C) 2026 JKX
#include "../../../src/game/jkx/jk3sp/ai/BobaDust.h"
#include "../../../src/game/jkx/weapon/SaberReturn.h"

static_assert( !jkx::BobaDustHitJK3SP( 0.1f ) && jkx::BobaDustHitJK3SP( 0.5f ) && !jkx::BobaDustHitJK3SP( 0.9f ) );
static_assert( !jkx::BobaSpookJK3SP( 3000, 0 ) && jkx::BobaSpookJK3SP( 3001, 2499 ) &&
			   !jkx::BobaSpookJK3SP( 3001, 2500 ) );
static_assert( jkx::SaberPulseSP( false, true, 1, true, false, true ) );
static_assert( jkx::SaberPulseSP( false, true, 1, false, true, true ) );
static_assert( !jkx::SaberPulseSP( true, true, 1, true, false, true ) );
static_assert( !jkx::SaberPulseSP( false, false, 1, true, false, true ) );
static_assert( !jkx::SaberPulseSP( false, true, 0, true, false, true ) );
static_assert( !jkx::SaberPulseSP( false, true, 1, false, false, true ) );
static_assert( !jkx::SaberPulseSP( false, true, 1, true, false, false ) );
static_assert( jkx::SaberPulseMP( true, false ) && !jkx::SaberPulseMP( true, true ) &&
			   !jkx::SaberPulseMP( false, false ) );
static_assert( jkx::SaberPulseStrength( -1 ) > 0.019f && jkx::SaberPulseStrength( 1 ) < 0.181f );
