#pragma once

namespace jkx {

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
