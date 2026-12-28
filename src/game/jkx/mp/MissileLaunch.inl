// Copyright (C) 2026 JKX
#pragma once

namespace jkx {
// CreateMissile snaps after scaling. Retain the unit direction for the
// native orientation and leave spread draws with the authoritative shot.
inline idVec3 MissileVelocityMP( const idVec3 &direction, float speed ) {
	idVec3 velocity = direction * speed;
	velocity.SnapInt( );
	return velocity;
}
} // namespace jkx
