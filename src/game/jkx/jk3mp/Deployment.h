// Copyright (C) 2026 JKX
#pragma once

#include "../mp/Deployment.h"

namespace jkx {
constexpr int TrapActivationJK3( bool proximity ) {
	return TrapActivationMP( proximity );
}

constexpr bool ProximityExpiredJK3( int now, int armedAt ) {
	return now > armedAt - TrapActivationJK3( true ) + 30000;
}

constexpr bool TriggersProximityJK3( float distanceSquared, bool teammate, bool friendlyFire ) {
	return ( !teammate || friendlyFire ) && distanceSquared < 128.0f * 128.0f;
}

constexpr bool LimitDeploymentsJK3( int role, bool cheats ) {
	return role == 1 || ( role == 2 && !cheats );
}
}
