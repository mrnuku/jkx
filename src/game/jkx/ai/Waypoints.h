#pragma once

class idActor;
class idVec3;

namespace jk2 {
void ClearWaypoints( );
int NearestWaypoint( idActor &actor, int previous );
bool WaypointPosition( int node, idVec3 &feet );
int RandomWaypointEdge( int node );
}
