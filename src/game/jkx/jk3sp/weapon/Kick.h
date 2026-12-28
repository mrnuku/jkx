// Copyright (C) 2026 JKX
#pragma once
#include "Special.h"

namespace jkx {
saberMoveName_t AutoKickJK3SP( idActor &actor, idEntity *enemy, float yaw, bool multiAllowed, const usercmd_t *cmd );
bool FlippingJK3SP( const char *clip );
bool InvertedPoseJK3SP( const char *clip );
saberMoveName_t SelectKickJK3SP( idPlayer &actor, idActor *enemy );
}
