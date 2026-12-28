// Copyright (C) 2026 JKX
#include "Q3Skeletal.h"
#include "Q3Md3.h"
#include "../../idlib/Endian.h"
#include <cmath>

namespace q3converter {
namespace {

const uint32_t GLA_HEADER = 100;
const uint32_t GLA_BONE	  = 172;
const uint32_t GLA_POSE	  = 14;

uint32_t ReadSkeletalU32( const unsigned char *data ) {
	return ReadLittleUInt32( data );
}

float ReadSkeletalFloat( const unsigned char *data ) {
	return ReadLittleFloat32( data );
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

bool glaView_t::Open( const unsigned char *data, int length, const bspSettings_t &limits, float scale ) {
	bytes = NULL;
	defaultSkeleton = false;
	importScale		= scale;
	if ( !std::isfinite( scale ) || scale <= 0.0f || data == NULL || length < int( GLA_HEADER ) ||
		 ReadSkeletalU32( data ) != 0x41474c32 || ReadSkeletalU32( data + 4 ) != 6 ||
		 ReadSkeletalU32( data + 96 ) != uint32_t( length ) || !std::isfinite( ReadSkeletalFloat( data + 72 ) ) ) {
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

bool glaView_t::OpenDefault( const bspSettings_t &limits ) {
	importScale		= 1.0f;
	bytes			= NULL;
	defaultSkeleton = limits.memoryLimit >= sizeof( *this ) && limits.maximumReferences >= 1 &&
					  ( limits.cancelled == NULL || !limits.cancelled( limits.context ) );
	return defaultSkeleton;
}

bool glaView_t::IsDefault( ) const {
	return defaultSkeleton;
}

int glaView_t::BoneCount( ) const {
	return defaultSkeleton ? 1 : ( bytes != NULL ? bones : 0 );
}

int glaView_t::FrameCount( ) const {
	return defaultSkeleton ? 1 : ( bytes != NULL ? frames : 0 );
}

bool glaView_t::ReadBone( int bone, glaBone_t &out ) const {
	if ( bone < 0 || bone >= BoneCount( ) ) {
		return false;
	}
	if ( !defaultSkeleton ) {
		if ( !ReadGLABone( bytes + boneOffsets[ bone ], out ) ) {
			return false;
		}
		// Uniform scaling changes the translation of both transforms. The
		// rotation and the inverse rotation remain orthonormal.
		for ( int i = 0; i < 3; ++i ) {
			out.bind[ i ][ 3 ] *= importScale;
			out.inverseBind[ i ][ 3 ] *= importScale;
			if ( !std::isfinite( out.bind[ i ][ 3 ] ) || !std::isfinite( out.inverseBind[ i ][ 3 ] ) ) {
				return false;
			}
		}
		return true;
	}
	out = glaBone_t( );
	memcpy( out.name, "ModView internal default", sizeof( "ModView internal default" ) );
	out.parent = -1;
	for ( int axis = 0; axis < 3; ++axis ) {
		out.bind[ axis ][ axis ]		= 1.0f;
		out.inverseBind[ axis ][ axis ] = 1.0f;
	}
	return true;
}

bool glaView_t::ReadLocalPose( int frame, int bone, glaPose_t &out ) const {
	if ( frame < 0 || frame >= FrameCount( ) || bone < 0 || bone >= BoneCount( ) ) {
		return false;
	}
	if ( !defaultSkeleton ) {
		if ( !ReadPose( frame, bone, out ) ) {
			return false;
		}
		for ( float &value : out.translation ) {
			value *= importScale;
			if ( !std::isfinite( value ) ) {
				return false;
			}
		}
		return true;
	}
	out				  = glaPose_t( );
	out.rotation[ 0 ] = 1.0f;
	return true;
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
		const uint32_t word = ReadLittleUInt16( record + i * 2 );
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

const char *glmView_t::SourceAnimation( const unsigned char *data, int length ) {
	if ( data == NULL || length < int( GLM_HEADER ) || ReadSkeletalU32( data ) != 0x4d474c32 ||
		 ReadSkeletalU32( data + 4 ) != 6 || ReadSkeletalU32( data + 160 ) != uint32_t( length ) ||
		 !GLMString( data + 72, false ) ) {
		return NULL;
	}
	return reinterpret_cast<const char *>( data + 72 );
}

bool glmView_t::Open( const unsigned char *data, int length, const glaView_t &skeleton, const bspSettings_t &limits ) {
	importScale = skeleton.ImportScale( );
	bytes = NULL;
	const char *animation = SourceAnimation( data, length );
	if ( !animation || skeleton.BoneCount( ) == 0 ||
		 ( strcmp( animation, "*default" ) == 0 ) != skeleton.IsDefault( ) ||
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
		}
		lod += extent;
	}
	if ( lod != uint32_t( length ) ) {
		return false;
	}
	bytes	 = data;
	surfaces = int( count );
	lods	 = int( lodCount );
	return SelectLod( 0 );
}

bool glmView_t::SelectLod( int requested ) {
	if ( bytes == NULL || requested < 0 ) {
		return false;
	}
	uint32_t lod = ReadSkeletalU32( bytes + 148 );
	for ( int level = 0; level < requested && level + 1 < lods; ++level ) {
		lod += ReadSkeletalU32( bytes + lod );
	}
	for ( int i = 0; i < surfaces; ++i ) {
		const uint32_t start	= lod + 4 + ReadSkeletalU32( bytes + lod + 4 + i * 4 );
		const uint32_t index	= ReadSkeletalU32( bytes + start + 4 );
		surfaceOffsets[ index ] = start;
	}
	return true;
}

const char *glmView_t::AnimationPath( ) const {
	return bytes != NULL ? reinterpret_cast<const char *>( bytes + 72 ) : NULL;
}

int glmView_t::SurfaceCount( ) const {
	return bytes != NULL ? surfaces : 0;
}

int glmView_t::BoneCount( ) const {
	return bytes != NULL ? int( ReadSkeletalU32( bytes + 140 ) ) : 0;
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
	if ( uint32_t( vertex ) >= ReadSkeletalU32( record + 12 ) || !DecodeGLMVertex( record, uint32_t( vertex ), out ) ) {
		return false;
	}
	for ( float &value : out.position ) {
		value *= importScale;
		if ( !std::isfinite( value ) ) {
			return false;
		}
	}
	return true;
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

namespace {

struct md5Joint_t {
	glaBone_t source;
	double	  axis[ 3 ][ 3 ]; // Orthonormal source bind basis, in rows.
};

double Dot3( const double ( &a )[ 3 ], const double ( &b )[ 3 ] ) {
	return a[ 0 ] * b[ 0 ] + a[ 1 ] * b[ 1 ] + a[ 2 ] * b[ 2 ];
}

bool RigidBind( md5Joint_t &joint ) {
	double columns[ 3 ][ 3 ];
	for ( int row = 0; row < 3; ++row ) {
		for ( int col = 0; col < 3; ++col ) {
			columns[ col ][ row ] = joint.source.bind[ row ][ col ];
		}
	}
	const double scale = std::sqrt( Dot3( columns[ 0 ], columns[ 0 ] ) );
	if ( scale < 1e-9 ) {
		return false;
	}
	for ( int i = 0; i < 3; ++i ) {
		if ( std::fabs( std::sqrt( Dot3( columns[ i ], columns[ i ] ) ) - scale ) >= scale * 0.005 ) {
			return false;
		}
		for ( int j = 0; j < i; ++j ) {
			if ( std::fabs( Dot3( columns[ i ], columns[ j ] ) ) >= scale * scale * 0.005 ) {
				return false;
			}
		}
	}
	for ( int row = 0; row < 3; ++row ) {
		columns[ 0 ][ row ] /= scale;
	}
	const double projection = Dot3( columns[ 0 ], columns[ 1 ] );
	for ( int row = 0; row < 3; ++row ) {
		columns[ 1 ][ row ] -= columns[ 0 ][ row ] * projection;
	}
	const double length = std::sqrt( Dot3( columns[ 1 ], columns[ 1 ] ) );
	for ( int row = 0; row < 3; ++row ) {
		columns[ 1 ][ row ] /= length;
	}
	const double cross[ 3 ] = { columns[ 0 ][ 1 ] * columns[ 1 ][ 2 ] - columns[ 0 ][ 2 ] * columns[ 1 ][ 1 ],
								columns[ 0 ][ 2 ] * columns[ 1 ][ 0 ] - columns[ 0 ][ 0 ] * columns[ 1 ][ 2 ],
								columns[ 0 ][ 0 ] * columns[ 1 ][ 1 ] - columns[ 0 ][ 1 ] * columns[ 1 ][ 0 ] };
	if ( Dot3( cross, columns[ 2 ] ) <= 0.0 ) {
		return false;
	}
	for ( int row = 0; row < 3; ++row ) {
		joint.axis[ row ][ 0 ] = columns[ 0 ][ row ];
		joint.axis[ row ][ 1 ] = columns[ 1 ][ row ];
		joint.axis[ row ][ 2 ] = cross[ row ];
	}
	return true;
}

void Md5Quaternion( const double ( &matrix )[ 3 ][ 3 ], double ( &xyz )[ 3 ] ) {
	double		 q[ 4 ];
	const double trace = matrix[ 0 ][ 0 ] + matrix[ 1 ][ 1 ] + matrix[ 2 ][ 2 ];
	// idTech's text quaternion reconstructs positive W and uses column-major axes.
	if ( trace > 0.0 ) {
		const double scale = std::sqrt( trace + 1.0 ) * 2.0;
		q[ 3 ]			   = scale * 0.25;
		q[ 0 ]			   = ( matrix[ 1 ][ 2 ] - matrix[ 2 ][ 1 ] ) / scale;
		q[ 1 ]			   = ( matrix[ 2 ][ 0 ] - matrix[ 0 ][ 2 ] ) / scale;
		q[ 2 ]			   = ( matrix[ 0 ][ 1 ] - matrix[ 1 ][ 0 ] ) / scale;
	} else {
		int i = 0;
		for ( int candidate = 1; candidate < 3; ++candidate ) {
			if ( matrix[ candidate ][ candidate ] > matrix[ i ][ i ] ) {
				i = candidate;
			}
		}
		const int	 j	   = ( i + 1 ) % 3;
		const int	 k	   = ( i + 2 ) % 3;
		const double scale = std::sqrt( 1.0 + matrix[ i ][ i ] - matrix[ j ][ j ] - matrix[ k ][ k ] ) * 2.0;
		q[ i ]			   = scale * 0.25;
		q[ j ]			   = ( matrix[ i ][ j ] + matrix[ j ][ i ] ) / scale;
		q[ k ]			   = ( matrix[ i ][ k ] + matrix[ k ][ i ] ) / scale;
		q[ 3 ]			   = ( matrix[ j ][ k ] - matrix[ k ][ j ] ) / scale;
	}
	const double length	 = std::sqrt( q[ 0 ] * q[ 0 ] + q[ 1 ] * q[ 1 ] + q[ 2 ] * q[ 2 ] + q[ 3 ] * q[ 3 ] );
	const double divisor = q[ 3 ] < 0.0 ? -length : length;
	for ( int i = 0; i < 3; ++i ) {
		xyz[ i ] = q[ i ] / divisor;
	}
}

class md5Writer_t {
public:
	explicit md5Writer_t( idFile &target ) : file( target ) {
	}

	template<class... Args> bool Print( bool numeric, const char *format, Args... args ) {
		char	  line[ 384 ];
		const int length = idStr::snPrintf( line, sizeof( line ), format, args... );
		if ( length < 0 || length >= int( sizeof( line ) ) ) {
			return false;
		}
		if ( numeric ) {
			for ( int i = 0; i < length; ++i ) {
				if ( line[ i ] == ',' ) {
					line[ i ] = '.';
				}
			}
		}
		return file.Write( line, length ) == length;
	}

private:
	idFile &file;
};

bool HasGLMGeometry( const glmSurface_t &surface ) {
	return ( surface.flags & 3u ) == 0 && surface.triangles > 0;
}

bool DrawGLMSurface( const glmSurface_t &surface ) {
	return HasGLMGeometry( surface ) && surface.shader[ 0 ] != '\0' && strcmp( surface.shader, "[nomaterial]" ) != 0;
}

bool WriteMd5Surface( md5Writer_t &out, const glmView_t &mesh, int index, const glmSurface_t &surface,
					  const md5Joint_t *joints, const int *native, const char *material,
					  const double ( &scale )[ 3 ] ) {
	if ( !out.Print( false, "mesh {\nname \"%s\"\nshader \"%s\"\nnumverts %d\n", surface.name, material,
					 surface.vertices ) ) {
		return false;
	}
	int weights = 0;
	for ( int i = 0; i < surface.vertices; ++i ) {
		glmVertex_t vertex;
		if ( !mesh.ReadVertex( index, i, vertex ) ||
			 !out.Print( true, "vert %d ( %.9g %.9g ) %d %d\n", i, double( vertex.uv[ 0 ] ), double( vertex.uv[ 1 ] ),
						 weights, vertex.weightCount ) ) {
			return false;
		}
		weights += vertex.weightCount;
	}
	if ( !out.Print( false, "numtris %d\n", surface.triangles ) ) {
		return false;
	}
	for ( int i = 0; i < surface.triangles; ++i ) {
		uint32_t triangle[ 3 ];
		if ( !mesh.ReadTriangle( index, i, triangle ) ||
			 !out.Print( false, "tri %d %u %u %u\n", i, triangle[ 0 ], triangle[ 1 ], triangle[ 2 ] ) ) {
			return false;
		}
	}
	if ( !out.Print( false, "numweights %d\n", weights ) ) {
		return false;
	}
	int number = 0;
	for ( int i = 0; i < surface.vertices; ++i ) {
		glmVertex_t vertex;
		if ( !mesh.ReadVertex( index, i, vertex ) ) {
			return false;
		}
		for ( int j = 0; j < vertex.weightCount; ++j ) {
			const int		  bone		  = vertex.bones[ j ];
			const md5Joint_t &joint		  = joints[ bone ];
			double			  offset[ 3 ] = { };
			for ( int row = 0; row < 3; ++row ) {
				const double relative =
					( double( vertex.position[ row ] ) - joint.source.bind[ row ][ 3 ] ) * scale[ row ];
				for ( int col = 0; col < 3; ++col ) {
					offset[ col ] += joint.axis[ row ][ col ] * relative;
				}
			}
			if ( !out.Print( true, "weight %d %d %.9g ( %.9g %.9g %.9g )\n", number++, native[ bone ],
							 double( vertex.weights[ j ] ), offset[ 0 ], offset[ 1 ], offset[ 2 ] ) ) {
				return false;
			}
		}
	}
	return out.Print( false, "}\n" );
}

bool PrepareMd5Joints( const glaView_t &skeleton, md5Joint_t *joints, int *native, int *order,
					   int ( &parents )[ glaView_t::MAX_BONES ], bool anatomicalHumanoid ) {
	const int bones = skeleton.BoneCount( );
	for ( int i = 0; i < bones; ++i ) {
		if ( !skeleton.ReadBone( i, joints[ i ].source ) || !RigidBind( joints[ i ] ) ||
			 SameBoneName( joints[ i ].source.name, "origin" ) ) {
			return false;
		}
		parents[ i ] = joints[ i ].source.parent;
	}
	int ordered = 0;
	while ( ordered < bones ) {
		const int previous = ordered;
		for ( int i = 0; i < bones; ++i ) {
			const int parent = joints[ i ].source.parent;
			if ( native[ i ] == 0 && ( parent < 0 || native[ parent ] != 0 ) ) {
				order[ ordered++ ] = i;
				native[ i ]		   = ordered;
			}
		}
		if ( previous == ordered ) {
			return false;
		}
	}
	if ( anatomicalHumanoid ) {
		if ( !RavenHumanoidParents( skeleton, parents ) ) {
			return false;
		}
		// Source order still decodes original world poses and preserves mesh weights.
		// Every repaired parent must precede its child in that same order.
		for ( int bone = 0; bone < bones; ++bone ) {
			const int parent = parents[ bone ];
			if ( parent >= 0 && native[ parent ] >= native[ bone ] ) {
				return false;
			}
		}
	}
	return true;
}

} // namespace

namespace {

struct humanoidAFPart_t {
	const char *name;
	const char *joint;
	const char *start;
	const char *end;
	int			parent;
	int			width;
	int			limit;
	bool		hinge;
};

const humanoidAFPart_t humanoidAFParts[] = {
	{ "pelvis", "pelvis", "lfemurYZ", "rfemurYZ", -1, 8, 0, false },
	{ "torso", "lower_lumbar", "lower_lumbar", "cervical", 0, 14, 30, false },
	{ "head", "cervical", "cervical", "cranium", 1, 9, 35, false },
	{ "left_upper_arm", "lhumerus", "lhumerus", "lradius", 1, 5, 90, false },
	{ "left_forearm", "lradius", "lradius", "lhand", 3, 4, 150, true },
	{ "left_thigh", "lfemurYZ", "lfemurYZ", "ltibia", 0, 7, 75, false },
	{ "left_calf", "ltibia", "ltibia", "ltalus", 5, 6, 135, true },
	{ "left_foot", "ltalus", "ltalus", "ltarsal", 6, 5, 35, false },
	{ "right_upper_arm", "rhumerus", "rhumerus", "rradius", 1, 5, 90, false },
	{ "right_forearm", "rradius", "rradius", "rhand", 8, 4, 150, true },
	{ "right_thigh", "rfemurYZ", "rfemurYZ", "rtibia", 0, 7, 75, false },
	{ "right_calf", "rtibia", "rtibia", "rtalus", 10, 6, 135, true },
	{ "right_foot", "rtalus", "rtalus", "rtarsal", 11, 5, 35, false },
};

bool IsAFJointName( const char *name ) {
	if ( name == NULL || name[ 0 ] == '\0' ) {
		return false;
	}
	for ( const char *at = name; *at != '\0'; ++at ) {
		if ( !( *at >= 'a' && *at <= 'z' ) && !( *at >= 'A' && *at <= 'Z' ) && !( *at >= '0' && *at <= '9' ) &&
			 *at != '_' ) {
			return false;
		}
	}
	return true;
}

int FindAFJoint( const idList<glaBone_t> &bones, const char *name ) {
	for ( int i = 0; i < bones.Num( ); ++i ) {
		if ( strcmp( bones[ i ].name, name ) == 0 ) {
			return i;
		}
	}
	return -1;
}

bool IsAFSegment( const glaBone_t &start, const glaBone_t &end ) {
	double squaredLength = 0.0;
	for ( int axis = 0; axis < 3; ++axis ) {
		const double difference = double( start.bind[ axis ][ 3 ] ) - end.bind[ axis ][ 3 ];
		squaredLength += difference * difference;
	}
	return squaredLength > 0.01 && squaredLength <= 1024.0 * 1024.0;
}

bool WriteAFConstraint( md5Writer_t &out, const humanoidAFPart_t &part ) {
	if ( !out.Print( false, "%s \"%s_joint\" {\nbody1 \"%s\"\nbody2 \"%s\"\nanchor joint(\"%s\")\n",
					 part.hinge ? "hinge" : "universalJoint", part.name, part.name, humanoidAFParts[ part.parent ].name,
					 part.joint ) ) {
		return false;
	}
	if ( part.hinge ) {
		// Placeholder matching the reference declaration. Calibrate the bend
		// axis from the final death pose before enabling gameplay use.
		if ( !out.Print( false, "axis ( 0, 1, 0 )\nlimit 0, %d, 0\n", part.limit ) ) {
			return false;
		}
	} else if ( !out.Print( false,
							"shafts bonedir(\"%s\",\"%s\"), bonedir(\"%s\",\"%s\")\n"
							"conelimit bonedir(\"%s\",\"%s\"), %d\n",
							part.start, part.end, part.end, part.start, part.start, part.end, part.limit ) ) {
		return false;
	}
	return out.Print( false, "friction 0.5\n}\n" );
}

} // namespace

bool WriteRavenHumanoidAF( idFile &file, const glaView_t &skeleton, const char *name ) {
	const int partCount = int( sizeof( humanoidAFParts ) / sizeof( humanoidAFParts[ 0 ] ) );
	if ( !IsAFJointName( name ) || strlen( name ) > 63 || skeleton.IsDefault( ) ) {
		return false;
	}
	idList<glaBone_t> bones;
	bones.SetNum( skeleton.BoneCount( ) );
	for ( int i = 0; i < bones.Num( ); ++i ) {
		if ( !skeleton.ReadBone( i, bones[ i ] ) || !IsAFJointName( bones[ i ].name ) ||
			 SameBoneName( bones[ i ].name, "origin" ) ) {
			return false;
		}
	}

	// The Academy humanoid ends at the talus. The calf owns its ankle
	// joint, with no separate ankle-to-toe segment or foot constraint.
	const bool academy = skeleton.BoneCount( ) == 53;
	bool	   active[ partCount ];
	int parents[ glaView_t::MAX_BONES ];
	int bodyOwners[ glaView_t::MAX_BONES ];
	int membership[ glaView_t::MAX_BONES ];
	for ( int i = 0; i < bones.Num( ); ++i ) {
		bodyOwners[ i ] = -1;
	}
	if ( !RavenHumanoidParents( skeleton, parents ) ) {
		return false;
	}
	for ( int i = 0; i < partCount; ++i ) {
		const humanoidAFPart_t &part  = humanoidAFParts[ i ];
		active[ i ] = !academy || ( !SameBoneName( part.end, "ltarsal" ) && !SameBoneName( part.end, "rtarsal" ) );
		if ( !active[ i ] ) {
			continue;
		}
		const int				joint = FindAFJoint( bones, part.joint );
		const int				start = FindAFJoint( bones, part.start );
		const int				end	  = FindAFJoint( bones, part.end );
		if ( joint < 0 || start < 0 || end < 0 || bodyOwners[ joint ] >= 0 ||
			 !IsAFSegment( bones[ start ], bones[ end ] ) ) {
			return false;
		}
		bodyOwners[ joint ] = i;
	}
	for ( int i = 0; i < bones.Num( ); ++i ) {
		int bone  = i;
		int depth = 0;
		while ( bone >= 0 && bodyOwners[ bone ] < 0 ) {
			if ( ++depth > bones.Num( ) ) {
				return false;
			}
			bone = parents[ bone ];
		}
		membership[ i ] = bone < 0 ? 0 : bodyOwners[ bone ];
	}

	md5Writer_t out( file );
	if ( !out.Print( false,
					 "// Experimental %s humanoid AF. Requires repaired MD5 hierarchy and calibrated hinges.\n"
					 "articulatedFigure %s {\nsettings {\nfriction 0.01, 0.01, 0.8, 0.5\n"
					 "totalMass 70\ncontents corpse\nclipMask solid, body, corpse\nselfCollision 1\n}\n",
					 academy ? "JK3" : "JK2", name ) ) {
		return false;
	}
	for ( int i = 0; i < partCount; ++i ) {
		if ( !active[ i ] ) {
			continue;
		}
		const humanoidAFPart_t &part = humanoidAFParts[ i ];
		if ( !out.Print( false,
						 "body \"%s\" {\njoint \"%s\"\nmod %s\n"
						 "model bone( joint(\"%s\"), joint(\"%s\"), %d )\norigin bonecenter(\"%s\",\"%s\")\n"
						 "density 1\ncontainedjoints \"%s",
						 part.name, i == 0 ? "origin" : part.joint, i == 0 ? "both" : "orientation", part.start,
						 part.end, part.width, part.start, part.end, i == 0 ? "origin " : "" ) ) {
			return false;
		}
		for ( int joint = 0; joint < bones.Num( ); ++joint ) {
			if ( membership[ joint ] == i && !out.Print( false, "%s ", bones[ joint ].name ) ) {
				return false;
			}
		}
		if ( !out.Print( false, "\"\n}\n" ) ) {
			return false;
		}
	}
	for ( int i = 1; i < partCount; ++i ) {
		if ( active[ i ] && !WriteAFConstraint( out, humanoidAFParts[ i ] ) ) {
			return false;
		}
	}
	return out.Print( false, "}\n" );
}

int ReadRavenTagOrigin( const glmView_t &mesh, const glaView_t &skeleton, int surfaceIndex,
						ravenTagInfluence_t ( &influences )[ 4 ], int vertexIndex ) {
	glmSurface_t surface;
	glmVertex_t	 vertex;
	if ( !mesh.ReadSurface( surfaceIndex, surface ) || !( surface.flags & 1u ) || surface.vertices != 3 ||
		 surface.triangles != 1 || vertexIndex < 0 || vertexIndex > 2 ||
		 !mesh.ReadVertex( surfaceIndex, vertexIndex, vertex ) ) {
		return 0;
	}
	for ( int i = 0; i < vertex.weightCount; ++i ) {
		md5Joint_t joint;
		if ( !skeleton.ReadBone( vertex.bones[ i ], joint.source ) || !RigidBind( joint ) ) {
			return 0;
		}
		ravenTagInfluence_t &part = influences[ i ];
		idStr::Copynz( part.joint, joint.source.name, sizeof( part.joint ) );
		part.weight = vertex.weights[ i ];
		for ( int col = 0; col < 3; ++col ) {
			double offset = 0.0;
			for ( int row = 0; row < 3; ++row ) {
				offset +=
					joint.axis[ row ][ col ] * ( double( vertex.position[ row ] ) - joint.source.bind[ row ][ 3 ] );
			}
			part.offset[ col ] = float( offset );
		}
	}
	return vertex.weightCount;
}

// G2_ProcessSurfaceBolt2 uses the first three authored vertices for a
// named surface as well as a tag. A fixed joint binding is exact only
// when all three vertices use the same single bone.
bool ReadRavenRigidSurfaceBolt( const glmView_t &mesh, const glaView_t &skeleton, int surfaceIndex,
								ravenRigidTag_t &out ) {
	out = ravenRigidTag_t( );
	glmSurface_t surface;
	uint32_t	 triangle[ 3 ];
	if ( mesh.BoneCount( ) != skeleton.BoneCount( ) || !mesh.ReadSurface( surfaceIndex, surface ) ||
		 surface.vertices < 3 || surface.triangles < 1 || !mesh.ReadTriangle( surfaceIndex, 0, triangle ) ||
		 triangle[ 0 ] == triangle[ 1 ] || triangle[ 0 ] == triangle[ 2 ] || triangle[ 1 ] == triangle[ 2 ] ) {
		return false;
	}
	glmVertex_t vertices[ 3 ];
	for ( int i = 0; i < 3; ++i ) {
		if ( !mesh.ReadVertex( surfaceIndex, i, vertices[ i ] ) || vertices[ i ].weightCount != 1 ||
			 vertices[ i ].weights[ 0 ] != 1.0f || vertices[ i ].bones[ 0 ] != vertices[ 0 ].bones[ 0 ] ) {
			return false;
		}
	}
	const int  bone = vertices[ 0 ].bones[ 0 ];
	md5Joint_t joint;
	if ( !skeleton.ReadBone( bone, joint.source ) || !RigidBind( joint ) ) {
		return false;
	}

	// Raven encodes the tag frame in the authored vertex order. Vertex 2
	// is the origin, and the two edges are orthogonalized before binding.
	double basis[ 3 ][ 3 ];
	for ( int component = 0; component < 3; ++component ) {
		basis[ 0 ][ component ] = double( vertices[ 0 ].position[ component ] ) - vertices[ 2 ].position[ component ];
		basis[ 1 ][ component ] = double( vertices[ 1 ].position[ component ] ) - vertices[ 0 ].position[ component ];
	}
	const double firstLength = std::sqrt( Dot3( basis[ 0 ], basis[ 0 ] ) );
	if ( firstLength <= 1e-9 ) {
		return false;
	}
	for ( int component = 0; component < 3; ++component ) {
		basis[ 0 ][ component ] /= firstLength;
	}
	const double projection = Dot3( basis[ 0 ], basis[ 1 ] );
	for ( int component = 0; component < 3; ++component ) {
		basis[ 1 ][ component ] -= projection * basis[ 0 ][ component ];
	}
	const double secondLength = std::sqrt( Dot3( basis[ 1 ], basis[ 1 ] ) );
	if ( secondLength <= 1e-9 ) {
		return false;
	}
	for ( int component = 0; component < 3; ++component ) {
		basis[ 1 ][ component ] /= secondLength;
	}
	for ( int component = 0; component < 3; ++component ) {
		const int next			= ( component + 1 ) % 3;
		const int last			= ( component + 2 ) % 3;
		basis[ 2 ][ component ] = basis[ 0 ][ next ] * basis[ 1 ][ last ] - basis[ 0 ][ last ] * basis[ 1 ][ next ];
	}

	out.bone = bone;
	for ( int row = 0; row < 3; ++row ) {
		const double relative = double( vertices[ 2 ].position[ row ] ) - joint.source.bind[ row ][ 3 ];
		for ( int component = 0; component < 3; ++component ) {
			out.origin[ component ] += joint.axis[ row ][ component ] * relative;
			for ( int tagAxis = 0; tagAxis < 3; ++tagAxis ) {
				out.axis[ tagAxis ][ component ] += joint.axis[ row ][ component ] * basis[ tagAxis ][ row ];
			}
		}
	}
	return true;
}

bool ReadRavenRigidTag( const glmView_t &mesh, const glaView_t &skeleton, int surfaceIndex, ravenRigidTag_t &out ) {
	out = ravenRigidTag_t( );
	glmSurface_t surface;
	return mesh.ReadSurface( surfaceIndex, surface ) && ( surface.flags & 1u ) != 0 && surface.vertices == 3 &&
		   surface.triangles == 1 && ReadRavenRigidSurfaceBolt( mesh, skeleton, surfaceIndex, out );
}

const char *RavenSurfaceShader( const glmSurface_t &surface, const idList<ravenSkinEntry_t> &skin, bool *hidden,
								const char *unlisted ) {
	if ( hidden ) {
		*hidden = false;
	}
	if ( !HasGLMGeometry( surface ) ) {
		return NULL;
	}
	const char *shader = surface.shader;
	for ( int i = 0; i < skin.Num( ); ++i ) {
		if ( !SameBoneName( skin[ i ].surface, surface.name ) ) {
			continue;
		}
		if ( shader == surface.shader || SameBoneName( skin[ i ].shader, "*off" ) ||
			 SameBoneName( skin[ i ].shader, "nodraw" ) ) {
			shader = skin[ i ].shader;
			if ( hidden ) {
				*hidden = SameBoneName( shader, "*off" ) || SameBoneName( shader, "nodraw" );
			}
		}
	}
	// A bound Ghoul2 skin starts at tr.defaultShader for unmatched surfaces.
	if ( unlisted && skin.Num( ) && shader == surface.shader ) {
		return unlisted;
	}
	return shader[ 0 ] != '\0' && !SameBoneName( shader, "*off" ) && !SameBoneName( shader, "nodraw" ) &&
				   !SameBoneName( shader, "[nomaterial]" )
			   ? shader
			   : NULL;
}

static int FindHumanoidJoint( const idList<glaBone_t> &bones, const char *name ) {
	for ( int i = 0; i < bones.Num( ); ++i ) {
		if ( strcmp( bones[ i ].name, name ) == 0 ) {
			return i;
		}
	}
	return -1;
}

static bool SetHumanoidParent( const idList<glaBone_t> &bones, int *parents, const char *child, const char *parent ) {
	const int childIndex  = FindHumanoidJoint( bones, child );
	const int parentIndex = FindHumanoidJoint( bones, parent );
	if ( childIndex < 0 || parentIndex < 0 || childIndex == parentIndex ) {
		return false;
	}
	parents[ childIndex ] = parentIndex;
	return true;
}

bool RavenHumanoidParents( const glaView_t &skeleton, int ( &parents )[ glaView_t::MAX_BONES ] ) {
	// Academy removes the tarsals and simplifies the finger chains.
	const bool academy = skeleton.BoneCount( ) == 53;
	if ( ( !academy && skeleton.BoneCount( ) != 72 ) || skeleton.IsDefault( ) ) {
		return false;
	}
	idList<glaBone_t> bones;
	bones.SetNum( skeleton.BoneCount( ) );
	for ( int i = 0; i < bones.Num( ); ++i ) {
		if ( !skeleton.ReadBone( i, bones[ i ] ) ) {
			return false;
		}
		parents[ i ] = bones[ i ].parent;
	}
	if ( FindHumanoidJoint( bones, "pelvis" ) < 0 || FindHumanoidJoint( bones, "lower_lumbar" ) < 0 ||
		 FindHumanoidJoint( bones, "thoracic" ) < 0 ) {
		return false;
	}

	const char		  sides[]	   = { 'l', 'r' };
	const char *const links[][ 2 ] = {
		{ "femurX", "femurYZ" },  { "tibia", "femurX" },	 { "talus", "tibia" },
		{ "tarsal", "talus" },	  { "humerus", "clavical" }, { "humerusX", "humerus" },
		{ "radius", "humerusX" }, { "radiusX", "radius" },	 { "hand", "radiusX" },
	};
	for ( char side : sides ) {
		for ( const char *const( &link )[ 2 ] : links ) {
			if ( academy && !idStr::Icmp( link[ 0 ], "tarsal" ) ) {
				continue;
			}
			char child[ 32 ];
			char parent[ 32 ];
			idStr::snPrintf( child, sizeof( child ), "%c%s", side, link[ 0 ] );
			idStr::snPrintf( parent, sizeof( parent ), "%c%s", side, link[ 1 ] );
			if ( !SetHumanoidParent( bones, parents, child, parent ) ) {
				return false;
			}
		}
		for ( int digit = 1; digit <= 5; ++digit ) {
			if ( academy && ( digit == 3 || digit == 5 ) ) {
				continue;
			}
			char parent[ 32 ];
			idStr::snPrintf( parent, sizeof( parent ), "%chand", side );
			for ( int joint = 1; joint <= ( academy ? 2 : 3 ); ++joint ) {
				char child[ 32 ];
				idStr::snPrintf( child, sizeof( child ), "%c_d%d_j%d", side, digit, joint );
				if ( !SetHumanoidParent( bones, parents, child, parent ) ) {
					return false;
				}
				idStr::snPrintf( parent, sizeof( parent ), "%s", child );
			}
		}
	}
	if ( academy ) {
		return SetHumanoidParent( bones, parents, "rhang_tag_bone", "rhand" ) &&
			   SetHumanoidParent( bones, parents, "lhang_tag_bone", "lhand" );
	}
	return SetHumanoidParent( bones, parents, "rhang_tag_bone", "rhand" ) &&
		   SetHumanoidParent( bones, parents, "mc5", "lhand" ) && SetHumanoidParent( bones, parents, "mc7", "rhand" );
}

bool WriteMd5Mesh( idFile &file, const glmView_t &mesh, const glaView_t &skeleton, const bspSettings_t &limits,
				   const char *const *materials, bool anatomicalHumanoid, const float *modelScale ) {
	// ScaleModelAxis acts on the final model axes. The native GLM basis
	// maps (x,y,z) to (-y,x,z), so exchange the first two factors before
	// transforming the bind offsets back into each joint's local frame.
	double scale[ 3 ] = { 1, 1, 1 };
	if ( modelScale ) {
		for ( int i = 0; i < 3; ++i ) {
			const float factor = modelScale[ i == 2 ? 2 : 1 - i ];
			if ( !std::isfinite( factor ) ) {
				return false;
			}
			if ( factor != 0.0f ) {
				scale[ i ] = factor;
			}
		}
	}
	md5Joint_t joints[ glaView_t::MAX_BONES ];
	int		   native[ glaView_t::MAX_BONES ] = { };
	int		   order[ glaView_t::MAX_BONES ];
	int		   parents[ glaView_t::MAX_BONES ];
	const int  bones = skeleton.BoneCount( );
	if ( bones == 0 || bones != mesh.BoneCount( ) || mesh.SurfaceCount( ) == 0 ||
		 sizeof( joints ) + sizeof( native ) + sizeof( order ) + sizeof( parents ) +
				 ( anatomicalHumanoid ? size_t( bones ) * sizeof( glaBone_t ) : 0 ) >
			 limits.memoryLimit ) {
		return false;
	}
	if ( !PrepareMd5Joints( skeleton, joints, native, order, parents, anatomicalHumanoid ) ) {
		return false;
	}
	int		 surfaces = 0;
	uint64_t work	  = 0;
	for ( int i = 0; i < mesh.SurfaceCount( ); ++i ) {
		glmSurface_t surface;
		if ( !mesh.ReadSurface( i, surface ) ) {
			return false;
		}
		if ( materials != NULL ? materials[ i ] != NULL : DrawGLMSurface( surface ) ) {
			++surfaces;
			work += uint64_t( surface.vertices ) * 6 + surface.triangles;
		}
	}
	md5Writer_t out( file );
	if ( surfaces == 0 || work > limits.maximumReferences ||
		 !out.Print( false,
					 "MD5Version 10\ncommandline \"Raven GLM conversion\"\nnumJoints %d\nnumMeshes %d\n"
					 "joints {\n\"origin\" -1 ( 0 0 0 ) ( 0 0 0 )\n",
					 bones + 1, surfaces ) ) {
		return false;
	}
	for ( int i = 0; i < bones; ++i ) {
		const md5Joint_t &joint = joints[ order[ i ] ];
		double			  matrix[ 3 ][ 3 ];
		for ( int col = 0; col < 3; ++col ) {
			matrix[ 0 ][ col ] = -joint.axis[ 1 ][ col ];
			matrix[ 1 ][ col ] = joint.axis[ 0 ][ col ];
			matrix[ 2 ][ col ] = joint.axis[ 2 ][ col ];
		}
		double rotation[ 3 ];
		Md5Quaternion( matrix, rotation );
		const int parent = parents[ order[ i ] ];
		if ( !out.Print( false, "\"%s\" %d ", joint.source.name, parent < 0 ? 0 : native[ parent ] ) ||
			 !out.Print(
				 true, "( %.9g %.9g %.9g ) ( %.9g %.9g %.9g )\n", -double( joint.source.bind[ 1 ][ 3 ] ) * scale[ 1 ],
				 double( joint.source.bind[ 0 ][ 3 ] ) * scale[ 0 ], double( joint.source.bind[ 2 ][ 3 ] ) * scale[ 2 ],
				 rotation[ 0 ], rotation[ 1 ], rotation[ 2 ] ) ) {
			return false;
		}
	}
	if ( !out.Print( false, "}\n" ) ) {
		return false;
	}
	for ( int i = 0; i < mesh.SurfaceCount( ); ++i ) {
		if ( limits.cancelled != NULL && limits.cancelled( limits.context ) ) {
			return false;
		}
		glmSurface_t surface;
		if ( !mesh.ReadSurface( i, surface ) ) {
			return false;
		}
		const char *material =
			materials != NULL ? materials[ i ] : ( DrawGLMSurface( surface ) ? surface.shader : NULL );
		if ( material != NULL && !WriteMd5Surface( out, mesh, i, surface, joints, native, material, scale ) ) {
			return false;
		}
	}
	return true;
}

namespace {

struct md5Transform_t {
	double axis[ 3 ][ 3 ];
	double origin[ 3 ];
};

md5Transform_t Compose( const md5Transform_t &parent, const md5Transform_t &local ) {
	md5Transform_t out = { };
	for ( int row = 0; row < 3; ++row ) {
		out.origin[ row ] = parent.origin[ row ];
		for ( int i = 0; i < 3; ++i ) {
			out.origin[ row ] += parent.axis[ row ][ i ] * local.origin[ i ];
			for ( int col = 0; col < 3; ++col ) {
				out.axis[ row ][ col ] += parent.axis[ row ][ i ] * local.axis[ i ][ col ];
			}
		}
	}
	return out;
}

md5Transform_t RelativeTo( const md5Transform_t &parent, const md5Transform_t &world ) {
	md5Transform_t out = { };
	for ( int row = 0; row < 3; ++row ) {
		for ( int i = 0; i < 3; ++i ) {
			out.origin[ row ] += parent.axis[ i ][ row ] * ( world.origin[ i ] - parent.origin[ i ] );
			for ( int col = 0; col < 3; ++col ) {
				out.axis[ row ][ col ] += parent.axis[ i ][ row ] * world.axis[ i ][ col ];
			}
		}
	}
	return out;
}

md5Transform_t SkinTransform( const glaPose_t &pose ) {
	double norm = 0.0;
	for ( int i = 0; i < 4; ++i ) {
		norm += double( pose.rotation[ i ] ) * pose.rotation[ i ];
	}
	const double inv = 1.0 / std::sqrt( norm );
	const double w	 = pose.rotation[ 0 ] * inv;
	const double x	 = pose.rotation[ 1 ] * inv;
	const double y	 = pose.rotation[ 2 ] * inv;
	const double z	 = pose.rotation[ 3 ] * inv;
	return { { { 1 - 2 * ( y * y + z * z ), 2 * ( x * y - z * w ), 2 * ( x * z + y * w ) },
			   { 2 * ( x * y + z * w ), 1 - 2 * ( x * x + z * z ), 2 * ( y * z - x * w ) },
			   { 2 * ( x * z - y * w ), 2 * ( y * z + x * w ), 1 - 2 * ( x * x + y * y ) } },
			 { pose.translation[ 0 ], pose.translation[ 1 ], pose.translation[ 2 ] } };
}

bool BuildMd5Pose( const glaView_t &skeleton, int frame, const md5Joint_t *joints, const int *order,
				   md5Transform_t *skin, md5Transform_t *pose ) {
	const md5Transform_t root = { { { 0, -1, 0 }, { 1, 0, 0 }, { 0, 0, 1 } }, { 0, 0, 0 } };
	for ( int i = 0; i < skeleton.BoneCount( ); ++i ) {
		const int bone	 = order[ i ];
		const int parent = joints[ bone ].source.parent;
		glaPose_t sample;
		if ( !skeleton.ReadLocalPose( frame, bone, sample ) ) {
			return false;
		}
		skin[ bone ] = Compose( parent < 0 ? root : skin[ parent ], SkinTransform( sample ) );
		md5Transform_t bind;
		memcpy( bind.axis, joints[ bone ].axis, sizeof( bind.axis ) );
		for ( int row = 0; row < 3; ++row ) {
			bind.origin[ row ] = joints[ bone ].source.bind[ row ][ 3 ];
		}
		pose[ bone ] = Compose( skin[ bone ], bind );
	}
	return true;
}

bool WriteMd5Pose( md5Writer_t &out, const md5Transform_t &pose, bool base ) {
	double rotation[ 3 ];
	Md5Quaternion( pose.axis, rotation );
	return out.Print( true, base ? "( %.9g %.9g %.9g ) ( %.9g %.9g %.9g )\n" : "%.9g %.9g %.9g %.9g %.9g %.9g\n",
					  pose.origin[ 0 ], pose.origin[ 1 ], pose.origin[ 2 ], rotation[ 0 ], rotation[ 1 ],
					  rotation[ 2 ] );
}

} // namespace

int Md5AnimationRadiusClass( const glmView_t &mesh, const glaView_t &skeleton ) {
	glaBone_t bones[ glaView_t::MAX_BONES ];
	for ( int i = 0; i < skeleton.BoneCount( ); ++i ) {
		if ( !skeleton.ReadBone( i, bones[ i ] ) ) {
			return 0;
		}
	}
	double maximumSquared = 0.0;
	for ( int index = 0; index < mesh.SurfaceCount( ); ++index ) {
		glmSurface_t surface;
		if ( !mesh.ReadSurface( index, surface ) ) {
			return 0;
		}
		if ( !HasGLMGeometry( surface ) ) {
			continue;
		}
		for ( int v = 0; v < surface.vertices; ++v ) {
			glmVertex_t vertex;
			if ( !mesh.ReadVertex( index, v, vertex ) ) {
				return 0;
			}
			for ( int w = 0; w < vertex.weightCount; ++w ) {
				const glaBone_t &bone	 = bones[ vertex.bones[ w ] ];
				const double	 delta[] = { vertex.position[ 0 ] - bone.bind[ 0 ][ 3 ],
											 vertex.position[ 1 ] - bone.bind[ 1 ][ 3 ],
											 vertex.position[ 2 ] - bone.bind[ 2 ][ 3 ] };
				maximumSquared			 = Max( maximumSquared, Dot3( delta, delta ) );
			}
		}
	}
	for ( int radius = 64; radius <= 16384; radius *= 2 ) {
		if ( maximumSquared <= double( radius ) * radius ) {
			return radius;
		}
	}
	return 0;
}

bool WriteMd5Anim( idFile &file, const glmView_t &mesh, const glaView_t &skeleton, int first, int count, int frameRate,
				   const bspSettings_t &limits, float rootSpeed, bool anatomicalHumanoid, int sharedRadius,
				   bool closeCycle ) {
	md5Joint_t	   joints[ glaView_t::MAX_BONES ];
	md5Transform_t skin[ glaView_t::MAX_BONES ];
	md5Transform_t pose[ glaView_t::MAX_BONES ];
	double		   radius[ glaView_t::MAX_BONES ] = { };
	int			   native[ glaView_t::MAX_BONES ] = { };
	int			   order[ glaView_t::MAX_BONES ];
	int			   parents[ glaView_t::MAX_BONES ];
	const int	   bones = skeleton.BoneCount( );
	if ( bones == 0 || bones != mesh.BoneCount( ) || count < 1 || first < 0 || count > skeleton.FrameCount( ) - first ||
		 !std::isfinite( rootSpeed ) || rootSpeed < 0.0f || rootSpeed > 2000.0f || frameRate == 0 ||
		 frameRate < -1000 || frameRate > 1000 ||
		 sizeof( joints ) + sizeof( skin ) + sizeof( pose ) + sizeof( radius ) + sizeof( native ) + sizeof( order ) +
				 sizeof( parents ) + ( anatomicalHumanoid ? size_t( bones ) * sizeof( glaBone_t ) : 0 ) >
			 limits.memoryLimit ||
		 uint64_t( count ) * bones * 2 > limits.maximumReferences ||
		 !PrepareMd5Joints( skeleton, joints, native, order, parents, anatomicalHumanoid ) ) {
		return false;
	}
	uint64_t work = limits.maximumReferences - uint64_t( count ) * bones * 2;
	for ( int i = 0; sharedRadius == 0 && i < mesh.SurfaceCount( ); ++i ) {
		glmSurface_t surface;
		if ( !mesh.ReadSurface( i, surface ) || ( limits.cancelled != NULL && limits.cancelled( limits.context ) ) ) {
			return false;
		}
		if ( !HasGLMGeometry( surface ) ) {
			continue;
		}
		if ( uint64_t( surface.vertices ) * 4 > work ) {
			return false;
		}
		work -= uint64_t( surface.vertices ) * 4;
		for ( int v = 0; v < surface.vertices; ++v ) {
			glmVertex_t vertex;
			if ( !mesh.ReadVertex( i, v, vertex ) ) {
				return false;
			}
			for ( int w = 0; w < vertex.weightCount; ++w ) {
				const int bone = vertex.bones[ w ];
				double	  delta[ 3 ];
				for ( int axis = 0; axis < 3; ++axis ) {
					delta[ axis ] = double( vertex.position[ axis ] ) - joints[ bone ].source.bind[ axis ][ 3 ];
				}
				const double distance = std::sqrt( Dot3( delta, delta ) );
				if ( distance > radius[ bone ] ) {
					radius[ bone ] = distance;
				}
			}
		}
	}
	const int	 fps			= frameRate < 0 ? -frameRate : frameRate;
	const int	 rootComponents = rootSpeed > 0.0f ? 1 : 0;
	const double rootStep		= double( rootSpeed ) / fps;
	// Native MD5 root motion uses the last frame as the next cycle's first pose.
	// Repeat the skeleton and bounds while the synthetic origin continues forward.
	const int	outputFrames = count + ( closeCycle ? 1 : 0 );
	md5Writer_t out( file );
	if ( !out.Print( false,
					 "MD5Version 10\ncommandline \"Raven GLA conversion\"\nnumFrames %d\nnumJoints %d\n"
					 "frameRate %d\nnumAnimatedComponents %d\nhierarchy {\n\"origin\" -1 %d 0\n",
					 outputFrames, bones + 1, fps, bones * 6 + rootComponents, rootComponents ) ) {
		return false;
	}
	for ( int i = 0; i < bones; ++i ) {
		const glaBone_t &bone = joints[ order[ i ] ].source;
		const int		 parent = parents[ order[ i ] ];
		if ( !out.Print( false, "\"%s\" %d 63 %d\n", bone.name, parent < 0 ? 0 : native[ parent ],
						 i * 6 + rootComponents ) ) {
			return false;
		}
	}
	if ( !out.Print( false, "}\nbounds {\n" ) ) {
		return false;
	}
	for ( int frame = 0; frame < outputFrames; ++frame ) {
		const int sample = frame == count ? 0 : frame;
		if ( ( limits.cancelled != NULL && limits.cancelled( limits.context ) ) ||
			 !BuildMd5Pose( skeleton, first + ( frameRate < 0 ? count - 1 - sample : sample ), joints, order, skin,
							pose ) ) {
			return false;
		}
		double low[ 3 ]	 = { };
		double high[ 3 ] = { };
		for ( int bone = 0; bone < bones; ++bone ) {
			for ( int axis = 0; axis < 3; ++axis ) {
				const double padding = sharedRadius != 0 ? sharedRadius : radius[ bone ];
				const double minimum = pose[ bone ].origin[ axis ] - padding - 0.01;
				const double maximum = pose[ bone ].origin[ axis ] + padding + 0.01;
				if ( bone == 0 || minimum < low[ axis ] ) {
					low[ axis ] = minimum;
				}
				if ( bone == 0 || maximum > high[ axis ] ) {
					high[ axis ] = maximum;
				}
			}
		}
		low[ 0 ] += frame * rootStep;
		high[ 0 ] += frame * rootStep;
		if ( !out.Print( true, "( %.9g %.9g %.9g ) ( %.9g %.9g %.9g )\n", low[ 0 ], low[ 1 ], low[ 2 ], high[ 0 ],
						 high[ 1 ], high[ 2 ] ) ) {
			return false;
		}
	}
	if ( !out.Print( false, "}\nbaseframe {\n( 0 0 0 ) ( 0 0 0 )\n" ) ||
		 !BuildMd5Pose( skeleton, frameRate < 0 ? first + count - 1 : first, joints, order, skin, pose ) ) {
		return false;
	}
	for ( int i = 0; i < bones; ++i ) {
		const int bone	 = order[ i ];
		const int parent = parents[ bone ];
		if ( !WriteMd5Pose( out, parent < 0 ? pose[ bone ] : RelativeTo( pose[ parent ], pose[ bone ] ), true ) ) {
			return false;
		}
	}
	if ( !out.Print( false, "}\n" ) ) {
		return false;
	}
	for ( int frame = 0; frame < outputFrames; ++frame ) {
		const int sample = frame == count ? 0 : frame;
		if ( ( limits.cancelled != NULL && limits.cancelled( limits.context ) ) ||
			 !BuildMd5Pose( skeleton, first + ( frameRate < 0 ? count - 1 - sample : sample ), joints, order, skin,
							pose ) ||
			 !out.Print( false, "frame %d {\n", frame ) ) {
			return false;
		}
		if ( rootComponents != 0 && !out.Print( true, "%.9g\n", frame * rootStep ) ) {
			return false;
		}
		for ( int i = 0; i < bones; ++i ) {
			const int bone	 = order[ i ];
			const int parent = parents[ bone ];
			if ( !WriteMd5Pose( out, parent < 0 ? pose[ bone ] : RelativeTo( pose[ parent ], pose[ bone ] ), false ) ) {
				return false;
			}
		}
		if ( !out.Print( false, "}\n" ) ) {
			return false;
		}
	}
	return true;
}

static md5Transform_t Md5FromMd3Tag( const md3TagPose_t &tag ) {
	md5Transform_t result;
	for ( int row = 0; row < 3; ++row ) {
		result.origin[ row ] = tag.origin[ row ];
		for ( int col = 0; col < 3; ++col ) {
			result.axis[ row ][ col ] = tag.axis[ col ][ row ];
		}
	}
	return result;
}

static bool CheckTaggedWeaponMesh( const surfaceMesh_t &mesh ) {
	return mesh.valid && mesh.renderable && mesh.vertices.Num( ) > 0 && mesh.vertices.Num( ) <= 4096 &&
		   mesh.indices.Num( ) > 0 && mesh.indices.Num( ) <= 16384 && mesh.indices.Num( ) % 3 == 0;
}

static uint64_t CheckTaggedWeaponMeshes( const surfaceMesh_t *meshes, int count, uint64_t &vertices ) {
	vertices = 0;
	if ( meshes == NULL || count < 1 || count > 16 ) {
		return 0;
	}
	uint64_t indices = 0;
	for ( int i = 0; i < count; ++i ) {
		if ( !CheckTaggedWeaponMesh( meshes[ i ] ) ) {
			return 0;
		}
		vertices += meshes[ i ].vertices.Num( );
		indices += meshes[ i ].indices.Num( );
	}
	return vertices + indices;
}

static bool WriteMd5TaggedWeaponSurface( md5Writer_t &out, const surfaceMesh_t &mesh, const char *material, int joint,
										 const bspSettings_t &limits ) {
	if ( !out.Print( false, "mesh {\nshader \"%s\"\nnumverts %d\n", material, mesh.vertices.Num( ) ) ) {
		return false;
	}
	for ( int index = 0; index < mesh.vertices.Num( ); ++index ) {
		const meshVertex_t &vertex = mesh.vertices[ index ];
		if ( ( limits.cancelled != NULL && limits.cancelled( limits.context ) ) ||
			 !out.Print( true, "vert %d ( %.9g %.9g ) %d 1\n", index, double( vertex.st[ 0 ] ),
						 double( vertex.st[ 1 ] ), index ) ) {
			return false;
		}
	}
	if ( !out.Print( false, "numtris %d\n", mesh.indices.Num( ) / 3 ) ) {
		return false;
	}
	for ( int index = 0; index < mesh.indices.Num( ); index += 3 ) {
		if ( !out.Print( false, "tri %d %d %d %d\n", index / 3, mesh.indices[ index ], mesh.indices[ index + 1 ],
						 mesh.indices[ index + 2 ] ) ) {
			return false;
		}
	}
	if ( !out.Print( false, "numweights %d\n", mesh.vertices.Num( ) ) ) {
		return false;
	}
	for ( int index = 0; index < mesh.vertices.Num( ); ++index ) {
		const meshVertex_t &vertex = mesh.vertices[ index ];
		if ( !out.Print( true, "weight %d %d 1 ( %.9g %.9g %.9g )\n", index, joint, double( vertex.xyz[ 0 ] ),
						 double( vertex.xyz[ 1 ] ), double( vertex.xyz[ 2 ] ) ) ) {
			return false;
		}
	}
	return out.Print( false, "}\n" );
}

bool WriteMd5TaggedWeaponMesh( idFile &file, const surfaceMesh_t *meshes, int meshCount, const char *const *materials,
							   const md3TagPose_t &weapon, const md3TagPose_t &flash, const bspSettings_t &limits,
							   const md3WeaponPart_t *parts, int partCount ) {
	uint64_t	   vertices;
	const uint64_t references = CheckTaggedWeaponMeshes( meshes, meshCount, vertices );
	if ( references == 0 || references > limits.maximumReferences || materials == NULL || partCount < 0 ||
		 partCount >= meshCount || ( partCount > 0 && parts == NULL ) ) {
		return false;
	}
	for ( int i = 0; i < meshCount; ++i ) {
		if ( materials[ i ] == NULL || materials[ i ][ 0 ] == '\0' ) {
			return false;
		}
	}
	md5Writer_t out( file );
	if ( !out.Print( false,
					 "MD5Version 10\ncommandline \"\"\nnumJoints %d\nnumMeshes %d\njoints {\n"
					 "\"origin\" -1 ( 0 0 0 ) ( 0 0 0 )\n\"tag_weapon\" 0 ",
					 3 + partCount, meshCount ) ||
		 !WriteMd5Pose( out, Md5FromMd3Tag( weapon ), true ) || !out.Print( false, "\"tag_flash\" 1 " ) ||
		 !WriteMd5Pose( out, Compose( Md5FromMd3Tag( weapon ), Md5FromMd3Tag( flash ) ), true ) ) {
		return false;
	}
	for ( int part = 0; part < partCount; ++part ) {
		if ( !out.Print( false, "\"%s\" 0 ", parts[ part ].joint ) ||
			 !WriteMd5Pose( out, Md5FromMd3Tag( parts[ part ].poses[ 0 ] ), true ) ) {
			return false;
		}
	}
	if ( !out.Print( false, "}\n" ) ) {
		return false;
	}
	for ( int i = 0; i < meshCount; ++i ) {
		const int part	= i - ( meshCount - partCount );
		const int joint = part < 0 ? 1 : 3 + part;
		if ( !WriteMd5TaggedWeaponSurface( out, meshes[ i ], materials[ i ], joint, limits ) ) {
			return false;
		}
	}
	return true;
}

static bool WriteMd5WeaponFrameBounds( md5Writer_t &out, const surfaceMesh_t *meshes, int meshCount,
									   const md5Transform_t &weapon, const md3WeaponPart_t *parts, int partCount,
									   int frame ) {
	double low[ 3 ]	 = { };
	double high[ 3 ] = { };
	for ( int meshIndex = 0; meshIndex < meshCount; ++meshIndex ) {
		const surfaceMesh_t &mesh = meshes[ meshIndex ];
		const int			 part	   = meshIndex - ( meshCount - partCount );
		const md5Transform_t transform = part < 0 ? weapon : Md5FromMd3Tag( parts[ part ].poses[ frame ] );
		for ( int index = 0; index < mesh.vertices.Num( ); ++index ) {
			const meshVertex_t &vertex = mesh.vertices[ index ];
			for ( int row = 0; row < 3; ++row ) {
				double value = transform.origin[ row ];
				for ( int col = 0; col < 3; ++col ) {
					value += transform.axis[ row ][ col ] * vertex.xyz[ col ];
				}
				if ( ( meshIndex == 0 && index == 0 ) || value < low[ row ] ) {
					low[ row ] = value;
				}
				if ( ( meshIndex == 0 && index == 0 ) || value > high[ row ] ) {
					high[ row ] = value;
				}
			}
		}
	}

	return out.Print( true, "( %.9g %.9g %.9g ) ( %.9g %.9g %.9g )\n", low[ 0 ] - 0.01, low[ 1 ] - 0.01,
					  low[ 2 ] - 0.01, high[ 0 ] + 0.01, high[ 1 ] + 0.01, high[ 2 ] + 0.01 );
}

bool WriteMd5TaggedWeaponAnim( idFile &file, const surfaceMesh_t *meshes, int meshCount, const md3TagPose_t *weapon,
							   int count, const md3TagPose_t &flash, int frameRate, const bspSettings_t &limits,
							   const md3WeaponPart_t *parts, int partCount ) {
	uint64_t vertices;
	if ( CheckTaggedWeaponMeshes( meshes, meshCount, vertices ) == 0 || weapon == NULL || count < 1 || count > 64 ||
		 frameRate < 1 || frameRate > 120 || uint64_t( count ) * vertices > limits.maximumReferences || partCount < 0 ||
		 partCount >= meshCount || ( partCount > 0 && parts == NULL ) ) {
		return false;
	}
	md5Writer_t out( file );
	if ( !out.Print( false,
					 "MD5Version 10\ncommandline \"\"\nnumFrames %d\nnumJoints %d\nframeRate %d\n"
					 "numAnimatedComponents %d\nhierarchy {\n\"origin\" -1 0 0\n\"tag_weapon\" 0 63 0\n"
					 "\"tag_flash\" 1 0 6\n",
					 count, 3 + partCount, frameRate, 6 * ( 1 + partCount ) ) ) {
		return false;
	}
	for ( int part = 0; part < partCount; ++part ) {
		if ( !out.Print( false, "\"%s\" 0 63 %d\n", parts[ part ].joint, 6 * ( 1 + part ) ) ) {
			return false;
		}
	}
	if ( !out.Print( false, "}\nbounds {\n" ) ) {
		return false;
	}
	for ( int frame = 0; frame < count; ++frame ) {
		if ( ( limits.cancelled != NULL && limits.cancelled( limits.context ) ) ||
			 !WriteMd5WeaponFrameBounds( out, meshes, meshCount, Md5FromMd3Tag( weapon[ frame ] ), parts, partCount,
										 frame ) ) {
			return false;
		}
	}
	if ( !out.Print( false, "}\nbaseframe {\n( 0 0 0 ) ( 0 0 0 )\n" ) ||
		 !WriteMd5Pose( out, Md5FromMd3Tag( weapon[ 0 ] ), true ) ||
		 !WriteMd5Pose( out, Md5FromMd3Tag( flash ), true ) ) {
		return false;
	}
	for ( int part = 0; part < partCount; ++part ) {
		if ( !WriteMd5Pose( out, Md5FromMd3Tag( parts[ part ].poses[ 0 ] ), true ) ) {
			return false;
		}
	}
	if ( !out.Print( false, "}\n" ) ) {
		return false;
	}
	for ( int frame = 0; frame < count; ++frame ) {
		if ( !out.Print( false, "frame %d {\n", frame ) ||
			 !WriteMd5Pose( out, Md5FromMd3Tag( weapon[ frame ] ), false ) ) {
			return false;
		}
		for ( int part = 0; part < partCount; ++part ) {
			if ( !WriteMd5Pose( out, Md5FromMd3Tag( parts[ part ].poses[ frame ] ), false ) ) {
				return false;
			}
		}
		if ( !out.Print( false, "}\n" ) ) {
			return false;
		}
	}
	return true;
}

} // namespace q3converter
