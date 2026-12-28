// Copyright (C) 2026 JKX
#pragma once

class rvNavMesh;
class rvNavPath;

class jkxBotRoute {
public:
	static void Clear( );
	static void Reset( int slot );
	static void ClearDestinationDelay( int slot );
	static void ApplyTraversal( int slot, usercmd_t &cmd, bool saberJump = false );
	static void FinishCommand( int slot, usercmd_t &cmd );
	static bool HasTrail( );
	static bool BotFallbackNavigation( idPlayer *self, bool visibleEnemy, idAngles &angles, usercmd_t &cmd );
	static bool IsCamping( int slot );
	static bool UpdateCamp( idPlayer *self, const idDict &profile, bool visible, float skill, idAngles &angles,
							usercmd_t &cmd );
	static bool EscapeHazard( idPlayer *self, float skill );
	static bool CampTimerActive( int slot );
	static void ShiftRoleTime( int slot, int deltaMsec );
	static bool FollowLeaderMP( idPlayer *self, idPlayer *leader );
	static bool JMTakesPriority( idPlayer *self, idVec3 &goal, bool &direct );
	static void CommanderBotCTFAI( idPlayer *leader );
	static bool CTFFlagMovement( idPlayer *self, idVec3 &goal );
	static bool CTFTakesPriority( idPlayer *self );
	static bool ObjectiveTakesPriorityMP( idPlayer *self );
	static bool UpdateDestination( idPlayer *self, bool pursuingEnemy );
	static void LoadPathData( const idMapFile &map );
	static bool RetreatGoal( idPlayer *self, const idVec3 &enemy, idVec3 &goal );
	static bool IsRouteLift( const idEntity &mover );
	static bool PickRoamGoal( idPlayer *self, const rvNavMesh &mesh, float maxImpactDelta, idVec3 &goal,
							  rvNavPath &path );
};
