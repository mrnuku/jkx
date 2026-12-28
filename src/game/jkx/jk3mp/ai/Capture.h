// Copyright (C) 2026 JKX
#pragma once

namespace jkx {

constexpr bool RancorReplicaJK3MP( bool sameInstance, bool stale, bool hidden, bool alive, int joint, int hand,
								   int jaw ) {
	return sameInstance && !stale && !hidden && alive && joint >= 0 && ( joint == hand || joint == jaw );
}

} // namespace jkx
