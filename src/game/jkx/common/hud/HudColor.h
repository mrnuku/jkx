// Copyright (C) 2026 JKX
#pragma once

namespace jkx {
constexpr int HudColorMP( char code ) {
	return code >= '0' && code <= '9' ? ( code - '0' ) & 7 : -1;
}
} // namespace jkx
