// Copyright (C) 2026 JKX
#pragma once

#include "../../GameVariant.h"

namespace jkx {

constexpr int GasJetDelay( bool first, float sample ) {
	return first ? int( 6000 + sample * 12000 ) : int( 12000 + sample * 16000 );
}

constexpr int PlantedBombUseJK3( int count ) {
	return count == 2 ? 1 : 0;
}

constexpr bool ConcealedTripMine( gameVariant_t variant, bool named, int flags ) {
	return variant == gameVariant_t::JK3SP && named && ( flags & 4 );
}

constexpr bool MapMineStarts( bool named, int flags ) {
	return !named || ( flags & 1 );
}

} // namespace jkx
