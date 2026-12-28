// Copyright (C) 2026 JKX
#pragma once

namespace jkx {

// Kothos_HealRosh picks the bolt for the sparks. The separate cgame
// event chooses a hand again and reverses the sense of the random bit.
constexpr const char *KothosHandJK3( bool line, bool draw ) {
	return line == draw ? "rhand" : "lhand";
}

// idAnimBlend saves useFrameBlend, but the explicit frame indices belong
// to the pose owner. A still-playing descent has a finite end time.
constexpr bool RoshSetKneelFrameJK3( bool restore, bool matching, int endTime ) {
	return restore ? matching && endTime < 0 : !matching || endTime >= 0;
}

// AI_Jedi.cpp Jedi_InSpecialMove. Hold Rosh in place while his weapon
// finishes, but don't interrupt the attack to enter the kneeling pose.
constexpr bool RoshWaitJK3( int health, int maximum, bool twin, bool charging ) {
	return twin && health > 0 && health < maximum && ( health == 1 || charging );
}

constexpr int KothosHealJK3( int health, int maximum, int skill, int roll ) {
	const int result = health + 1 + 2 * skill + roll;
	return result < maximum ? result : maximum;
}

// A twin can keep defending during attackDelay, but needs both hands
// free of offensive powers while recharging Rosh.
constexpr bool KothosLockJK3( bool healing, bool attackReady ) {
	return healing || attackReady;
}

} // namespace jkx
