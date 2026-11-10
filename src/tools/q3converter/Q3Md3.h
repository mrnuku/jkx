// Static MD3 v15 layout follows Raven qfiles.h. No upstream code is imported.
#ifndef __Q3_CONVERTER_MD3_H__
#define __Q3_CONVERTER_MD3_H__

#include "Q3Geometry.h"

namespace q3converter {

// Import a one-frame model with one material per surface. Tags are validated
// for bounds and deliberately excluded from the native static geometry.
bool ReadStaticMd3( const unsigned char *bytes, int length, const bspSettings_t &limits,
					idList<surfaceMesh_t> &meshes );

struct md3TagPose_t {
	float origin[ 3 ];
	float axis[ 3 ][ 3 ]; // Raven stores the three basis vectors as rows.
};

bool ReadMd3TagTrack( const unsigned char *bytes, int length, const char *name, bool tagOnly,
					  const bspSettings_t &limits, idList<md3TagPose_t> &poses );

} // namespace q3converter
#endif
