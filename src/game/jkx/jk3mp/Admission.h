// Copyright (C) 2026 JKX
#pragma once

#include "../../mp/Moderation.h"

namespace jkx {
// CompareIPs ignores the port. Use the verified channel address, including
// all 128 bits of IPv6, rather than a client-provided userinfo string.
inline bool CompareIPsJK3MP( const mpModAddress_t &incoming, const mpModAddress_t &connected ) {
	return MPModSameAddress( incoming, connected );
}

constexpr bool TooManyConnectionsJK3MP( int count, int maximum ) {
	// OpenJK ClientConnect tests the existing slots before adding this one.
	// With the default of three, the fourth connection is still allowed.
	return count > maximum;
}
} // namespace jkx
