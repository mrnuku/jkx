// Copyright (C) 2026 JKX
#include "src/game/jkx/entity/CloudLayer.h"

namespace {
constexpr jkx::cloudLayer_t diskLayer		= { 0, 2048, 128, 0 };
constexpr jkx::cloudLayer_t tubeLayer		= { 3, 1000, 100, 2 };
constexpr jkx::cloudLayer_t curvedDiskLayer = { 2, 1000, 100, -2 };
static_assert( diskLayer.Rings( ) == 4 && !diskLayer.Alternate( ) && diskLayer.Radius( 0 ) == 0 &&
			   diskLayer.Radius( 3 ) == 2048 && diskLayer.Height( 2 ) == 0 && diskLayer.Strip( 2 ).brightness == 0.4f );
static_assert( tubeLayer.Rings( ) == 6 && tubeLayer.Alternate( ) && tubeLayer.Radius( 0 ) == 100 &&
			   tubeLayer.Radius( 3 ) == 550 && tubeLayer.Radius( 5 ) == 1000 && tubeLayer.Height( 3 ) == -20 &&
			   tubeLayer.Strip( 0 ).brightness == 0 && tubeLayer.Strip( 1 ).brightness == 0.45f &&
			   tubeLayer.Strip( 5 ).brightness == 0 && tubeLayer.Height( 5 ) == 0 );
static_assert( curvedDiskLayer.Alternate( ) && !curvedDiskLayer.Tube( ) && curvedDiskLayer.Height( 3 ) == -40 &&
			   curvedDiskLayer.Index( 2, 12 ) == curvedDiskLayer.Index( 2, 0 ) && tubeLayer.Index( 5, 11 ) == 71 );
}
