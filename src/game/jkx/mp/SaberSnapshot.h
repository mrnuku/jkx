// Copyright (C) 2026 JKX
#pragma once

namespace jkx {
inline int SaberStyleBits( ) {
	return gameLocal.GameVariant( ) == gameVariant_t::JK3MP ? 3 : 2;
}
} // namespace jkx
