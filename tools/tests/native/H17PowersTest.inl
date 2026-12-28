// Copyright (C) 2026 JKX
#include "src/game/jkx/hud/PowerIcons.h"

static_assert( jkx::CampaignRecoveryIcon( 99, 100, false ) );
static_assert( !jkx::CampaignRecoveryIcon( 100, 100, false ) );
static_assert( !jkx::CampaignRecoveryIcon( 99, 100, true ) );
static_assert( jkx::powerIcons::Show( false, false ) );
static_assert( !jkx::powerIcons::Show( false, true ) );
static_assert( !jkx::powerIcons::Show( true, false ) );
static_assert( jkx::powerIcons::Duration( jkx::forceLoadout_t::Absorb ) );
static_assert( !jkx::powerIcons::Duration( jkx::forceLoadout_t::Lightning ) );
static_assert( !jkx::powerIcons::Duration( jkx::forceLoadout_t::Grip ) );
static_assert( jkx::powerIcons::sorted[ 5 ] == jkx::forceLoadout_t::Levitation );
static_assert( jkx::powerIcons::sorted[ 17 ] == jkx::forceLoadout_t::SaberThrow );
static_assert( jkx::powerIcons::ColumnY( 8 ) == 346 );
static_assert( jkx::powerIcons::ColumnX( 9 ) == 52 && jkx::powerIcons::ColumnY( 9 ) == 10 );
static_assert( jkx::powerIcons::ActiveX( true, 1 ) == 202 && jkx::powerIcons::ActiveY( true ) == 332 );
static_assert( jkx::powerIcons::ActiveX( false, 1 ) == 138 && jkx::powerIcons::ActiveY( false ) == 400 );
static_assert( jkx::powerIcons::DurationMask( 0, false, false, 0, 0, 0, 0 ) == 0 );
static_assert( jkx::powerIcons::DurationMask( 50, true, true, 50, 49, 0, 51 ) ==
			   ( ( 1 << jkx::forceLoadout_t::Speed ) | ( 1 << jkx::forceLoadout_t::Telepathy ) |
				 ( 1 << jkx::forceLoadout_t::See ) | ( 1 << jkx::forceLoadout_t::Absorb ) ) );
static_assert( jkx::powerIcons::VisiblePickup( 0, true, false, 500, 0 ) );
static_assert( !jkx::powerIcons::VisiblePickup( 1, true, false, 500, 0 ) );
static_assert( !jkx::powerIcons::VisiblePickup( 2, false, true, 500, 500 ) );
static_assert( jkx::powerIcons::VisiblePickup( 5, false, false, 500, 501 ) );
static_assert( jkx::powerIcons::Seconds( 100, 100 ) == -1 );
static_assert( jkx::powerIcons::Seconds( 100, 1099 ) == 0 );
static_assert( jkx::powerIcons::Seconds( 100, 1100 ) == 1 );
static_assert( jkx::powerIcons::Seconds( 100, 999100 ) == -1 );
