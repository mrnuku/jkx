// Copyright (C) 2026 JKX
#pragma once

namespace jkx {
constexpr bool BotAimObjectiveMP( int health, bool damageable, bool hasEnemy, float distance ) {
	return health > 0 && damageable && ( !hasEnemy || distance > 256 );
}

constexpr bool BotObjectiveConeMP( float pitch, float yaw ) {
	return pitch >= -15 && pitch <= 15 && yaw >= -15 && yaw <= 15;
}
}
