#ifndef __Q3_CONVERTER_SKELETAL_H__
#define __Q3_CONVERTER_SKELETAL_H__

#include "Q3Bsp.h"

namespace q3converter {

// GLM/GLA layout and compressed pose references are recorded in the JKX
// skeletal conversion provenance. This view borrows the caller's bytes.
struct glaBone_t {
	char  name[ 64 ];
	int	  parent;
	float bind[ 3 ][ 4 ];
	float inverseBind[ 3 ][ 4 ];
};

struct glaPose_t {
	float rotation[ 4 ]; // W, X, Y, Z
	float translation[ 3 ];
};

class glaView_t {
public:
	static const int MAX_BONES = 256;
	bool Open( const unsigned char *data, int length, const bspSettings_t &limits = bspSettings_t( ) );
	int BoneCount( ) const;
	int FrameCount( ) const;
	bool ReadBone( int bone, glaBone_t &out ) const;
	bool ReadLocalPose( int frame, int bone, glaPose_t &out ) const;

private:
	bool ReadPose( int frame, int bone, glaPose_t &out ) const;
	const unsigned char *bytes		 = NULL;
	int					 bones		 = 0;
	int					 frames		 = 0;
	uint32_t			 frameOffset = 0;
	uint32_t			 poolOffset	 = 0;
	uint32_t			 poolCount	 = 0;
	uint32_t			 boneOffsets[ MAX_BONES ];
};

} // namespace q3converter

#endif
