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

// PM_Footsteps keeps both idle timers at 100ms while suspended.
// Wampa_DropVictim extends the two body timers and weaponTime together.
constexpr int WampaHoldEndJK3SP( int now, int poseEnd, bool idle, bool release ) {
	return release ? poseEnd + 500 : idle && poseEnd < now + 100 ? now + 100 : poseEnd;
}

constexpr bool MonsterJointValidJK3( int joint, bool multiplayer ) {
	return joint >= 0 && ( !multiplayer || joint < 512 );
}

constexpr bool MonsterReleaseClearJK3( float fraction, bool solid ) {
	return !solid && fraction >= 1.0f;
}
}
