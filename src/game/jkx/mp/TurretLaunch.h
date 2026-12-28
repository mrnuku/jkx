// Copyright (C) 2026 JKX
#pragma once

class idEntity;
class idProjectile;
class idVec3;

namespace jkx {
struct turretLaunchMP_t {
	bool snapOrigin;
	int	 fuse;
	int	 bounces;
};

constexpr turretLaunchMP_t TurretLaunchMP( bool portable, bool turbo ) {
	// Only the PAS and turbo go through CreateMissile. Ordinary G2 and
	// Hoth turrets build their bolts directly and keep the muzzle origin.
	return { portable || turbo, turbo ? 5 : 10, portable || turbo ? 8 : 0 };
}

void LaunchTurretMP( idProjectile &shot, idEntity &owner, idEntity *mount, idVec3 start, const idVec3 &direction,
					 bool turbo, float power );
} // namespace jkx
