// Copyright (C) 2026 JKX
#pragma once

class idActor;
class idAI;
class idEntity;
class idVec3;

namespace jkx {
struct alertEvent_t;
bool InSameRegionJK3( const idAI &actor, const idVec3 &target );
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

// NPC_BSSearch drops the vertical component for *any* lower point.
// NPC_BSWander uses the literal squared distance 64, not a 64-unit radius.
constexpr bool ReachedSearchGoal( bool search, float horizontalSquared, float height ) {
	return horizontalSquared + ( search && height < 24.0f ? 0.0f : height * height ) < ( search ? 1024.0f : 64.0f );
}

int SearchTargetNodeJK3MP( const idAI &actor, const idVec3 &feet );
int SearchNodeJK3MP( const idAI &actor );
bool FlightHopJK3MP( const idAI &actor, const idEntity &target, idVec3 &start, idVec3 &hop );
struct arenaRoute_t;
bool UnlockedDoorJK3MP( idEntity *obstacle );
void FailRouteEdgeJK3MP( idAI &actor, const idEntity *goal, int from, int to );
void RememberRouteJK3MP( const idAI &actor, const arenaRoute_t &route );
enum class routeResult_t {
	NoGraph,
	Blocked,
	Step
};
routeResult_t FollowRouteJK3MP( const idAI &actor, const idVec3 &goal, const idEntity *target, arenaRoute_t &route,
								idVec3 &next );
bool SearchPositionJK3MP( const idAI &actor, int index, idVec3 &feet );
int FleeNeighborJK3MP( const idAI &actor, const idVec3 &danger );
int CombatRouteCostJK3MP( const idAI &actor, int start, int end );
int SearchNeighborJK3MP( const idAI &actor, int index );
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
