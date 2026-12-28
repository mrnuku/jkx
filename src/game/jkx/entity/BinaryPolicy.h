// Copyright (C) 2026 JKX
#pragma once

namespace jkx {

// Use_BinaryMover_Go arms the return on a second use even for a toggle.
// JK2MP alone reads delay at the upper endpoint and uses it as milliseconds.
constexpr int BinaryReturnTime( bool outcastMP, bool toggle, int wait, int delay, bool reached ) {
	if ( outcastMP ) {
		return reached && delay ? delay : wait;
	}
	if ( wait < 0 ) {
		return -1;
	}
	return toggle ? ( reached ? -1 : 100 ) : wait;
}

constexpr bool SpectatorDoorContact( int contactId, int triggerId, bool opening, bool open ) {
	return contactId == triggerId && !opening && !open;
}

constexpr bool DoorTouchAllowed( bool locked, bool academyMP, int permittedTeam, int actorTeam, bool vehicle,
								 bool vehOpen ) {
	// Academy checks both the vehicle body and its driver before team access.
	if ( academyMP && vehicle && !vehOpen ) {
		return false;
	}
	return !locked || ( academyMP && permittedTeam != 0 && permittedTeam == actorTeam );
}

constexpr bool DoorSpawnTrigger( bool locked, bool named, bool shootable, bool manual ) {
	return locked || !( named || shootable || manual );
}

constexpr float SpectatorDoorExit( float position, float minimum, float maximum ) {
	return position > ( minimum + maximum ) * 0.5f ? minimum - 10.0f : maximum + 10.0f;
}

constexpr int BinaryReverseTime( int now, int duration, int elapsed ) {
	return now - ( duration - ( elapsed > duration ? duration : elapsed ) );
}

}
