// Copyright (C) 2026 JKX
#pragma once

namespace jkx {
// WP_SaberBladeUseSecondBladeStyle indexes blades from zero. A zero
// boundary disables the second group even when its flags are present.
constexpr bool SecondBladeStyleJK3( int blade, int firstSecondary ) {
	return firstSecondary > 0 && blade >= firstSecondary;
}

constexpr bool ManualBladeOffJK3( int blade, int firstSecondary, bool locked, bool locked2 ) {
	return !( SecondBladeStyleJK3( blade, firstSecondary ) ? locked2 : locked );
}
} // namespace jkx
