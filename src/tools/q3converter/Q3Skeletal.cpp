#include "Q3Skeletal.h"
#include <cmath>

namespace q3converter {
namespace {

const uint32_t GLA_HEADER = 100;
const uint32_t GLA_BONE	  = 172;
const uint32_t GLA_POSE	  = 14;

uint32_t ReadSkeletalU32( const unsigned char *data ) {
	return uint32_t( data[ 0 ] ) | uint32_t( data[ 1 ] ) << 8 | uint32_t( data[ 2 ] ) << 16 |
		   uint32_t( data[ 3 ] ) << 24;
}

float ReadSkeletalFloat( const unsigned char *data ) {
	const uint32_t bits = ReadSkeletalU32( data );
	float		   value;
	memcpy( &value, &bits, sizeof( value ) );
	return value;
}

bool SameBoneName( const char *first, const char *second ) {
	while ( *first != '\0' && *second != '\0' ) {
		const char a = *first >= 'A' && *first <= 'Z' ? *first + ( 'a' - 'A' ) : *first;
		const char b = *second >= 'A' && *second <= 'Z' ? *second + ( 'a' - 'A' ) : *second;
		if ( a != b ) {
			return false;
		}
		++first;
		++second;
	}
	return *first == *second;
}

bool ReadGLABone( const unsigned char *record, glaBone_t &out ) {
	const char *name = reinterpret_cast<const char *>( record );
	const char *end	 = static_cast<const char *>( memchr( name, 0, sizeof( out.name ) ) );
	if ( end == NULL || end == name ) {
		return false;
	}
	for ( const char *at = name; at != end; ++at ) {
		if ( static_cast<unsigned char>( *at ) < 32 || *at == '"' || *at == '\\' ) {
			return false;
		}
	}
	out = glaBone_t( );
	memcpy( out.name, name, end - name );
	out.parent = int32_t( ReadSkeletalU32( record + 68 ) );
	for ( int row = 0; row < 3; ++row ) {
		for ( int col = 0; col < 4; ++col ) {
			const int offset			  = ( row * 4 + col ) * 4;
			out.bind[ row ][ col ]		  = ReadSkeletalFloat( record + 72 + offset );
			out.inverseBind[ row ][ col ] = ReadSkeletalFloat( record + 120 + offset );
			if ( !std::isfinite( out.bind[ row ][ col ] ) || !std::isfinite( out.inverseBind[ row ][ col ] ) ) {
				return false;
			}
		}
	}
	return true;
}

} // namespace

bool glaView_t::Open( const unsigned char *data, int length, const bspSettings_t &limits ) {
	bytes = NULL;
	if ( data == NULL || length < int( GLA_HEADER ) || ReadSkeletalU32( data ) != 0x41474c32 ||
		 ReadSkeletalU32( data + 4 ) != 6 || ReadSkeletalU32( data + 96 ) != uint32_t( length ) ||
		 !std::isfinite( ReadSkeletalFloat( data + 72 ) ) ) {
		return false;
	}
	const uint32_t frameCount  = ReadSkeletalU32( data + 76 );
	const uint32_t boneCount   = ReadSkeletalU32( data + 84 );
	const uint32_t skeleton	   = ReadSkeletalU32( data + 92 );
	frameOffset				   = ReadSkeletalU32( data + 80 );
	poolOffset				   = ReadSkeletalU32( data + 88 );
	const uint64_t sampleCount = uint64_t( frameCount ) * boneCount;
	if ( frameCount == 0 || frameCount > 100000 || boneCount == 0 || boneCount > MAX_BONES ||
		 skeleton < GLA_HEADER + boneCount * 4 || frameOffset < skeleton || poolOffset < frameOffset ||
		 poolOffset > uint32_t( length ) || sampleCount * 3 > poolOffset - frameOffset ||
		 uint32_t( length ) - poolOffset < GLA_POSE || ( uint32_t( length ) - poolOffset ) % GLA_POSE != 0 ||
		 uint64_t( length ) + sizeof( *this ) + MAX_BONES * ( sizeof( int ) + sizeof( uint32_t ) + sizeof( bool ) ) >
			 limits.memoryLimit ||
		 sampleCount + uint64_t( boneCount ) * boneCount * 3 > limits.maximumReferences ) {
		return false;
	}

	int		 parents[ MAX_BONES ];
	uint32_t ends[ MAX_BONES ];
	int		 roots = 0;
	for ( uint32_t bone = 0; bone < boneCount; ++bone ) {
		if ( limits.cancelled != NULL && limits.cancelled( limits.context ) ) {
			return false;
		}
		const uint64_t start = GLA_HEADER + uint64_t( ReadSkeletalU32( data + GLA_HEADER + bone * 4 ) );
		if ( start < skeleton || start > frameOffset || frameOffset - start < GLA_BONE ) {
			return false;
		}
		const unsigned char *record	  = data + start;
		const uint32_t		 children = ReadSkeletalU32( record + 168 );
		const uint64_t		 end	  = start + GLA_BONE + uint64_t( children ) * 4;
		glaBone_t			 entry;
		if ( children >= boneCount || end > frameOffset || !ReadGLABone( record, entry ) || entry.parent < -1 ||
			 entry.parent >= int( boneCount ) || entry.parent == int( bone ) ) {
			return false;
		}
		for ( uint32_t prior = 0; prior < bone; ++prior ) {
			const char *priorName = reinterpret_cast<const char *>( data + boneOffsets[ prior ] );
			if ( ( start < ends[ prior ] && end > boneOffsets[ prior ] ) || SameBoneName( priorName, entry.name ) ) {
				return false;
			}
		}
		boneOffsets[ bone ] = uint32_t( start );
		ends[ bone ]		= uint32_t( end );
		parents[ bone ]		= entry.parent;
		roots += entry.parent == -1 ? 1 : 0;
	}
	if ( roots != 1 ) {
		return false;
	}
	for ( uint32_t bone = 0; bone < boneCount; ++bone ) {
		const unsigned char *record			   = data + boneOffsets[ bone ];
		const uint32_t		 count			   = ReadSkeletalU32( record + 168 );
		bool				 seen[ MAX_BONES ] = { };
		for ( uint32_t i = 0; i < count; ++i ) {
			const uint32_t child = ReadSkeletalU32( record + GLA_BONE + i * 4 );
			if ( child >= boneCount || seen[ child ] || parents[ child ] != int( bone ) ) {
				return false;
			}
			seen[ child ] = true;
		}
		for ( uint32_t child = 0; child < boneCount; ++child ) {
			if ( ( parents[ child ] == int( bone ) ) != seen[ child ] ) {
				return false;
			}
		}
		int depth = 0;
		for ( int parent = parents[ bone ]; parent != -1; parent = parents[ parent ] ) {
			if ( ++depth >= int( boneCount ) || depth > limits.maximumDepth ) {
				return false;
			}
		}
	}

	bytes	  = data;
	bones	  = int( boneCount );
	frames	  = int( frameCount );
	poolCount = ( uint32_t( length ) - poolOffset ) / GLA_POSE;
	for ( int frame = 0; frame < frames; ++frame ) {
		if ( limits.cancelled != NULL && limits.cancelled( limits.context ) ) {
			bytes = NULL;
			return false;
		}
		for ( int bone = 0; bone < bones; ++bone ) {
			glaPose_t pose;
			if ( !ReadPose( frame, bone, pose ) ) {
				bytes = NULL;
				return false;
			}
		}
	}
	return true;
}

int glaView_t::BoneCount( ) const {
	return bytes != NULL ? bones : 0;
}

int glaView_t::FrameCount( ) const {
	return bytes != NULL ? frames : 0;
}

bool glaView_t::ReadBone( int bone, glaBone_t &out ) const {
	return bone >= 0 && bone < BoneCount( ) && ReadGLABone( bytes + boneOffsets[ bone ], out );
}

bool glaView_t::ReadLocalPose( int frame, int bone, glaPose_t &out ) const {
	return frame >= 0 && frame < FrameCount( ) && bone >= 0 && bone < BoneCount( ) && ReadPose( frame, bone, out );
}

bool glaView_t::ReadPose( int frame, int bone, glaPose_t &out ) const {
	const unsigned char *index = bytes + frameOffset + ( size_t( frame ) * bones + bone ) * 3;
	const uint32_t		 entry = uint32_t( index[ 0 ] ) | uint32_t( index[ 1 ] ) << 8 | uint32_t( index[ 2 ] ) << 16;
	if ( entry >= poolCount ) {
		return false;
	}
	const unsigned char *record = bytes + poolOffset + entry * GLA_POSE;
	float				 norm	= 0.0f;
	for ( int i = 0; i < 7; ++i ) {
		const uint32_t word = uint32_t( record[ i * 2 ] ) | uint32_t( record[ i * 2 + 1 ] ) << 8;
		if ( i < 4 ) {
			out.rotation[ i ] = float( word ) / 16383.0f - 2.0f;
			norm += out.rotation[ i ] * out.rotation[ i ];
		} else {
			out.translation[ i - 4 ] = float( word ) / 64.0f - 512.0f;
		}
	}
	return std::fabs( norm - 1.0f ) < 0.02f;
}

namespace {

const uint32_t GLM_HEADER	 = 164;
const uint32_t GLM_HIERARCHY = 144;
const uint32_t GLM_SURFACE	 = 40;

bool GLMString( const unsigned char *data, bool allowEmpty ) {
	for ( int i = 0; i < 64; ++i ) {
		if ( data[ i ] == 0 ) {
			return allowEmpty || i != 0;
		}
		if ( data[ i ] < 32 || data[ i ] == '"' || data[ i ] == '\\' ) {
			return false;
		}
	}
	return false;
}

bool GLMArray( uint32_t offset, uint64_t bytes, uint32_t end ) {
	return offset >= GLM_SURFACE && offset <= end && bytes <= end - offset;
}

bool DecodeGLMVertex( const unsigned char *surface, uint32_t index, glmVertex_t &out ) {
	const uint32_t		 count	  = ReadSkeletalU32( surface + 12 );
	const unsigned char *vertices = surface + ReadSkeletalU32( surface + 16 );
	const unsigned char *vertex	  = vertices + index * 32;
	const unsigned char *uv		  = vertices + count * 32 + index * 8;
	for ( int i = 0; i < 3; ++i ) {
		out.normal[ i ]	  = ReadSkeletalFloat( vertex + i * 4 );
		out.position[ i ] = ReadSkeletalFloat( vertex + 12 + i * 4 );
		if ( !std::isfinite( out.normal[ i ] ) || !std::isfinite( out.position[ i ] ) ) {
			return false;
		}
	}
	out.uv[ 0 ]			  = ReadSkeletalFloat( uv );
	out.uv[ 1 ]			  = ReadSkeletalFloat( uv + 4 );
	const uint32_t packed = ReadSkeletalU32( vertex + 24 );
	if ( !std::isfinite( out.uv[ 0 ] ) || !std::isfinite( out.uv[ 1 ] ) || ( packed & 0x30000000u ) != 0 ) {
		return false;
	}
	out.weightCount						= int( packed >> 30 ) + 1;
	const unsigned char *references		= surface + ReadSkeletalU32( surface + 32 );
	const uint32_t		 referenceCount = ReadSkeletalU32( surface + 28 );
	uint32_t			 remaining		= 1023;
	for ( int i = 0; i < out.weightCount; ++i ) {
		const uint32_t slot	  = ( packed >> ( i * 5 ) ) & 31u;
		const uint32_t weight = i + 1 == out.weightCount
									? remaining
									: uint32_t( vertex[ 28 + i ] ) | ( ( packed >> ( 12 + i * 2 ) ) & 0x300u );
		if ( slot >= referenceCount || weight > remaining ) {
			return false;
		}
		out.bones[ i ]	 = int( ReadSkeletalU32( references + slot * 4 ) );
		out.weights[ i ] = float( weight ) / 1023.0f;
		remaining -= weight;
	}
	return true;
}

bool ValidateGLMSurface( const unsigned char *surface, uint32_t size, uint32_t bones, uint64_t &work ) {
	const uint32_t vertices		   = ReadSkeletalU32( surface + 12 );
	const uint32_t vertexOffset	   = ReadSkeletalU32( surface + 16 );
	const uint32_t triangles	   = ReadSkeletalU32( surface + 20 );
	const uint32_t triangleOffset  = ReadSkeletalU32( surface + 24 );
	const uint32_t references	   = ReadSkeletalU32( surface + 28 );
	const uint32_t referenceOffset = ReadSkeletalU32( surface + 32 );
	const uint64_t charge		   = uint64_t( vertices ) * 4 + uint64_t( triangles ) * 3 + references + 1;
	if ( vertices > 1000000 || triangles > 2000000 || references > 32 || charge > work ||
		 !GLMArray( vertexOffset, uint64_t( vertices ) * 40, size ) ||
		 !GLMArray( triangleOffset, uint64_t( triangles ) * 12, size ) ||
		 !GLMArray( referenceOffset, uint64_t( references ) * 4, size ) ) {
		return false;
	}
	work -= charge;
	for ( uint32_t i = 0; i < references; ++i ) {
		if ( ReadSkeletalU32( surface + referenceOffset + i * 4 ) >= bones ) {
			return false;
		}
	}
	for ( uint32_t i = 0; i < triangles * 3; ++i ) {
		if ( ReadSkeletalU32( surface + triangleOffset + i * 4 ) >= vertices ) {
			return false;
		}
	}
	for ( uint32_t i = 0; i < vertices; ++i ) {
		glmVertex_t vertex;
		if ( !DecodeGLMVertex( surface, i, vertex ) ) {
			return false;
		}
	}
	return true;
}

} // namespace

bool glmView_t::Open( const unsigned char *data, int length, const glaView_t &skeleton, const bspSettings_t &limits ) {
	bytes = NULL;
	if ( data == NULL || length < int( GLM_HEADER ) || ReadSkeletalU32( data ) != 0x4d474c32 ||
		 ReadSkeletalU32( data + 4 ) != 6 || ReadSkeletalU32( data + 160 ) != uint32_t( length ) ||
		 !GLMString( data + 72, false ) || skeleton.BoneCount( ) == 0 ||
		 uint64_t( length ) + sizeof( *this ) + MAX_SURFACES * sizeof( uint32_t ) * 3 > limits.memoryLimit ) {
		return false;
	}
	const uint32_t bones		 = ReadSkeletalU32( data + 140 );
	const uint32_t lodCount		 = ReadSkeletalU32( data + 144 );
	const uint32_t lodOffset	 = ReadSkeletalU32( data + 148 );
	const uint32_t count		 = ReadSkeletalU32( data + 152 );
	const uint32_t hierarchy	 = ReadSkeletalU32( data + 156 );
	const uint64_t structureWork = uint64_t( count ) * count * ( lodCount + 3ull );
	if ( bones != uint32_t( skeleton.BoneCount( ) ) || count == 0 || count > MAX_SURFACES || lodCount == 0 ||
		 lodCount > 16 || hierarchy < GLM_HEADER + count * 4 || lodOffset < hierarchy ||
		 lodOffset >= uint32_t( length ) || structureWork > limits.maximumReferences ) {
		return false;
	}
	uint64_t work = limits.maximumReferences - structureWork;
	uint32_t starts[ MAX_SURFACES ];
	uint32_t ends[ MAX_SURFACES ];
	for ( uint32_t i = 0; i < count; ++i ) {
		const uint64_t start = GLM_HEADER + uint64_t( ReadSkeletalU32( data + GLM_HEADER + i * 4 ) );
		if ( start < hierarchy || start > lodOffset || lodOffset - start < GLM_HIERARCHY ) {
			return false;
		}
		const unsigned char *record	  = data + start;
		const uint32_t		 children = ReadSkeletalU32( record + 140 );
		const uint64_t		 end	  = start + GLM_HIERARCHY + uint64_t( children ) * 4;
		const int			 parent	  = int32_t( ReadSkeletalU32( record + 136 ) );
		if ( children >= count || end > lodOffset || parent < -1 || parent >= int( count ) ||
			 !GLMString( record, false ) || !GLMString( record + 68, true ) ||
			 ( ReadSkeletalU32( record + 64 ) & ~3u ) != 0 ) {
			return false;
		}
		for ( uint32_t prior = 0; prior < i; ++prior ) {
			if ( ( start < ends[ prior ] && end > hierarchyOffsets[ prior ] ) ||
				 SameBoneName( reinterpret_cast<const char *>( record ),
							   reinterpret_cast<const char *>( data + hierarchyOffsets[ prior ] ) ) ) {
				return false;
			}
		}
		hierarchyOffsets[ i ] = uint32_t( start );
		ends[ i ]			  = uint32_t( end );
	}
	for ( uint32_t i = 0; i < count; ++i ) {
		const unsigned char *record				  = data + hierarchyOffsets[ i ];
		const uint32_t		 children			  = ReadSkeletalU32( record + 140 );
		bool				 seen[ MAX_SURFACES ] = { };
		for ( uint32_t c = 0; c < children; ++c ) {
			const uint32_t child = ReadSkeletalU32( record + GLM_HIERARCHY + c * 4 );
			if ( child >= count || seen[ child ] || ReadSkeletalU32( data + hierarchyOffsets[ child ] + 136 ) != i ) {
				return false;
			}
			seen[ child ] = true;
		}
		for ( uint32_t child = 0; child < count; ++child ) {
			if ( ( ReadSkeletalU32( data + hierarchyOffsets[ child ] + 136 ) == i ) != seen[ child ] ) {
				return false;
			}
		}
		int depth = 0;
		for ( int parent = int32_t( ReadSkeletalU32( record + 136 ) ); parent >= 0;
			  parent	 = int32_t( ReadSkeletalU32( data + hierarchyOffsets[ parent ] + 136 ) ) ) {
			if ( ++depth >= int( count ) || depth > limits.maximumDepth ) {
				return false;
			}
		}
	}

	uint32_t lod = lodOffset;
	for ( uint32_t level = 0; level < lodCount; ++level ) {
		if ( limits.cancelled != NULL && limits.cancelled( limits.context ) ) {
			return false;
		}
		const uint32_t directory = 4 + count * 4;
		if ( uint32_t( length ) - lod < directory ) {
			return false;
		}
		const uint32_t extent = ReadSkeletalU32( data + lod );
		if ( extent < directory || extent > uint32_t( length ) - lod ) {
			return false;
		}
		bool seen[ MAX_SURFACES ] = { };
		for ( uint32_t i = 0; i < count; ++i ) {
			if ( limits.cancelled != NULL && limits.cancelled( limits.context ) ) {
				return false;
			}
			const uint64_t start = uint64_t( lod ) + 4 + ReadSkeletalU32( data + lod + 4 + i * 4 );
			if ( start < lod + directory || start > lod + extent || lod + extent - start < GLM_SURFACE ) {
				return false;
			}
			const unsigned char *surface = data + start;
			const uint32_t		 index	 = ReadSkeletalU32( surface + 4 );
			const uint32_t		 size	 = ReadSkeletalU32( surface + 36 );
			if ( index >= count || seen[ index ] || size < GLM_SURFACE || size > lod + extent - start ||
				 int32_t( ReadSkeletalU32( surface + 8 ) ) != -int64_t( start ) ) {
				return false;
			}
			for ( uint32_t prior = 0; prior < i; ++prior ) {
				if ( start < ends[ prior ] && start + size > starts[ prior ] ) {
					return false;
				}
			}
			if ( !ValidateGLMSurface( surface, size, bones, work ) ) {
				return false;
			}
			starts[ i ]	  = uint32_t( start );
			ends[ i ]	  = uint32_t( start + size );
			seen[ index ] = true;
			if ( level == 0 ) {
				surfaceOffsets[ index ] = uint32_t( start );
			}
		}
		lod += extent;
	}
	if ( lod != uint32_t( length ) ) {
		return false;
	}
	bytes	 = data;
	surfaces = int( count );
	lods	 = int( lodCount );
	return true;
}

const char *glmView_t::AnimationPath( ) const {
	return bytes != NULL ? reinterpret_cast<const char *>( bytes + 72 ) : NULL;
}

int glmView_t::SurfaceCount( ) const {
	return bytes != NULL ? surfaces : 0;
}

int glmView_t::LodCount( ) const {
	return bytes != NULL ? lods : 0;
}

bool glmView_t::ReadSurface( int surface, glmSurface_t &out ) const {
	if ( surface < 0 || surface >= SurfaceCount( ) ) {
		return false;
	}
	const unsigned char *hierarchy = bytes + hierarchyOffsets[ surface ];
	const unsigned char *geometry  = bytes + surfaceOffsets[ surface ];
	memcpy( out.name, hierarchy, sizeof( out.name ) );
	memcpy( out.shader, hierarchy + 68, sizeof( out.shader ) );
	out.flags	  = ReadSkeletalU32( hierarchy + 64 );
	out.parent	  = int32_t( ReadSkeletalU32( hierarchy + 136 ) );
	out.vertices  = int( ReadSkeletalU32( geometry + 12 ) );
	out.triangles = int( ReadSkeletalU32( geometry + 20 ) );
	return true;
}

bool glmView_t::ReadVertex( int surface, int vertex, glmVertex_t &out ) const {
	if ( surface < 0 || surface >= SurfaceCount( ) || vertex < 0 ) {
		return false;
	}
	const unsigned char *record = bytes + surfaceOffsets[ surface ];
	return uint32_t( vertex ) < ReadSkeletalU32( record + 12 ) && DecodeGLMVertex( record, uint32_t( vertex ), out );
}

bool glmView_t::ReadTriangle( int surface, int triangle, uint32_t ( &out )[ 3 ] ) const {
	if ( surface < 0 || surface >= SurfaceCount( ) || triangle < 0 ) {
		return false;
	}
	const unsigned char *record = bytes + surfaceOffsets[ surface ];
	if ( uint32_t( triangle ) >= ReadSkeletalU32( record + 20 ) ) {
		return false;
	}
	const unsigned char *indices = record + ReadSkeletalU32( record + 24 ) + triangle * 12;
	for ( int i = 0; i < 3; ++i ) {
		out[ i ] = ReadSkeletalU32( indices + i * 4 );
	}
	return true;
}

} // namespace q3converter
