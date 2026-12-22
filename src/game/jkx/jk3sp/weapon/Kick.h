#pragma once
#include "Special.h"

namespace jkx {
bool FlippingJK3SP( const char *clip );
bool InvertedPoseJK3SP( const char *clip );
saberMoveName_t SelectKickJK3SP( idPlayer &actor, idActor *enemy );
}
