#pragma once

namespace jkx {

constexpr bool PatrolDue( int now, int debounce ) {
	return now > debounce;
}

constexpr int PatrolDeadline( int now, float vigilance ) {
	return now + int( vigilance * 1000 );
}

constexpr int SleepInterval( bool saber, int difficulty, bool senior ) {
	return saber && difficulty >= 2 && senior ? 50 : 100;
}

constexpr bool GuardScan( float draw ) {
	return draw < 0.5f;
}

} // namespace jkx
