// Copyright (C) 2026 JKX
#pragma once

class idActor;
class idPlayer;
class idVec3;
class idMat3;

namespace jkx {
bool MonsterJointJK3( idActor &holder, const char *joint, idVec3 &origin, idMat3 &axis );
const idActor *CapturingMonsterJK3( const idActor &victim );
bool CapturedJK3( const idActor &victim );
void MonsterPoseJK3( idActor &victim, const char *clip );
void ClearCaptureJK3( idActor &victim );
void ForgetCaptureJK3( idActor &victim );
bool FollowRancorJK3MP( idPlayer &player );
} // namespace jkx
