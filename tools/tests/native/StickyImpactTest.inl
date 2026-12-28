// Copyright (C) 2026 JKX
#include "src/game/jkx/sp/weapon/StickyImpact.h"

constexpr bool CheckStickyImpact( jkx::gameVariant_t variant, bool campaign ) {
	return jkx::StickyReboundSP( variant, true, false ) == campaign &&
		   jkx::StickyReboundSP( variant, false, true ) == campaign && !jkx::StickyReboundSP( variant, false, false );
}

static_assert( CheckStickyImpact( jkx::gameVariant_t::JK2SP, true ) );
static_assert( CheckStickyImpact( jkx::gameVariant_t::JK3SP, true ) );
static_assert( CheckStickyImpact( jkx::gameVariant_t::JK2MP, false ) );
static_assert( CheckStickyImpact( jkx::gameVariant_t::JK3MP, false ) );
static_assert( CheckStickyImpact( jkx::gameVariant_t::NONE, false ) );
static_assert( jkx::StickyImpulseSP( 0.0f ) == 10.0f );
static_assert( -100.0f + jkx::StickyImpulseSP( -100.0f ) == 70.0f );
static_assert( !jkx::StickyStopsSP( 0.7f, 20.0f ) );
static_assert( jkx::StickyStopsSP( 0.701f, -100.0f ) );
static_assert( jkx::StickyStopsSP( 1.0f, 39.99f ) );
static_assert( !jkx::StickyStopsSP( 1.0f, -50.0f + jkx::StickyImpulseSP( -50.0f ) ) );
