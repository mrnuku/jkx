// Copyright (C) 2026 JKX
#pragma once
#include "../weapon/BoltProjectile.h"

class jkxBoltPrediction {
public:
	~jkxBoltPrediction( );
	void Clear( );
	void Start( idPlayer &player, const idDict &projectile, const idVec3 &muzzle, const idMat3 &aim, int count,
				int power );
	void Update( idPlayer &player );
	void Confirm( const char *profile, int launchTime, const idVec3 &direction );

private:
	struct shot_t {
		bool							  awaitingSnapshot = false;
		jkxBoltProjectile::presentation_t visual;
		idVec3							  direction;
		bool							  pending = false;
	};

	shot_t shots[ 5 ];
	idStr  profile;
	idStr  materialProfile;
	idVec3 start;
	float  radius	 = 0;
	float  speed	 = 0;
	int	   charge	 = 0;
	int	   startTime = -1;
};
