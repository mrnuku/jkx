// Copyright (C) 2026 JKX
#include "Q3ShaderLibrary.h"

namespace q3converter {
shaderLibrary_t::~shaderLibrary_t( ) {
	Close( );
}

void shaderLibrary_t::Close( ) {
	files.DeleteContents( true );
	definitions.Clear( );
	valid	   = false;
	duplicates = 0;
}

bool shaderLibrary_t::Fail( libraryError_t error ) {
	diagnostic.error = error;
	Close( );
	return false;
}

bool shaderLibrary_t::Poll( uint64_t work ) {
	if ( settings.shaders.limits.cancelled != NULL &&
		 settings.shaders.limits.cancelled( settings.shaders.limits.context ) ) {
		return Fail( LIBRARY_CANCELLED );
	}
	if ( work > settings.shaders.limits.maximumReferences - diagnostic.references ) {
		return Fail( LIBRARY_WORK_LIMIT );
	}
	diagnostic.references += work;
	return true;
}

static int CompareDefinitions( const libraryDefinition_t *first, const libraryDefinition_t *second ) {
	const int name = strcmp( first->name, second->name );
	if ( name != 0 ) {
		return name;
	}
	return first->file != second->file ? second->file - first->file : first->shader - second->shader;
}

bool shaderLibrary_t::Open( assetSet_t &assets, const librarySettings_t &options ) {
	Close( );
	settings   = options;
	diagnostic = libraryDiagnostic_t( );
	if ( !Poll( ) ) {
		return false;
	}
	idList<assetReference_t> sources;
	if ( assets.MemoryBytes( ) + MemoryBytes( ) + 65536 > settings.shaders.limits.memoryLimit ) {
		return Fail( LIBRARY_MEMORY_LIMIT );
	}
	bspSettings_t listing = settings.shaders.limits;
	listing.memoryLimit -= size_t( MemoryBytes( ) + 65536 );
	listing.maximumReferences -= diagnostic.references;
	if ( !assets.List( "shaders", ".shader", sources, listing ) ) {
		diagnostic.archive = assets.Diagnostic( );
		return Fail( LIBRARY_ARCHIVE_ERROR );
	}
	if ( !Poll( assets.Diagnostic( ).references ) ) {
		return false;
	}
	if ( sources.Num( ) > settings.maximumFiles || settings.maximumDefinitions < 0 ) {
		return Fail( LIBRARY_RECORD_LIMIT );
	}
	const uint64_t fixed = assets.MemoryBytes( ) + uint64_t( sources.NumAllocated( ) ) * sizeof( assetReference_t ) +
						   uint64_t( sources.Num( ) + 16 ) * sizeof( libraryFile_t * ) + 65536;
	if ( fixed + MemoryBytes( ) > settings.shaders.limits.memoryLimit ) {
		return Fail( LIBRARY_MEMORY_LIMIT );
	}
	for ( int i = 0; i < sources.Num( ); ++i ) {
		diagnostic.source = sources[ i ];
		if ( !Poll( ) ) {
			return false;
		}
		uint64_t held = fixed + MemoryBytes( ) + sizeof( libraryFile_t ) + 4096;
		if ( held >= settings.shaders.limits.memoryLimit ) {
			return Fail( LIBRARY_MEMORY_LIMIT );
		}
		libraryFile_t *file = new libraryFile_t;
		file->source		= sources[ i ];
		files.Append( file );
		const uint64_t available = settings.shaders.limits.memoryLimit - held;
		const uint64_t readLimit = available < uint64_t( settings.shaders.maximumInputBytes )
									   ? available
									   : uint64_t( settings.shaders.maximumInputBytes );
		if ( !assets.Read( file->source, file->bytes, readLimit ) ) {
			diagnostic.archive = assets.Diagnostic( );
			return Fail( LIBRARY_ARCHIVE_ERROR );
		}
		shaderSettings_t parser = settings.shaders;
		parser.limits.memoryLimit -= size_t( held );
		parser.limits.maximumReferences -= diagnostic.references;
		if ( !file->view.Open( file->bytes.Ptr( ), file->bytes.Num( ), parser ) ) {
			diagnostic.shader = file->view.Diagnostic( );
			return Fail( LIBRARY_SHADER_ERROR );
		}
		if ( !Poll( file->view.Diagnostic( ).references ) ) {
			return false;
		}
		const int count = file->view.Count( );
		if ( count > settings.maximumDefinitions - definitions.Num( ) ) {
			return Fail( LIBRARY_RECORD_LIMIT );
		}
		// Native list growth temporarily owns both the old and replacement array.
		held = fixed + MemoryBytes( ) + uint64_t( definitions.Num( ) + count + 16 ) * sizeof( libraryDefinition_t );
		if ( held > settings.shaders.limits.memoryLimit ) {
			return Fail( LIBRARY_MEMORY_LIMIT );
		}
		if ( held > diagnostic.peakMemoryBytes ) {
			diagnostic.peakMemoryBytes = held;
		}
		const int first = definitions.Num( );
		if ( first + count > definitions.NumAllocated( ) && !Poll( uint64_t( first + count ) ) ) {
			return false;
		}
		definitions.SetNum( first + count );
		for ( int j = 0; j < count; ++j ) {
			if ( !Poll( ) ) {
				return false;
			}
			libraryDefinition_t definition;
			char				name[ 512 ];
			if ( !file->view.CopyToken( file->view.Shader( j )->nameToken, name, sizeof( name ) ) ||
				 !archiveView_t::Normalize( name, definition.name ) ) {
				return Fail( LIBRARY_BAD_NAME );
			}
			definition.file			 = i;
			definition.shader		 = j;
			definitions[ first + j ] = definition;
		}
	}
	if ( !Poll( uint64_t( definitions.Num( ) ) * 32 ) ) {
		return false;
	}
	definitions.Sort( CompareDefinitions );
	for ( int i = 1; i < definitions.Num( ); ++i ) {
		if ( strcmp( definitions[ i - 1 ].name, definitions[ i ].name ) == 0 ) {
			++duplicates;
		}
	}
	valid = true;
	return true;
}

bool shaderLibrary_t::IsValid( ) const {
	return valid;
}

int shaderLibrary_t::FileCount( ) const {
	return files.Num( );
}

int shaderLibrary_t::Count( ) const {
	return definitions.Num( );
}

int shaderLibrary_t::DuplicateCount( ) const {
	return duplicates;
}

const libraryFile_t *shaderLibrary_t::File( int index ) const {
	return index >= 0 && index < files.Num( ) ? files[ index ] : NULL;
}

const libraryDefinition_t *shaderLibrary_t::Definition( int index ) const {
	return index >= 0 && index < definitions.Num( ) ? &definitions[ index ] : NULL;
}

int shaderLibrary_t::Find( const char *name, int after ) const {
	char normalized[ 512 ];
	if ( !valid || !archiveView_t::Normalize( name, normalized ) || after < -1 || after >= definitions.Num( ) ) {
		return -1;
	}
	int low	 = after + 1;
	int high = definitions.Num( );
	while ( low < high ) {
		const int middle = low + ( high - low ) / 2;
		if ( strcmp( definitions[ middle ].name, normalized ) < 0 ) {
			low = middle + 1;
		} else {
			high = middle;
		}
	}
	return low < definitions.Num( ) && strcmp( definitions[ low ].name, normalized ) == 0 ? low : -1;
}

int shaderLibrary_t::FindModelShader( const char *name ) const {
	char normalized[ 512 ];
	if ( !valid || !archiveView_t::Normalize( name, normalized ) ) {
		return -1;
	}
	const int exact = Find( normalized );
	if ( exact >= 0 ) {
		return exact;
	}
	const int length = int( strlen( normalized ) );
	if ( length <= 4 ||
		 ( strcmp( normalized + length - 4, ".tga" ) != 0 && strcmp( normalized + length - 4, ".jpg" ) != 0 &&
		   strcmp( normalized + length - 4, ".png" ) != 0 ) ) {
		return -1;
	}
	normalized[ length - 4 ] = '\0';
	return Find( normalized );
}

uint64_t shaderLibrary_t::MemoryBytes( ) const {
	uint64_t bytes = sizeof( shaderLibrary_t ) + 4096 + uint64_t( files.NumAllocated( ) ) * sizeof( libraryFile_t * ) +
					 uint64_t( definitions.NumAllocated( ) ) * sizeof( libraryDefinition_t );
	for ( int i = 0; i < files.Num( ); ++i ) {
		bytes +=
			sizeof( libraryFile_t ) + uint64_t( files[ i ]->bytes.NumAllocated( ) ) + files[ i ]->view.MemoryBytes( );
	}
	return bytes;
}

const libraryDiagnostic_t &shaderLibrary_t::Diagnostic( ) const {
	return diagnostic;
}
} // namespace q3converter
