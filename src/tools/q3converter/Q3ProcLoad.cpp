// Copyright (C) 2026 JKX
#include "Q3Proc.h"
#include "../../idlib/Lexer.h"
#include "../../renderer/RenderWorld.h"

namespace q3converter {

class procAreaReader_t {
public:
	procAreaReader_t( const char *text, int length, const bspSettings_t &limits, procAreaDiagnostic_t &diagnostic )
		: lexer( text, length, "native PROC",
				 LEXFL_NOFATALERRORS | LEXFL_NOERRORS | LEXFL_NOWARNINGS | LEXFL_NOSTRINGCONCAT |
					 LEXFL_NOSTRINGESCAPECHARS ),
		  limits( limits ), diagnostic( diagnostic ), remainingWork( limits.maximumReferences - uint64_t( length ) ) {
	}

	bool ReadTree( uint32_t expectedMapCRC, procAreaView_t &out, idList<procAreaBounds_t> *bounds );

private:
	bool Read( idToken &token );
	bool Expect( const char *text );
	bool Unsigned( uint32_t &value );
	bool Signed( int &value );
	bool SkipBlock( );
	bool ReadModelBounds( procAreaBounds_t &bounds );
	bool Fail( procAreaError_t error );

	idLexer				  lexer;
	const bspSettings_t	 &limits;
	procAreaDiagnostic_t &diagnostic;
	uint64_t			  remainingWork;
	unsigned int		  tokens = 0;
};

bool procAreaReader_t::Fail( procAreaError_t error ) {
	if ( diagnostic.error == PROC_AREA_OK ) {
		diagnostic.error = error;
	}
	return false;
}

bool procAreaReader_t::Read( idToken &token ) {
	if ( ( tokens++ & 255 ) == 0 && limits.cancelled != NULL && limits.cancelled( limits.context ) ) {
		return Fail( PROC_AREA_CANCELLED );
	}
	if ( !lexer.ReadToken( &token ) ) {
		if ( lexer.HadError( ) ) {
			return Fail( PROC_AREA_BAD_FILE );
		}
		return false;
	}
	return true;
}

bool procAreaReader_t::Expect( const char *text ) {
	idToken token;
	return Read( token ) && token == text;
}

bool procAreaReader_t::Unsigned( uint32_t &value ) {
	idToken token;
	if ( !Read( token ) || token.type != TT_NUMBER || token.Length( ) > 10 ) {
		return false;
	}
	uint32_t parsed = 0;
	for ( int i = 0; i < token.Length( ); ++i ) {
		if ( token[ i ] < '0' || token[ i ] > '9' ) {
			return false;
		}
		const uint32_t digit = uint32_t( token[ i ] - '0' );
		if ( parsed > ( UINT32_MAX - digit ) / 10 ) {
			return false;
		}
		parsed = parsed * 10 + digit;
	}
	value = parsed;
	return true;
}

bool procAreaReader_t::Signed( int &value ) {
	const bool negative = lexer.CheckTokenString( "-" );
	uint32_t   magnitude;
	if ( !Unsigned( magnitude ) || magnitude > uint32_t( procAreaView_t::MAX_NODES ) ) {
		return false;
	}
	value = negative ? -int( magnitude ) : int( magnitude );
	return true;
}

bool procAreaReader_t::SkipBlock( ) {
	int		depth = 1;
	idToken token;
	while ( Read( token ) ) {
		if ( token.type != TT_PUNCTUATION ) {
			continue;
		}
		if ( token == "{" && ++depth > 8 ) {
			return false;
		}
		if ( token == "}" && --depth == 0 ) {
			return true;
		}
	}
	return false;
}

bool procAreaReader_t::ReadModelBounds( procAreaBounds_t &bounds ) {
	uint32_t surfaces;
	if ( !Unsigned( surfaces ) || surfaces > 65536 ) {
		return false;
	}
	if ( !lexer.PeekTokenString( "{" ) && !lexer.PeekTokenString( "}" ) ) {
		int sky;
		if ( !Signed( sky ) ) {
			return false;
		}
	}
	for ( uint32_t surface = 0; surface < surfaces; ++surface ) {
		idToken	 material;
		uint32_t vertices;
		uint32_t indices;
		if ( !Expect( "{" ) || !Read( material ) || material.type != TT_STRING || !Unsigned( vertices ) ||
			 vertices > ( 1u << 20 ) || !Unsigned( indices ) || indices > ( 1u << 24 ) || indices % 3 != 0 ) {
			return false;
		}
		for ( uint32_t vertex = 0; vertex < vertices; ++vertex ) {
			if ( ( vertex & 255 ) == 0 && limits.cancelled != NULL && limits.cancelled( limits.context ) ) {
				return Fail( PROC_AREA_CANCELLED );
			}
			float	  values[ 12 ];
			const int count = lexer.Parse1DMatrixOpenEnded( 12, values );
			if ( ( count != 8 && count != 12 ) || lexer.HadError( ) || !bounds.AddVertex( values ) ) {
				return false;
			}
		}
		for ( uint32_t index = 0; index < indices; ++index ) {
			uint32_t vertex;
			if ( !Unsigned( vertex ) || vertex >= vertices ) {
				return false;
			}
		}
		if ( !Expect( "}" ) ) {
			return false;
		}
	}
	return Expect( "}" );
}

bool procAreaReader_t::ReadTree( uint32_t expectedMapCRC, procAreaView_t &out, idList<procAreaBounds_t> *bounds ) {
	uint32_t storedCRC;
	if ( !Expect( PROC_FILE_ID ) || !Expect( PROC_FILEVERSION ) || !Unsigned( storedCRC ) ) {
		return Fail( PROC_AREA_BAD_HEADER );
	}
	if ( storedCRC != expectedMapCRC ) {
		return Fail( PROC_AREA_STALE_GEOMETRY );
	}
	int					   areaCount		 = 0;
	bool				   hasAreaZeroModel	 = false;
	bool				   hasOtherAreaModel = false;
	idList<procAreaNode_t> nodes;
	idList<procAreaBounds_t> modelBounds;
	bool					 modelsSeen[ procAreaView_t::MAX_AREAS ] = { };
	int						 modelsCount							 = 0;
	if ( bounds != NULL ) {
		modelBounds.Resize( procAreaView_t::MAX_AREAS );
	}
	idToken				   token;
	while ( Read( token ) ) {
		const bool isAreaSection = token == "interAreaPortals";
		const bool isNodeSection = token == "nodes";
		if ( token.type != TT_NAME ||
			 ( !isAreaSection && !isNodeSection && token != "model" && token != "shadowModel" ) || !Expect( "{" ) ) {
			return Fail( PROC_AREA_BAD_FILE );
		}
		if ( isAreaSection ) {
			int portalCount;
			if ( areaCount != 0 || !Signed( areaCount ) || areaCount < 1 || areaCount > procAreaView_t::MAX_AREAS ||
				 !Signed( portalCount ) || portalCount < 0 ) {
				return Fail( PROC_AREA_BAD_FILE );
			}
		}
		if ( token == "model" ) {
			idToken name;
			if ( !Read( name ) || name.type != TT_STRING ) {
				return Fail( PROC_AREA_BAD_FILE );
			}
			if ( bounds != NULL && name.Length( ) > 5 && name.Cmpn( "_area", 5 ) == 0 && name[ 5 ] >= '0' &&
				 name[ 5 ] <= '9' ) {
				int area = 0;
				for ( int i = 5; i < name.Length( ); ++i ) {
					if ( name[ i ] < '0' || name[ i ] > '9' ) {
						return Fail( PROC_AREA_BAD_FILE );
					}
					area = area * 10 + name[ i ] - '0';
					if ( area >= procAreaView_t::MAX_AREAS ) {
						return Fail( PROC_AREA_BAD_FILE );
					}
				}
				if ( ( name[ 5 ] == '0' && name.Length( ) != 6 ) || modelsSeen[ area ] ) {
					return Fail( PROC_AREA_BAD_FILE );
				}
				if ( modelBounds.Num( ) <= area ) {
					modelBounds.SetNum( area + 1, false );
				}
				modelBounds[ area ] = procAreaBounds_t( );
				if ( !ReadModelBounds( modelBounds[ area ] ) ) {
					return Fail( PROC_AREA_BAD_FILE );
				}
				modelsSeen[ area ] = true;
				++modelsCount;
				hasAreaZeroModel |= area == 0;
				hasOtherAreaModel |= area != 0;
				continue;
			}
			if ( name == "_area0" ) {
				hasAreaZeroModel = true;
			} else if ( name.Length( ) > 5 && name.Cmpn( "_area", 5 ) == 0 && name[ 5 ] >= '0' && name[ 5 ] <= '9' ) {
				hasOtherAreaModel = true;
			}
		}
		if ( !isNodeSection ) {
			if ( !SkipBlock( ) ) {
				return Fail( PROC_AREA_BAD_FILE );
			}
			continue;
		}
		int count;
		if ( nodes.Num( ) != 0 || areaCount == 0 || !Signed( count ) || count < 0 ||
			 count > procAreaView_t::MAX_NODES || ( count == 0 && areaCount != 1 ) ) {
			return Fail( PROC_AREA_BAD_TREE );
		}
		// dmap serializes one explicit leaf record even when its node count is zero.
		const bool singleLeaf = count == 0;
		if ( singleLeaf ) {
			count = 1;
		}
		if ( uint64_t( count ) * ( sizeof( procAreaNode_t ) + sizeof( int ) ) > limits.memoryLimit ) {
			return Fail( PROC_AREA_MEMORY_LIMIT );
		}
		nodes.SetNum( count );
		for ( int i = 0; i < count; ++i ) {
			diagnostic.sourceNode = i;
			procAreaNode_t &node  = nodes[ i ];
			if ( !lexer.Parse1DMatrix( 4, node.plane ) || !Signed( node.children[ 0 ] ) ||
				 !Signed( node.children[ 1 ] ) || lexer.HadError( ) ) {
				return Fail( PROC_AREA_BAD_TREE );
			}
		}
		if ( singleLeaf &&
			 ( nodes[ 0 ].plane[ 0 ] != 0 || nodes[ 0 ].plane[ 1 ] != 0 || nodes[ 0 ].plane[ 2 ] != 0 ||
			   nodes[ 0 ].plane[ 3 ] != 0 || nodes[ 0 ].children[ 0 ] != -1 || nodes[ 0 ].children[ 1 ] != -1 ) ) {
			return Fail( PROC_AREA_BAD_TREE );
		}
		if ( !Expect( "}" ) ) {
			return Fail( PROC_AREA_BAD_TREE );
		}
	}
	if ( diagnostic.error != PROC_AREA_OK ) {
		return false;
	}
	// dmap omits the portal and node sections for a one-area world.
	if ( areaCount == 0 && nodes.Num( ) == 0 && hasAreaZeroModel && !hasOtherAreaModel ) {
		const procAreaNode_t leaf = { { 0, 0, 0, 0 }, { -1, -1 } };
		nodes.Append( leaf );
		areaCount = 1;
	}
	if ( bounds != NULL && ( modelBounds.Num( ) != areaCount || modelsCount != areaCount ) ) {
		return Fail( PROC_AREA_BAD_FILE );
	}
	if ( !out.Adopt( nodes, areaCount, limits, remainingWork, diagnostic ) ) {
		return false;
	}
	if ( bounds != NULL ) {
		bounds->Swap( modelBounds );
	}
	return true;
}

bool ReadProcAreas( idFile &file, uint32_t expectedMapCRC, const bspSettings_t &limits, procAreaView_t &out,
					procAreaDiagnostic_t &diagnostic, idList<procAreaBounds_t> *bounds ) {
	out.Clear( );
	if ( bounds != NULL ) {
		bounds->Clear( );
	}
	diagnostic		 = procAreaDiagnostic_t( );
	const int length = file.Length( );
	if ( length <= 0 || length > 128 * 1024 * 1024 ) {
		diagnostic.error = PROC_AREA_BAD_FILE;
		return false;
	}
	// Reserve the source and the lexer's largest possible transient token.
	const uint64_t readerBytes =
		( uint64_t( length ) + 64 ) * 2 +
		( bounds != NULL ? uint64_t( procAreaView_t::MAX_AREAS ) * ( sizeof( procAreaBounds_t ) + sizeof( bool ) )
						 : 0 );
	if ( readerBytes >= limits.memoryLimit ) {
		diagnostic.error = PROC_AREA_MEMORY_LIMIT;
		return false;
	}
	if ( uint64_t( length ) >= limits.maximumReferences ) {
		diagnostic.error = PROC_AREA_WORK_LIMIT;
		return false;
	}
	if ( limits.cancelled != NULL && limits.cancelled( limits.context ) ) {
		diagnostic.error = PROC_AREA_CANCELLED;
		return false;
	}
	idList<char> text;
	text.SetNum( length + 4 );
	if ( file.Read( text.Ptr( ), length ) != length || memchr( text.Ptr( ), 0, length ) != NULL ) {
		diagnostic.error = PROC_AREA_BAD_FILE;
		return false;
	}
	memset( text.Ptr( ) + length, 0, 4 );
	bspSettings_t treeLimits = limits;
	treeLimits.memoryLimit -= size_t( readerBytes );
	procAreaReader_t reader( text.Ptr( ), length, treeLimits, diagnostic );
	return reader.ReadTree( expectedMapCRC, out, bounds );
}

} // namespace q3converter
