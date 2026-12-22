#pragma once

class idActor;
class idAI;
class idEntity;
class idVec3;

namespace jkx {
struct alertEvent_t;
void RegisterDangerSenseJK3( const idActor &actor, const alertEvent_t &event );
bool HasRouteDangerJK3( const idAI &actor );
void UpdateCampaignRoutes( );
bool ClearRouteStep( const idAI &actor, const idVec3 &start, const idVec3 &end, bool testBest );
bool WaypointRouteJK3SP( const idAI &actor, const idVec3 &origin, const idVec3 &goal, idVec3 &next, int *currentNode,
						 int *nextNode, int *cost );
bool WaypointRoute( const idAI &actor, const idVec3 &origin, const idVec3 &goal, idVec3 &next, int *currentNode = NULL,
					int *nextNode = NULL, int *cost = NULL );
void ClearWaypointsJK3( );
idEntity *TeleportNodeJK3( const char *name, int index, idVec3 &point );
void ClearArenaWaypoints( );
void InitArenaWaypoints( int instance );
void CheckArenaPaths( );
void FindCombatPointWaypoints( int instance );
}

namespace jk2 {
void InitWaypoints( );
void ClearWaypoints( );
int NearestWaypoint( idActor &actor, int previous, int target = -1 );
bool WaypointPosition( int node, idVec3 &feet );
int FleeWaypointEdge( int node, const idVec3 &feet, const idVec3 &danger );
constexpr int InfiniteWaypointCost = 16777216;
int WaypointPathCost( int start, int end );
int RandomWaypointEdge( int node );
}
