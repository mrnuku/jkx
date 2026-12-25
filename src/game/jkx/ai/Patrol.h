#pragma once

namespace jkx {

constexpr bool PatrolDue( int now, int debounce ) {
	return now > debounce;
}

constexpr int PatrolDeadline( int now, float vigilance ) {
	return now + int( vigilance * 1000 );
}

constexpr bool GuardScan( float draw ) {
	return draw < 0.5f;
}

} // namespace jkx
