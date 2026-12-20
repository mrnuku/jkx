#pragma once

class idActor;
class idVec3;

namespace jkx {
void ClearWaypointsJK3( );
void ClearArenaWaypoints( );
void InitArenaWaypoints( int instance );
void CheckArenaPaths( );
void FindCombatPointWaypoints( int instance );
}

namespace jk2 {
void ClearWaypoints( );
int NearestWaypoint( idActor &actor, int previous, int target = -1 );
bool WaypointPosition( int node, idVec3 &feet );
int FleeWaypointEdge( int node, const idVec3 &feet, const idVec3 &danger );
constexpr int InfiniteWaypointCost = 16777216;
int WaypointPathCost( int start, int end );
int RandomWaypointEdge( int node );
}
