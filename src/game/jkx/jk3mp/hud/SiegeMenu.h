#pragma once

namespace jkx {
constexpr int SiegeFooterJK3MP( int x, int y ) {
	return y >= 460 && y < 486 ? ( x >= 325 && x < 475 ? 1 : x >= 480 && x < 630 ? 2 : 0 ) : 0;
}

constexpr int SiegeClassHitJK3MP( int x, int y ) {
	return y >= 165 && y < 210 && x >= 328 && x < 628 && ( x - 328 ) % 51 < 45 ? ( x - 328 ) / 51 : -1;
}

constexpr int SiegeSideHitJK3MP( int x, int y ) {
	return x >= 355 && x < 400 && y >= 66 && y < 111 ? 1 : x >= 455 && x < 500 && y >= 67 && y < 112 ? 2 : 0;
}

constexpr int SiegeButtonClassJK3MP( int button ) {
	constexpr int order[] = { 0, 5, 4, 1, 2, 3 };
	return button >= 0 && button < 6 ? order[ button ] : -1;
}
}
