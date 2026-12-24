#pragma once

namespace jkx {
constexpr int SiegeButtonClassJK3MP( int button ) {
	constexpr int order[] = { 0, 5, 4, 1, 2, 3 };
	return button >= 0 && button < 6 ? order[ button ] : -1;
}
}
