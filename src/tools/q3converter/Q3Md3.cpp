#include "Q3Md3.h"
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
	return uint32_t( p[ 0 ] ) | uint32_t( p[ 1 ] ) << 8 | uint32_t( p[ 2 ] ) << 16 | uint32_t( p[ 3 ] ) << 24;
}

static float Md3Float( const unsigned char *p ) {
	const uint32_t bits = Md3Unsigned( p );
	float		   value;
	memcpy( &value, &bits, sizeof( value ) );
	return value;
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
			const int bits	= int( xyz[ axis * 2 ] ) | int( xyz[ axis * 2 + 1 ] ) << 8;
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

bool ReadStaticMd3( const unsigned char *bytes, int length, const bspSettings_t &limits,
					idList<surfaceMesh_t> &meshes ) {
	meshes.Clear( );
	if ( bytes == NULL || length < int( MD3_HEADER_BYTES ) || length > 64 * 1024 * 1024 ||
		 Md3Unsigned( bytes ) != MD3_MAGIC || Md3Unsigned( bytes + 4 ) != 15 || Md3Unsigned( bytes + 76 ) != 1 ||
		 Md3Cancelled( limits ) ) {
		return false;
	}
	const uint32_t	tags	   = Md3Unsigned( bytes + 80 );
	const uint32_t	surfaces   = Md3Unsigned( bytes + 84 );
	const uint32_t	end		   = Md3Unsigned( bytes + 104 );
	uint32_t		offset	   = Md3Unsigned( bytes + 100 );
	const md3Span_t spans[ 3 ] = { { Md3Unsigned( bytes + 92 ), 56 },
								   { Md3Unsigned( bytes + 96 ), uint64_t( tags ) * 112 },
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
											 { Md3Unsigned( surface + 100 ), uint64_t( vertices ) * 8 } };
		const uint64_t		 references	 = 1 + uint64_t( vertices ) + uint64_t( triangles ) * 3;
		const uint64_t		 required =
			uint64_t( vertices ) * sizeof( meshVertex_t ) + uint64_t( triangles ) * 3 * sizeof( int );
		if ( Md3Unsigned( surface ) != MD3_MAGIC || Md3Unsigned( surface + 72 ) != 1 ||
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
	return true;
}

} // namespace q3converter
