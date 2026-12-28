// Copyright (C) 2026 JKX
#pragma once

class idPlayer;
class idDict;

namespace jkx {
constexpr bool LockedSpeechReadySP( int now, int debounce, int scriptVoiceUntil, bool cinematic ) {
	return !cinematic && debounce < now && scriptVoiceUntil <= now;
}

constexpr int PickupTextUntilSP( bool academy, int now ) {
	return academy ? now + 5000 : 0;
}

void LockedWeaponSpeechSP( idPlayer &player, bool jumping );
void PlayOpticsCueSP( idPlayer &player, bool enable );
void ItemFeedbackSP( idPlayer &player, const idDict &data );
} // namespace jkx
