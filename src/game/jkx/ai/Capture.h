#pragma once

class idActor;
class idVec3;
class idMat3;

namespace jkx {
bool MonsterJointJK3( idActor &holder, const char *joint, idVec3 &origin, idMat3 &axis );
const idActor *CapturingMonsterJK3( const idActor &victim );
bool CapturedJK3( const idActor &victim );
void MonsterPoseJK3( idActor &victim, const char *clip );
void ClearCaptureJK3( idActor &victim );

constexpr bool MonsterJointValidJK3( int joint, bool multiplayer ) {
	return joint >= 0 && ( !multiplayer || joint < 512 );
}

constexpr bool MonsterReleaseClearJK3( float fraction, bool solid ) {
	return !solid && fraction >= 1.0f;
}
}
