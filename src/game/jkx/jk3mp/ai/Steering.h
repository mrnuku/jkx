// Copyright (C) 2026 JKX
#pragma once

namespace jkx {
// G_FindDoorTrigger may find no owner. Only a present, inactive trigger vetoes passage.
constexpr bool DoorTriggerAllowsJK3MP( bool present, bool enabled, int locks ) {
	return !present || ( enabled && locks <= 0 );
}

constexpr float FlightProjectionJK3MP( float along, float lengthSquared ) {
	return along <= 0 || lengthSquared <= 0 ? 0 : along >= lengthSquared ? 1 : along / lengthSquared;
}

constexpr float FlightArcJK3MP( float arc, float right, int attempt ) {
	const float first = right < 0 ? -arc : arc;
	return ( attempt >= 2 ? -first : first ) * ( attempt & 1 ? .5f : 1.f );
}

constexpr bool FlightCrossingJK3MP( float dot ) {
	return dot > -.35f && dot < .35f;
}

// ClientThink_real restores run speed after limiting the walk command.
// The R5 is in NPC_GetRunSpeed's droid exception list, unlike the beasts.
constexpr float NPCSpeedJK3MP( bool beast, bool walking, int run, int walk ) {
	const int speed = beast ? int( run * 1.3f ) : run;
	return walking ? speed * ( ( walk > 64 ? 64 : walk ) / 127.0f ) : float( speed );
}

constexpr bool AdvanceCreatureJK3MP( bool rancor, float width, float distanceSq ) {
	const float reach = width + ( rancor ? 128.0f : 48.0f );
	return distanceSq > reach * reach;
}

}
