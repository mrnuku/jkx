// Copyright (C) 2026 JKX
#pragma once

namespace jkx {
constexpr bool BotPushProjectileMP( bool explosive, bool fullRange, float distanceSquared, float skill ) {
	return explosive && !fullRange && distanceSquared <= 256 * 256 && skill > 2;
}

constexpr bool BotSeekMasterMP( bool masterMode, bool carrying, bool hazard, bool camping ) {
	return masterMode && !carrying && !hazard && !camping;
}

constexpr bool BotCloseOnSaberMP( bool loose, float distanceSquared ) {
	return loose && distanceSquared < 256 * 256;
}

constexpr bool BotChallengeMP( bool academy, bool enabled, bool holstered, float distance, float pitch, float yaw ) {
	return academy && enabled && holstered && distance < 400 && pitch >= -50 && pitch <= 50 && yaw >= -50 && yaw <= 50;
}
}
