// Copyright (C) 2026 JKX
#include "Q3Md3.h"
#include "../../idlib/Endian.h"
#include <math.h>
#include <string.h>

namespace q3converter {

static const uint32_t MD3_MAGIC		   = 0x33504449;
static const uint32_t MD3_HEADER_BYTES = 108;

struct md3Span_t {
	uint32_t start;
	uint64_t bytes;
};

static uint32_t Md3Unsigned( const unsigned char *p ) {
	return ReadLittleUInt32( p );
}

static float Md3Float( const unsigned char *p ) {
	return ReadLittleFloat32( p );
}

static bool Md3Spans( const md3Span_t *spans, int count, uint32_t end ) {
	for ( int i = 0; i < count; ++i ) {
		const md3Span_t &span = spans[ i ];
		if ( span.start < MD3_HEADER_BYTES || span.start > end || span.bytes > end - span.start ) {
			return false;
		}
		for ( int prior = 0; prior < i; ++prior ) {
			const md3Span_t &other = spans[ prior ];
			if ( span.bytes != 0 && other.bytes != 0 && span.start < other.start + other.bytes &&
				 other.start < span.start + span.bytes ) {
				return false;
			}
		}
	}
	return true;
}

static bool Md3Cancelled( const bspSettings_t &limits ) {
	return limits.cancelled != NULL && limits.cancelled( limits.context );
}

static float Md3Sine( unsigned int index ) {
	return sinf( float( index & 1023 ) * ( 6.2831853071795864769f / 1023.0f ) );
}

static bool Md3ReadMesh( const unsigned char *surface, const md3Span_t spans[ 4 ], int vertices, int indices,
						 const bspSettings_t &limits, surfaceMesh_t &mesh ) {
	const unsigned char *name		= surface + spans[ 1 ].start;
	const unsigned char *terminator = static_cast<const unsigned char *>( memchr( name, 0, 64 ) );
	if ( terminator == NULL || terminator == name ) {
		return false;
	}
	memcpy( mesh.shader.name, name, terminator - name );
	mesh.shader.name[ terminator - name ] = '\0';
	mesh.vertices.SetNum( vertices );
	mesh.indices.SetNum( indices );
	for ( int vertex = 0; vertex < vertices; ++vertex ) {
		if ( ( vertex & 255 ) == 0 && Md3Cancelled( limits ) ) {
			return false;
		}
		const unsigned char *xyz = surface + spans[ 3 ].start + vertex * 8;
		const unsigned char *uv	 = surface + spans[ 2 ].start + vertex * 8;
		meshVertex_t		&out = mesh.vertices[ vertex ];
		out						 = meshVertex_t( );
		for ( int axis = 0; axis < 3; ++axis ) {
			const int bits	= ReadLittleUInt16( xyz + axis * 2 );
			out.xyz[ axis ] = float( bits >= 32768 ? bits - 65536 : bits ) / 64.0f;
		}
		const unsigned int longitude = unsigned( xyz[ 6 ] ) * 4;
		const unsigned int latitude	 = unsigned( xyz[ 7 ] ) * 4;
		out.normal[ 0 ]				 = Md3Sine( latitude + 256 ) * Md3Sine( longitude );
		out.normal[ 1 ]				 = Md3Sine( latitude ) * Md3Sine( longitude );
		out.normal[ 2 ]				 = Md3Sine( longitude + 256 );
		for ( int axis = 0; axis < 2; ++axis ) {
			out.st[ axis ] = Md3Float( uv + axis * 4 );
			if ( !bspView_t::FloatIsFinite( out.st[ axis ] ) ) {
				return false;
			}
		}
		for ( int channel = 0; channel < 4; ++channel ) {
			out.color[ 0 ][ channel ] = 1;
		}
	}
	for ( int index = 0; index < indices; ++index ) {
		if ( ( index & 255 ) == 0 && Md3Cancelled( limits ) ) {
			return false;
		}
		const uint32_t vertex = Md3Unsigned( surface + spans[ 0 ].start + index * 4 );
		if ( vertex >= uint32_t( vertices ) ) {
			return false;
		}
		mesh.indices[ index ] = int( vertex );
	}
	mesh.renderable = true;
	mesh.valid		= true;
	return true;
}

int Md3DeclaredFrames( const unsigned char *bytes, int length ) {
	if ( bytes == NULL || length < int( MD3_HEADER_BYTES ) || length > 64 * 1024 * 1024 ||
		 Md3Unsigned( bytes ) != MD3_MAGIC || Md3Unsigned( bytes + 4 ) != 15 ) {
		return 0;
	}
	const uint32_t frames = Md3Unsigned( bytes + 76 );
	return frames <= 1024 ? int( frames ) : 0;
}

bool ReadStaticMd3( const unsigned char *bytes, int length, const bspSettings_t &limits, idList<surfaceMesh_t> &meshes,
					int *frameCount ) {
	meshes.Clear( );
	const uint32_t frames = Md3DeclaredFrames( bytes, length );
	if ( frames == 0 || ( !frameCount && frames != 1 ) || Md3Cancelled( limits ) ) {
		return false;
	}
	const uint32_t	tags	   = Md3Unsigned( bytes + 80 );
	const uint32_t	surfaces   = Md3Unsigned( bytes + 84 );
	const uint32_t	end		   = Md3Unsigned( bytes + 104 );
	uint32_t		offset	   = Md3Unsigned( bytes + 100 );
	const md3Span_t spans[ 3 ] = { { Md3Unsigned( bytes + 92 ), frames * 56 },
								   { Md3Unsigned( bytes + 96 ), uint64_t( tags ) * frames * 112 },
								   { offset, end >= offset ? end - offset : 0 } };
	uint64_t		memory	   = uint64_t( length ) + uint64_t( surfaces ) * sizeof( surfaceMesh_t );
	if ( tags > 1024 || surfaces == 0 || surfaces > 1024 || end != uint32_t( length ) || !Md3Spans( spans, 3, end ) ||
		 memory > limits.memoryLimit ) {
		return false;
	}
	idList<surfaceMesh_t> staged;
	staged.SetNum( int( surfaces ) );
	uint64_t work = limits.maximumReferences;
	for ( uint32_t i = 0; i < surfaces; ++i ) {
		if ( end - offset < MD3_HEADER_BYTES || Md3Cancelled( limits ) ) {
			return false;
		}
		const unsigned char *surface	 = bytes + offset;
		const uint32_t		 size		 = Md3Unsigned( surface + 104 );
		const uint32_t		 vertices	 = Md3Unsigned( surface + 80 );
		const uint32_t		 triangles	 = Md3Unsigned( surface + 84 );
		const md3Span_t		 blocks[ 4 ] = { { Md3Unsigned( surface + 88 ), uint64_t( triangles ) * 12 },
											 { Md3Unsigned( surface + 92 ), 68 },
											 { Md3Unsigned( surface + 96 ), uint64_t( vertices ) * 8 },
											 { Md3Unsigned( surface + 100 ), uint64_t( vertices ) * frames * 8 } };
		const uint64_t		 references	 = 1 + uint64_t( vertices ) + uint64_t( triangles ) * 3;
		const uint64_t		 required =
			uint64_t( vertices ) * sizeof( meshVertex_t ) + uint64_t( triangles ) * 3 * sizeof( int );
		if ( Md3Unsigned( surface ) != MD3_MAGIC || Md3Unsigned( surface + 72 ) != frames ||
			 Md3Unsigned( surface + 76 ) != 1 || vertices == 0 || vertices > 65536 || triangles == 0 ||
			 triangles > 131072 || size > end - offset || !Md3Spans( blocks, 4, size ) || references > work ||
			 required > limits.memoryLimit - memory ) {
			return false;
		}
		if ( !Md3ReadMesh( surface, blocks, int( vertices ), int( triangles * 3 ), limits, staged[ int( i ) ] ) ) {
			return false;
		}
		offset += size;
		work -= references;
		memory += required;
	}
	if ( offset != end ) {
		return false;
	}
	meshes.Swap( staged );
	if ( frameCount ) {
		*frameCount = int( frames );
	}
	return true;
}

static float Md3TagDot( const float left[ 3 ], const float right[ 3 ] ) {
	return left[ 0 ] * right[ 0 ] + left[ 1 ] * right[ 1 ] + left[ 2 ] * right[ 2 ];
}

// CG_Item and CG_General scale animated models, including their tags.
// Bake the uniform scale here to keep runtime axes orthonormal.
static bool ShrinkMd3Points( unsigned char *data, uint32_t length, uint32_t offset, uint64_t count, uint32_t stride,
							 uint32_t first, uint32_t components, float scale ) {
	if ( offset > length || count > ( length - offset ) / stride ) {
		return false;
	}
	for ( uint64_t i = 0; i < count; ++i ) {
		for ( uint32_t j = 0; j < components; ++j ) {
			unsigned char *p	 = data + offset + i * stride + first + j * 4;
			const float	   value = Md3Float( p ) * scale;
			if ( !isfinite( value ) ) {
				return false;
			}
			uint32_t bits;
			memcpy( &bits, &value, sizeof( bits ) );
			for ( int k = 0; k < 4; ++k ) {
				p[ k ] = static_cast<unsigned char>( bits >> ( k * 8 ) );
			}
		}
	}
	return true;
}

bool BindMd3Frames( idList<unsigned char> &bytes, const idList<const char *> &materials, float scale ) {
	if ( bytes.Num( ) < 108 || Md3Unsigned( bytes.Ptr( ) + 84 ) != uint32_t( materials.Num( ) ) ) {
		return false;
	}
	uint32_t	   offset = Md3Unsigned( bytes.Ptr( ) + 100 );
	const uint32_t length = uint32_t( bytes.Num( ) );
	const uint32_t frames = Md3Unsigned( bytes.Ptr( ) + 76 );
	if ( scale != 1.0f ) {
		const uint32_t tags = Md3Unsigned( bytes.Ptr( ) + 80 );
		if ( !( scale > 0 && scale <= 1024 ) || !frames || frames > length / 56 ||
			 !ShrinkMd3Points( bytes.Ptr( ), length, Md3Unsigned( bytes.Ptr( ) + 92 ), frames, 56, 0, 10, scale ) ||
			 !ShrinkMd3Points( bytes.Ptr( ), length, Md3Unsigned( bytes.Ptr( ) + 96 ), uint64_t( frames ) * tags, 112,
							   64, 3, scale ) ) {
			return false;
		}
	}
	for ( int i = 0; i < materials.Num( ); ++i ) {
		if ( offset > length - 108 || !materials[ i ] || !materials[ i ][ 0 ] || strlen( materials[ i ] ) >= 64 ) {
			return false;
		}
		unsigned char *surface = bytes.Ptr( ) + offset;
		const uint32_t size	   = Md3Unsigned( surface + 104 );
		const uint32_t shader  = Md3Unsigned( surface + 92 );
		if ( size > length - offset || shader < 108 || shader > size || size - shader < 68 ) {
			return false;
		}
		if ( scale != 1.0f ) {
			const uint32_t xyz	 = Md3Unsigned( surface + 100 );
			const uint64_t count = uint64_t( frames ) * Md3Unsigned( surface + 80 );
			if ( xyz < 108 || xyz > size || count > ( size - xyz ) / 8 ) {
				return false;
			}
			for ( uint64_t v = 0; v < count; ++v ) {
				for ( int axis = 0; axis < 3; ++axis ) {
					unsigned char *p	  = surface + xyz + v * 8 + axis * 2;
					const int16_t  coord  = static_cast<int16_t>( ReadLittleUInt16( p ) );
					const float	   value  = roundf( coord * scale );
					if ( value < -32768 || value > 32767 ) {
						return false;
					}
					const uint16_t scaled = static_cast<uint16_t>( static_cast<int>( value ) );
					p[ 0 ]				  = static_cast<unsigned char>( scaled );
					p[ 1 ]				  = static_cast<unsigned char>( scaled >> 8 );
				}
			}
		}
		memset( surface + shader, 0, 64 );
		memcpy( surface + shader, materials[ i ], strlen( materials[ i ] ) );
		offset += size;
	}
	return offset == length;
}

static bool ReadMd3TagPose( const unsigned char *bytes, md3TagPose_t &pose ) {
	for ( int axis = 0; axis < 3; ++axis ) {
		pose.origin[ axis ] = Md3Float( bytes + axis * 4 );
		if ( !( pose.origin[ axis ] >= -65536.0f && pose.origin[ axis ] <= 65536.0f ) ) {
			return false;
		}
		for ( int component = 0; component < 3; ++component ) {
			const float value = Md3Float( bytes + 12 + ( axis * 3 + component ) * 4 );
			if ( !( value >= -1.001f && value <= 1.001f ) ) {
				return false;
			}
			pose.axis[ axis ][ component ] = value;
		}
	}
	for ( int axis = 0; axis < 3; ++axis ) {
		for ( int prior = 0; prior <= axis; ++prior ) {
			const float expected = prior == axis ? 1.0f : 0.0f;
			if ( fabsf( Md3TagDot( pose.axis[ axis ], pose.axis[ prior ] ) - expected ) > 0.005f ) {
				return false;
			}
		}
	}
	const float cross[ 3 ] = { pose.axis[ 0 ][ 1 ] * pose.axis[ 1 ][ 2 ] - pose.axis[ 0 ][ 2 ] * pose.axis[ 1 ][ 1 ],
							   pose.axis[ 0 ][ 2 ] * pose.axis[ 1 ][ 0 ] - pose.axis[ 0 ][ 0 ] * pose.axis[ 1 ][ 2 ],
							   pose.axis[ 0 ][ 0 ] * pose.axis[ 1 ][ 1 ] - pose.axis[ 0 ][ 1 ] * pose.axis[ 1 ][ 0 ] };
	return Md3TagDot( cross, pose.axis[ 2 ] ) >= 0.995f;
}

bool TransformStaticMd3( idList<surfaceMesh_t> &meshes, const float ( &scale )[ 3 ], const float ( &axis )[ 3 ][ 3 ],
						 const bspSettings_t &limits, uint64_t &work ) {
	for ( int row = 0; row < 3; ++row ) {
		if ( !( scale[ row ] > 0 && scale[ row ] <= 1024 ) ) {
			return false;
		}
		for ( int previous = 0; previous <= row; ++previous ) {
			const float dot = axis[ row ][ 0 ] * axis[ previous ][ 0 ] + axis[ row ][ 1 ] * axis[ previous ][ 1 ] +
							  axis[ row ][ 2 ] * axis[ previous ][ 2 ];
			if ( !( fabsf( dot - ( row == previous ? 1.0f : 0.0f ) ) < 0.0001f ) ) {
				return false;
			}
		}
	}
	const float determinant = axis[ 0 ][ 0 ] * ( axis[ 1 ][ 1 ] * axis[ 2 ][ 2 ] - axis[ 1 ][ 2 ] * axis[ 2 ][ 1 ] ) +
							  axis[ 0 ][ 1 ] * ( axis[ 1 ][ 2 ] * axis[ 2 ][ 0 ] - axis[ 1 ][ 0 ] * axis[ 2 ][ 2 ] ) +
							  axis[ 0 ][ 2 ] * ( axis[ 1 ][ 0 ] * axis[ 2 ][ 1 ] - axis[ 1 ][ 1 ] * axis[ 2 ][ 0 ] );
	if ( !( determinant > 0 ) ) {
		return false;
	}
	uint64_t count = 0;
	for ( int i = 0; i < meshes.Num( ); ++i ) {
		count += uint64_t( meshes[ i ].vertices.Num( ) );
	}
	if ( count == 0 || count > work ) {
		return false;
	}
	for ( int i = 0; i < meshes.Num( ); ++i ) {
		surfaceMesh_t &mesh = meshes[ i ];
		for ( int j = 0; j < mesh.vertices.Num( ); ++j ) {
			if ( ( j & 1023 ) == 0 && Md3Cancelled( limits ) ) {
				meshes.Clear( );
				return false;
			}
			meshVertex_t &vertex		= mesh.vertices[ j ];
			double		  normal[ 3 ]	= { 0, 0, 0 };
			float		  position[ 3 ] = { 0, 0, 0 };
			for ( int column = 0; column < 3; ++column ) {
				for ( int row = 0; row < 3; ++row ) {
					position[ column ] += vertex.xyz[ row ] * scale[ row ] * axis[ row ][ column ];
					normal[ column ] += double( vertex.normal[ row ] ) / scale[ row ] * axis[ row ][ column ];
				}
			}
			const double length =
				sqrt( normal[ 0 ] * normal[ 0 ] + normal[ 1 ] * normal[ 1 ] + normal[ 2 ] * normal[ 2 ] );
			if ( !( length > 0 ) || !bspView_t::FloatIsFinite( position[ 0 ] ) ||
				 !bspView_t::FloatIsFinite( position[ 1 ] ) || !bspView_t::FloatIsFinite( position[ 2 ] ) ) {
				meshes.Clear( );
				return false;
			}
			for ( int component = 0; component < 3; ++component ) {
				vertex.xyz[ component ]	   = position[ component ];
				vertex.normal[ component ] = float( normal[ component ] / length );
			}
		}
	}
	work -= count;
	return true;
}

bool ReadMd3TagTrack( const unsigned char *bytes, int length, const char *name, bool tagOnly,
					  const bspSettings_t &limits, idList<md3TagPose_t> &poses ) {
	poses.Clear( );
	if ( bytes == NULL || name == NULL || name[ 0 ] == '\0' || strlen( name ) >= 64 ||
		 length < int( MD3_HEADER_BYTES ) || length > 64 * 1024 * 1024 || Md3Unsigned( bytes ) != MD3_MAGIC ||
		 Md3Unsigned( bytes + 4 ) != 15 ) {
		return false;
	}
	const uint32_t	frames		 = Md3Unsigned( bytes + 76 );
	const uint32_t	tags		 = Md3Unsigned( bytes + 80 );
	const uint32_t	surfaces	 = Md3Unsigned( bytes + 84 );
	const uint32_t	end			 = Md3Unsigned( bytes + 104 );
	const uint32_t	surfaceStart = Md3Unsigned( bytes + 100 );
	const uint32_t	tagStart	 = Md3Unsigned( bytes + 96 );
	const uint64_t	records		 = uint64_t( frames ) * tags;
	const md3Span_t spans[ 3 ]	 = { { Md3Unsigned( bytes + 92 ), uint64_t( frames ) * 56 },
									 { tagStart, records * 112 },
									 { surfaceStart, end >= surfaceStart ? end - surfaceStart : 0 } };
	if ( frames == 0 || frames > 1024 || tags == 0 || tags > 128 || end != uint32_t( length ) ||
		 ( tagOnly && ( surfaces != 0 || surfaceStart != end ) ) || !Md3Spans( spans, 3, end ) ||
		 uint64_t( length ) + uint64_t( frames ) * sizeof( md3TagPose_t ) > limits.memoryLimit ||
		 records > limits.maximumReferences || Md3Cancelled( limits ) ) {
		return false;
	}
	idList<md3TagPose_t> staged;
	staged.SetNum( int( frames ) );
	int selected = -1;
	for ( uint32_t frame = 0; frame < frames; ++frame ) {
		if ( Md3Cancelled( limits ) ) {
			return false;
		}
		int found = -1;
		for ( uint32_t tag = 0; tag < tags; ++tag ) {
			const char *record = reinterpret_cast<const char *>( bytes + tagStart + ( frame * tags + tag ) * 112 );
			if ( memchr( record, 0, 64 ) == NULL ) {
				return false;
			}
			if ( strcmp( record, name ) == 0 ) {
				if ( found >= 0 || !ReadMd3TagPose( reinterpret_cast<const unsigned char *>( record + 64 ),
													staged[ int( frame ) ] ) ) {
					return false;
				}
				found = int( tag );
			}
		}
		if ( found < 0 || ( frame != 0 && found != selected ) ) {
			return false;
		}
		selected = found;
	}
	poses.Swap( staged );
	return true;
}

} // namespace q3converter
