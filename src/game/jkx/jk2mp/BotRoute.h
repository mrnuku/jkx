#pragma once

class rvNavMesh;
class rvNavPath;

class jkxBotRoute {
public:
	static void Clear( );
	static void LoadPathData( const idMapFile &map );
	static bool PickRoamGoal( idPlayer *self, const rvNavMesh &mesh, float maxImpactDelta, idVec3 &goal,
							  rvNavPath &path );
};
