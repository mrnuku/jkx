// Copyright (C) 2026 JKX
#pragma once

namespace jkx {
// Academy SP and both arena PM_Weapon paths scale the completed delay.
constexpr int RageFireTime( int delay, int rank, bool tired ) {
	return rank ? delay * 3 / 4 : tired ? delay * 3 / 2 : delay;
}

} // namespace jkx
