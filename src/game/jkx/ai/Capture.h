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

enum class monsterDrop_t {
	Fall,
	Hide,
	Remove
};

constexpr monsterDrop_t RancorDropJK3( bool multiplayer, bool player, bool mouth, bool dead ) {
	if ( !dead ) {
		return monsterDrop_t::Fall;
	}
	if ( multiplayer ) {
		return mouth ? monsterDrop_t::Hide : monsterDrop_t::Fall;
	}
	return player ? monsterDrop_t::Hide : mouth ? monsterDrop_t::Remove : monsterDrop_t::Fall;
}

constexpr int RancorDelayMaxJK3SP( int skill ) {
	return 4000 + ( 2 - skill ) * 2000;
}

constexpr bool RancorReplicaJK3MP( bool sameInstance, bool stale, bool hidden, bool alive, int joint, int hand,
								   int jaw ) {
	return sameInstance && !stale && !hidden && alive && joint >= 0 && ( joint == hand || joint == jaw );
}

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

constexpr bool WampaReleasePoseJK3( bool multiplayer, bool dropping, int health ) {
	// The campaign also releases a corpse after sniffing it. Destruction
	// cleanup should not start a new pose on a discarded body.
	return health > 0 || ( !multiplayer && dropping );
}
}
