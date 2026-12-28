// Copyright (C) 2026 JKX
// Static MD3 v15 layout follows Raven qfiles.h. No upstream code is imported.
#ifndef __Q3_CONVERTER_MD3_H__
#define __Q3_CONVERTER_MD3_H__

#include "Q3Geometry.h"

namespace q3converter {

// Choose the static or animated export path before validating all surfaces.
// Zero denotes an invalid MD3 header.
int Md3DeclaredFrames( const unsigned char *bytes, int length );

// Import a one-frame model with one material per surface. Tags are validated
// for bounds and deliberately excluded from the native static geometry.
bool ReadStaticMd3( const unsigned char *bytes, int length, const bspSettings_t &limits, idList<surfaceMesh_t> &meshes,
					int *frameCount = NULL );

// Rebind shader records and optionally scale all frames, bounds and tag origins.
bool BindMd3Frames( idList<unsigned char> &bytes, const idList<const char *> &materials, float scale = 1.0f );

// Bake positive scale and a proper Raven row-basis rotation. Cancelled or
// malformed geometry is discarded rather than exposing a partial transform.
bool TransformStaticMd3( idList<surfaceMesh_t> &meshes, const float ( &scale )[ 3 ], const float ( &axis )[ 3 ][ 3 ],
						 const bspSettings_t &limits, uint64_t &work );

struct md3TagPose_t {
	float origin[ 3 ];
	float axis[ 3 ][ 3 ]; // Raven stores the three basis vectors as rows.
};

bool ReadMd3TagTrack( const unsigned char *bytes, int length, const char *name, bool tagOnly,
					  const bspSettings_t &limits, idList<md3TagPose_t> &poses );

} // namespace q3converter
#endif
