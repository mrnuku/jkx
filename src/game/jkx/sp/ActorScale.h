// Copyright (C) 2026 JKX
#pragma once

namespace jkx {
// ScaleModelAxis ignores zero. NPC_ParseParms also ignores negative
// percentages, and a later default (100) does not undo an earlier scale.
constexpr float ActorAxisSP( float factor ) {
	return factor > 0.0f ? factor : 1.0f;
}

constexpr float ActorPositionSP( float local, float factor ) {
	return local * ActorAxisSP( factor );
}

// idJointMat stores three rows, including the joint's translation in
// column four. Scale the corresponding model-space component of each.
constexpr void ScaleActorJointSP( const float *source, float *target, float x, float y, float z ) {
	const float factors[] = { ActorAxisSP( x ), ActorAxisSP( y ), ActorAxisSP( z ) };
	for ( int row = 0; row < 3; ++row ) {
		for ( int column = 0; column < 4; ++column ) {
			const int entry = row * 4 + column;
			target[ entry ] = source[ entry ] * factors[ row ];
		}
	}
}
} // namespace jkx
