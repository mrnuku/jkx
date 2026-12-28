// Copyright (C) 2026 JKX
#include "Q3Assets.h"

namespace q3converter {
assetSet_t::~assetSet_t( ) {
	Close( );
}

void assetSet_t::Close( ) {
	if ( borrowed ) {
		archives.Clear( );
		borrowed = false;
	} else {
		archives.DeleteContents( true );
	}
}

bool assetSet_t::Bind( const assetSet_t &owner, const bspSettings_t &limits ) {
	if ( Count( ) || owner.borrowed || !owner.Count( ) || owner.MemoryBytes( ) >= limits.memoryLimit ) {
		return false;
	}
	borrowed   = true;
	archives   = owner.archives;
	settings   = limits;
	diagnostic = owner.diagnostic;
	return true;
}

uint64_t assetSet_t::MemoryBytes( ) const {
	uint64_t bytes = sizeof( assetSet_t ) + 4096;
	for ( int i = 0; i < archives.Num( ); ++i ) {
		bytes += archives[ i ]->MemoryBytes( );
	}
	return bytes;
}

int assetSet_t::Count( ) const {
	return archives.Num( );
}

const archiveView_t *assetSet_t::Archive( int index ) const {
	return index >= 0 && index < archives.Num( ) ? archives[ index ] : NULL;
}

const archiveDiagnostic_t &assetSet_t::Diagnostic( ) const {
	return diagnostic;
}

bool assetSet_t::Add( const char *osPath, int fileBytes, const bspSettings_t &limits ) {
	diagnostic = archiveDiagnostic_t( );
	if ( borrowed || archives.Num( ) == 32 ) {
		diagnostic.error = ARCHIVE_WORK_LIMIT;
		return false;
	}
	const uint64_t held = MemoryBytes( );
	if ( held >= limits.memoryLimit ) {
		diagnostic.error = ARCHIVE_MEMORY_LIMIT;
		return false;
	}
	bspSettings_t options = limits;
	options.memoryLimit -= size_t( held );
	archiveView_t *archive = new archiveView_t;
	if ( !archive->Open( osPath, fileBytes, options ) ) {
		diagnostic = archive->Diagnostic( );
		delete archive;
		return false;
	}
	diagnostic = archive->Diagnostic( );
	diagnostic.peakMemoryBytes += held;
	archives.Append( archive );
	settings = limits;
	return true;
}

bool assetSet_t::Find( const char *name, assetReference_t &out ) const {
	out = assetReference_t( );
	if ( !archiveView_t::Normalize( name, out.name ) ) {
		return false;
	}
	for ( int i = archives.Num( ) - 1; i >= 0; --i ) {
		const int entry = archives[ i ]->Find( out.name );
		if ( entry >= 0 ) {
			out.archive = i;
			out.entry	= entry;
			return true;
		}
	}
	return false;
}

bool assetSet_t::Image( const char *name, assetReference_t &out ) const {
	out = assetReference_t( );
	char normalized[ 512 ];
	if ( !archiveView_t::Normalize( name, normalized ) ) {
		return false;
	}
	if ( strcmp( normalized, "$whiteimage" ) == 0 || strcmp( normalized, "_white" ) == 0 ) {
		out.builtin = true;
		memcpy( out.name, "_white", sizeof( "_white" ) );
		return true;
	}
	const int	length			= int( strlen( normalized ) );
	const char *extensions[ 4 ] = { ".tga", ".jpg", ".png", ".dds" };
	bool		explicitImage	= false;
	for ( int i = 0; i < 4; ++i ) {
		explicitImage = explicitImage || ( length >= 4 && strcmp( normalized + length - 4, extensions[ i ] ) == 0 );
	}
	if ( explicitImage && Find( normalized, out ) ) {
		return true;
	}
	if ( explicitImage ) {
		normalized[ length - 4 ] = '\0';
	}
	const size_t stemLength = strlen( normalized );
	if ( stemLength + 4 >= sizeof( normalized ) ) {
		return false;
	}
	for ( int i = 0; i < 4; ++i ) {
		memcpy( normalized + stemLength, extensions[ i ], 5 );
		if ( Find( normalized, out ) ) {
			return true;
		}
	}
	return false;
}

static bool Matches( const char *name, const char *directory, const char *extension, bool recursive ) {
	const size_t prefix = strlen( directory );
	const size_t suffix = strlen( extension );
	const size_t length = strlen( name );
	return length > prefix + suffix + 1 && memcmp( name, directory, prefix ) == 0 && name[ prefix ] == '/' &&
		   ( recursive || strchr( name + prefix + 1, '/' ) == NULL ) &&
		   strcmp( name + length - suffix, extension ) == 0;
}

static int CompareReferences( const assetReference_t *first, const assetReference_t *second ) {
	const int name = strcmp( first->name, second->name );
	return name != 0 ? name : first->archive - second->archive;
}

bool assetSet_t::List( const char *directory, const char *extension, idList<assetReference_t> &out,
					   const bspSettings_t &limits, bool recursive ) {
	out.Clear( );
	diagnostic = archiveDiagnostic_t( );
	char prefix[ 512 ];
	char suffix[ 512 ];
	if ( !archiveView_t::Normalize( directory, prefix ) || !archiveView_t::Normalize( extension, suffix ) ||
		 suffix[ 0 ] != '.' || strchr( suffix, '/' ) != NULL ) {
		diagnostic.error = ARCHIVE_BAD_PATH;
		return false;
	}
	int count = 0;
	for ( int pass = 0; pass < 2; ++pass ) {
		int next = 0;
		for ( int i = 0; i < archives.Num( ); ++i ) {
			for ( int j = 0; j < archives[ i ]->Count( ); ++j ) {
				if ( diagnostic.references >= limits.maximumReferences ||
					 ( limits.cancelled != NULL && limits.cancelled( limits.context ) ) ) {
					diagnostic.error =
						diagnostic.references >= limits.maximumReferences ? ARCHIVE_WORK_LIMIT : ARCHIVE_CANCELLED;
					out.Clear( );
					return false;
				}
				++diagnostic.references;
				const archiveEntry_t *entry = archives[ i ]->Entry( j );
				if ( !Matches( entry->name, prefix, suffix, recursive ) ) {
					continue;
				}
				if ( pass == 0 ) {
					++count;
				} else {
					assetReference_t &reference = out[ next++ ];
					reference.archive			= i;
					reference.entry				= j;
					memcpy( reference.name, entry->name, sizeof( reference.name ) );
				}
			}
		}
		if ( pass == 0 ) {
			// Charge a conservative comparison bound before the native list sort.
			const uint64_t sortWork = uint64_t( count ) * 32;
			if ( sortWork > limits.maximumReferences - diagnostic.references ) {
				diagnostic.error = ARCHIVE_WORK_LIMIT;
				return false;
			}
			diagnostic.references += sortWork;
			const uint64_t memory = MemoryBytes( ) + uint64_t( count + 16 ) * sizeof( assetReference_t ) + 4096;
			if ( memory > limits.memoryLimit ) {
				diagnostic.error = ARCHIVE_MEMORY_LIMIT;
				return false;
			}
			diagnostic.peakMemoryBytes = memory;
			out.SetNum( count );
		}
	}
	out.Sort( CompareReferences );
	int retained = 0;
	for ( int i = 0; i < out.Num( ); ++i ) {
		if ( i + 1 == out.Num( ) || strcmp( out[ i ].name, out[ i + 1 ].name ) != 0 ) {
			out[ retained++ ] = out[ i ];
		}
	}
	out.SetNum( retained, false );
	return true;
}

bool assetSet_t::Read( const assetReference_t &reference, idList<unsigned char> &out, uint64_t byteLimit ) {
	out.Clear( );
	diagnostic = archiveDiagnostic_t( );
	if ( reference.builtin || reference.archive < 0 || reference.archive >= archives.Num( ) ) {
		diagnostic.error = ARCHIVE_BAD_ENTRY;
		return false;
	}
	archiveView_t		 *archive = archives[ reference.archive ];
	const archiveEntry_t *entry	  = archive->Entry( reference.entry );
	if ( entry == NULL || strcmp( entry->name, reference.name ) != 0 ) {
		diagnostic.error = ARCHIVE_BAD_ENTRY;
		return false;
	}
	if ( MemoryBytes( ) + uint64_t( entry->size ) + 65536 + 4096 > settings.memoryLimit ) {
		diagnostic.error = ARCHIVE_MEMORY_LIMIT;
		return false;
	}
	const bool result = archive->Read( reference.entry, out, byteLimit );
	diagnostic		  = archive->Diagnostic( );
	diagnostic.peakMemoryBytes += MemoryBytes( ) - archive->MemoryBytes( );
	return result;
}
} // namespace q3converter
