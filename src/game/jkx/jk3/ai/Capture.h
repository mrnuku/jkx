// Copyright (C) 2026 JKX
#pragma once

namespace jkx {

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
