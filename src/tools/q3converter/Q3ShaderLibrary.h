// Copyright (C) 2026 JKX
// Owned, bounded shader records over an explicitly ordered retail archive set.
#ifndef __Q3_CONVERTER_SHADER_LIBRARY_H__
#define __Q3_CONVERTER_SHADER_LIBRARY_H__
#include "Q3Assets.h"
#include "Q3Shader.h"

namespace q3converter {
enum libraryError_t {
	LIBRARY_OK,
	LIBRARY_ARCHIVE_ERROR,
	LIBRARY_SHADER_ERROR,
	LIBRARY_BAD_NAME,
	LIBRARY_MEMORY_LIMIT,
	LIBRARY_RECORD_LIMIT,
	LIBRARY_WORK_LIMIT,
	LIBRARY_CANCELLED
};

struct librarySettings_t {
	shaderSettings_t shaders;
	int				 maximumFiles		= 4096;
	int				 maximumDefinitions = 65536;
};

struct libraryDiagnostic_t {
	libraryError_t		error = LIBRARY_OK;
	assetReference_t	source;
	archiveDiagnostic_t archive;
	shaderDiagnostic_t	shader;
	uint64_t			references		= 0;
	uint64_t			peakMemoryBytes = 0;
};

struct libraryFile_t {
	assetReference_t	  source;
	idList<unsigned char> bytes;
	shaderView_t		  view;
};

struct libraryDefinition_t {
	char name[ 512 ] = { 0 };
	int	 file		 = -1;
	int	 shader		 = -1;
};

class shaderLibrary_t {
public:
	shaderLibrary_t( ) = default;
	~shaderLibrary_t( );
	shaderLibrary_t( const shaderLibrary_t & )			  = delete;
	shaderLibrary_t &operator=( const shaderLibrary_t & ) = delete;
	bool Open( assetSet_t &assets, const librarySettings_t &options = librarySettings_t( ) );
	void Close( );
	bool IsValid( ) const;
	int FileCount( ) const;
	int Count( ) const;
	int DuplicateCount( ) const;
	const libraryFile_t *File( int index ) const;
	const libraryDefinition_t *Definition( int index ) const;
	// Highest lexical effective file first; within a file, first definition wins.
	// Enumerate duplicate candidates by passing the previous result as after.
	int Find( const char *name, int after = -1 ) const;
	// Model references may carry an image suffix; declared exact names retain priority.
	int FindModelShader( const char *name ) const;
	uint64_t MemoryBytes( ) const;
	const libraryDiagnostic_t &Diagnostic( ) const;

private:
	idList<libraryFile_t *>		files;
	idList<libraryDefinition_t> definitions;
	librarySettings_t			settings;
	libraryDiagnostic_t			diagnostic;
	bool						valid	   = false;
	int							duplicates = 0;
	bool Fail( libraryError_t error );
	bool Poll( uint64_t work = 1 );
};
} // namespace q3converter
#endif
