// Copyright (C) 2026 JKX
#include "../../../src/game/jkx/entity/PortalPolicy.h"

// The orient point is a client-side Academy MP marker. The campaign sky
// remains fixed even when the map contains the same editor helper.
static_assert( jkx::SkyPortalCoordinate( jkx::gameVariant_t::JK3SP, 300, 240, 40, 0.125f ) == 300 );
static_assert( jkx::SkyPortalCoordinate( jkx::gameVariant_t::JK3MP, 300, 240, 40, 0.125f ) == 325 );
static_assert( jkx::SkyPortalCoordinate( jkx::gameVariant_t::JK3MP, 300, 40, 240, 0.125f ) == 275 );
static_assert( jkx::SkyPortalCoordinate( jkx::gameVariant_t::JK3MP, 300, 240, 40, 0 ) == 300 );
