// Static MD3 v15 layout follows Raven qfiles.h. No upstream code is imported.
#ifndef __Q3_CONVERTER_MD3_H__
#define __Q3_CONVERTER_MD3_H__

#include "Q3Geometry.h"

namespace q3converter {

// Import a one-frame model with one material per surface. Tags are validated
// for bounds and deliberately excluded from the native static geometry.
bool ReadStaticMd3( const unsigned char *bytes, int length, const bspSettings_t &limits,
					idList<surfaceMesh_t> &meshes );

} // namespace q3converter
#endif
