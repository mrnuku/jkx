#pragma once

namespace jkx {

constexpr int CrosshairIndex( bool academy, int selection ) {
	// Academy only registers crosshaira. Both Outcast games index from zero.
	return academy ? 0 : selection % 10;
}

constexpr float ForceHintBlend( float previous, bool active, int elapsed ) {
	if ( elapsed < 0 ) {
		return 0.0f;
	}
	const float value = previous + ( active ? elapsed / 300.0f : -elapsed / 500.0f );
	return value > 1.0f ? 1.0f : value < 0.0f ? 0.0f : value;
}

constexpr int ForceHintRank( bool door, int flags, int push, int pull ) {
	const int outward = door || ( flags & 1 ) ? push : 0;
	const int inward  = door || ( flags & 2 ) ? pull : 0;
	return outward > inward ? outward : inward;
}

constexpr const char *StatusIconJK3MP( bool tricked, bool connection, bool voice, bool chat ) {
	if ( tricked ) {
		return nullptr;
	}
	if ( connection ) {
		return "jk3/classic/net";
	}
	if ( voice ) {
		return "jk3/classic/vchat_icon";
	}
	return chat ? "jk3/classic/chat_icon" : nullptr;
}

constexpr bool FriendIconMP( bool spectator, bool sameTeam, bool powerDuel, bool doubleRole, bool sameRole ) {
	return powerDuel ? ( spectator ? doubleRole : sameRole ) : spectator || sameTeam;
}
} // namespace jkx
