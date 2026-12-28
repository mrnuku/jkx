// Copyright (C) 2026 JKX
#pragma once

namespace jkx {
enum class travelAction_t {
	Blocked,
	Disconnect,
	Menu,
	Hub,
	Map
};

// The Academy disconnect command precedes G_ChangeMap, including its
// player-state checks. OpenJK later added this shortcut to Outcast.
constexpr travelAction_t CampaignTravel( bool academy, bool disconnect, bool menu, bool allowed, int flags ) {
	if ( academy && disconnect ) {
		return travelAction_t::Disconnect;
	}
	if ( !allowed ) {
		return travelAction_t::Blocked;
	}
	if ( academy && menu ) {
		return travelAction_t::Menu;
	}
	return ( flags & 1 ) ? travelAction_t::Hub : travelAction_t::Map;
}

constexpr bool MissionStatusJK2( int flags ) {
	return !( flags & 2 );
}
}
