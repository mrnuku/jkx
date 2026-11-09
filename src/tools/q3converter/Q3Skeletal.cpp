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

} // namespace q3converter
