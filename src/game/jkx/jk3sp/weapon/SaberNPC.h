// Copyright (C) 2026 JKX
#pragma once

#include "../../weapon/SaberMoveData.h"

namespace jkx {
constexpr bool NPCMirrorOpeningJK3SP( saberMoveName_t move ) {
	return move == LS_S_L2R || move == LS_S_R2L || move == LS_S_T2B;
}
} // namespace jkx
