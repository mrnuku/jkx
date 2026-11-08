#include "Q3Assets.h"

namespace q3converter {
assetSet_t::~assetSet_t( ) {
	Close( );
}

void assetSet_t::Close( ) {
	archives.DeleteContents( true );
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

const archiveDiagnostic_t &assetSet_t::Diagnostic( ) const {
	return diagnostic;
}

bool assetSet_t::Add( const char *osPath, int fileBytes, const bspSettings_t &limits ) {
	diagnostic = archiveDiagnostic_t( );
	if ( archives.Num( ) == 32 ) {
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
