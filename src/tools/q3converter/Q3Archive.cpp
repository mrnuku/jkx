// Copyright (C) 2026 JKX
#include "Q3Archive.h"
#include "../../framework/Unzip.h"
#include "../../framework/GameDirPolicy.h"

namespace q3converter {
namespace {
static const uint64_t UNZIP_RESERVE = 1024u * 1024u;
}

bool archiveEntry_t::operator<( const archiveEntry_t &other ) const {
	const int order = strcmp( name, other.name );
	return order != 0 ? order > 0 : ordinal > other.ordinal;
}

archiveView_t::~archiveView_t( ) {
	Close( );
}

void archiveView_t::Close( ) {
	valid = false;
	entries.Clear( );
	duplicates = 0;
	collisions = 0;
	if ( handle != NULL ) {
		unzClose( static_cast<unzFile>( handle ) );
		handle = NULL;
	}
}

bool archiveView_t::Fail( archiveError_t error, int ordinal ) {
	diagnostic.error   = error;
	diagnostic.ordinal = ordinal;
	return false;
}

bool archiveView_t::Poll( ) {
	if ( diagnostic.references == settings.maximumReferences ) {
		return Fail( ARCHIVE_WORK_LIMIT, diagnostic.ordinal );
	}
	if ( settings.cancelled != NULL && settings.cancelled( settings.context ) ) {
		return Fail( ARCHIVE_CANCELLED, diagnostic.ordinal );
	}
	++diagnostic.references;
	return true;
}

bool archiveView_t::Normalize( const char *source, char out[ 512 ] ) {
	if ( source == NULL || out == NULL ) {
		return false;
	}
	int count = 0;
	while ( source[ count ] != '\0' ) {
		if ( count == 511 ) {
			return false;
		}
		const unsigned char c = static_cast<unsigned char>( source[ count ] );
		out[ count ]		  = c == '\\' ? '/' : char( idGameDirPolicy::LowerASCII( c ) );
		++count;
	}
	out[ count ] = '\0';
	int first	 = 0;
	for ( int i = 0; i <= count; ++i ) {
		if ( out[ i ] == '/' || out[ i ] == '\0' ) {
			const int size = i - first;
			if ( size < 1 || size > 255 ) {
				return false;
			}
			char segment[ 256 ];
			memcpy( segment, out + first, size );
			segment[ size ] = '\0';
			if ( !idGameDirPolicy::IsPortableSegment( segment ) ) {
				return false;
			}
			first = i + 1;
		}
	}
	return true;
}

bool archiveView_t::Open( const char *osPath, int fileBytes, const bspSettings_t &options ) {
	Close( );
	settings   = options;
	diagnostic = archiveDiagnostic_t( );
	if ( osPath == NULL || osPath[ 0 ] == '\0' || fileBytes < 22 ) {
		return Fail( ARCHIVE_BAD_SOURCE );
	}
	if ( settings.memoryLimit < UNZIP_RESERVE ) {
		return Fail( ARCHIVE_MEMORY_LIMIT );
	}
	if ( !Poll( ) ) {
		return false;
	}
	handle = unzOpen( osPath );
	if ( handle == NULL ) {
		return Fail( ARCHIVE_BAD_SOURCE );
	}
	unz_global_info global;
	if ( unzGetGlobalInfo( static_cast<unzFile>( handle ), &global ) != UNZ_OK ) {
		Close( );
		return Fail( ARCHIVE_BAD_DIRECTORY );
	}
	// The converter indexes classic PK3 archives with 32-bit offsets; ZIP64/multi-volume are not supported.
	if ( global.number_entry >= 65535 ) {
		Close( );
		return Fail( ARCHIVE_UNSUPPORTED );
	}
	const int count = int( global.number_entry );
	diagnostic.peakMemoryBytes =
		sizeof( archiveView_t ) + UNZIP_RESERVE + uint64_t( count + 32 ) * sizeof( archiveEntry_t ) * 2;
	if ( diagnostic.peakMemoryBytes > settings.memoryLimit ) {
		Close( );
		return Fail( ARCHIVE_MEMORY_LIMIT );
	}
	idList<archiveEntry_t> heap;
	heap.Resize( count + 16 );
	entries.SetNum( count );
	int kept = 0;
	if ( count != 0 && unzGoToFirstFile( static_cast<unzFile>( handle ) ) != UNZ_OK ) {
		Close( );
		return Fail( ARCHIVE_BAD_DIRECTORY );
	}
	for ( int i = 0; i < count; ++i ) {
		diagnostic.ordinal = i;
		if ( !Poll( ) ) {
			Close( );
			return false;
		}
		char		  name[ 512 ];
		unz_file_info info;
		uint64_t	  position;
		if ( unzGetCurrentFileInfo( static_cast<unzFile>( handle ), &info, name, sizeof( name ), NULL, 0, NULL, 0 ) !=
				 UNZ_OK ||
			 unzGetCurrentFileInfoPosition( static_cast<unzFile>( handle ), &position ) != UNZ_OK ||
			 info.size_filename < 1 || info.size_filename >= sizeof( name ) || position >= uint64_t( fileBytes ) ) {
			Close( );
			return Fail( ARCHIVE_BAD_DIRECTORY, i );
		}
		name[ info.size_filename ] = '\0';
		if ( strlen( name ) != info.size_filename ) {
			Close( );
			return Fail( ARCHIVE_BAD_PATH, i );
		}
		const unsigned long mode = ( info.external_fa >> 16 ) & 0170000;
		if ( mode != 0 && mode != 0100000 && mode != 0040000 ) {
			Close( );
			return Fail( ARCHIVE_UNSUPPORTED, i );
		}
		if ( ( info.flag & ~0x80eu ) != 0 || info.version_needed > 20 ||
			 ( info.compression_method != 0 && info.compression_method != 8 ) || info.disk_num_start != 0 ||
			 info.uncompressed_size >= 0xffffffffu || info.compressed_size >= 0xffffffffu ||
			 info.compressed_size > uint64_t( fileBytes - 22 ) ||
			 ( info.compression_method == 0 && info.compressed_size != info.uncompressed_size ) ) {
			Close( );
			return Fail( ARCHIVE_UNSUPPORTED, i );
		}
		const char last				 = name[ info.size_filename - 1 ];
		const bool trailingSeparator = last == '/' || last == '\\';
		if ( trailingSeparator ) {
			name[ info.size_filename - 1 ] = '\0';
		}
		archiveEntry_t entry = { };
		if ( !Normalize( name, entry.name ) ) {
			Close( );
			return Fail( ARCHIVE_BAD_PATH, i );
		}
		if ( !trailingSeparator && mode != 0040000 ) {
			entry.directoryPosition = uint32_t( position );
			entry.size				= uint32_t( info.uncompressed_size );
			entry.compressedSize	= uint32_t( info.compressed_size );
			entry.crc				= uint32_t( info.crc );
			entry.ordinal			= i;
			entry.method			= int( info.compression_method );
			heap.HeapAdd( entry );
			++kept;
		}
		const int next = unzGoToNextFile( static_cast<unzFile>( handle ) );
		if ( next != ( i + 1 < count ? UNZ_OK : UNZ_END_OF_LIST_OF_FILE ) ) {
			Close( );
			return Fail( ARCHIVE_BAD_DIRECTORY, i );
		}
	}
	entries.SetNum( kept, false );
	for ( int i = 0; i < kept; ++i ) {
		if ( !Poll( ) ) {
			Close( );
			return false;
		}
		entries[ i ] = heap[ 0 ];
		heap.HeapPop( );
		if ( i != 0 && strcmp( entries[ i ].name, entries[ i - 1 ].name ) == 0 ) {
			++duplicates;
		}
	}
	// Reuse the emptied sort heap for original spellings of duplicate
	// groups only. Looking at adjacent ordinals alone would count A,a,A
	// as two collisions. Keep the logical index in its last-wins order.
	for ( int first = 0; duplicates && first < kept; ) {
		int end = first + 1;
		while ( end < kept && !strcmp( entries[ first ].name, entries[ end ].name ) ) {
			++end;
		}
		if ( end == first + 1 ) {
			first = end;
			continue;
		}
		for ( int j = first; j < end; ++j ) {
			diagnostic.ordinal = entries[ j ].ordinal;
			if ( !Poll( ) ) {
				Close( );
				return false;
			}
			archiveEntry_t spelling = entries[ j ];
			unz_file_info  info;
			if ( unzSetCurrentFileInfoPosition( static_cast<unzFile>( handle ), spelling.directoryPosition ) !=
					 UNZ_OK ||
				 unzGetCurrentFileInfo( static_cast<unzFile>( handle ), &info, spelling.name, sizeof( spelling.name ),
										NULL, 0, NULL, 0 ) != UNZ_OK ||
				 info.size_filename >= sizeof( spelling.name ) ) {
				Close( );
				return Fail( ARCHIVE_BAD_DIRECTORY, diagnostic.ordinal );
			}
			spelling.name[ info.size_filename ] = '\0';
			heap.HeapAdd( spelling );
		}
		while ( heap.Num( ) ) {
			if ( !Poll( ) ) {
				Close( );
				return false;
			}
			const archiveEntry_t spelling = heap[ 0 ];
			heap.HeapPop( );
			if ( heap.Num( ) && strcmp( spelling.name, heap[ 0 ].name ) != 0 ) {
				++collisions;
			}
		}
		first = end;
	}
	valid = true;
	return true;
}

bool archiveView_t::IsValid( ) const {
	return valid;
}

int archiveView_t::Count( ) const {
	return valid ? entries.Num( ) : 0;
}

int archiveView_t::DuplicateCount( ) const {
	return valid ? duplicates : 0;
}

int archiveView_t::CollisionCount( ) const {
	return valid ? collisions : 0;
}

const archiveEntry_t *archiveView_t::Entry( int index ) const {
	return valid && index >= 0 && index < entries.Num( ) ? &entries[ index ] : NULL;
}

int archiveView_t::Find( const char *logicalPath ) const {
	char name[ 512 ];
	if ( !valid || !Normalize( logicalPath, name ) ) {
		return -1;
	}
	int low	 = 0;
	int high = entries.Num( );
	while ( low < high ) {
		const int middle = low + ( high - low ) / 2;
		if ( strcmp( entries[ middle ].name, name ) <= 0 ) {
			low = middle + 1;
		} else {
			high = middle;
		}
	}
	return low > 0 && strcmp( entries[ low - 1 ].name, name ) == 0 ? low - 1 : -1;
}

uint64_t archiveView_t::MemoryBytes( ) const {
	return sizeof( archiveView_t ) + uint64_t( entries.NumAllocated( ) ) * sizeof( archiveEntry_t ) + UNZIP_RESERVE;
}

const archiveDiagnostic_t &archiveView_t::Diagnostic( ) const {
	return diagnostic;
}

bool archiveView_t::Transfer( int index, unsigned char *memory, idFile *out, uint64_t byteLimit, uint64_t heldBytes ) {
	diagnostic					= archiveDiagnostic_t( );
	const archiveEntry_t *entry = Entry( index );
	if ( entry == NULL ) {
		return Fail( ARCHIVE_BAD_ENTRY );
	}
	diagnostic.ordinal		   = entry->ordinal;
	diagnostic.peakMemoryBytes = MemoryBytes( ) + heldBytes + 65536;
	if ( diagnostic.peakMemoryBytes > settings.memoryLimit ) {
		return Fail( ARCHIVE_MEMORY_LIMIT, entry->ordinal );
	}
	if ( entry->size > byteLimit ) {
		return Fail( ARCHIVE_WORK_LIMIT, entry->ordinal );
	}
	if ( !Poll( ) ) {
		return false;
	}
	if ( unzSetCurrentFileInfoPosition( static_cast<unzFile>( handle ), entry->directoryPosition ) != UNZ_OK ||
		 unzOpenCurrentFile( static_cast<unzFile>( handle ) ) != UNZ_OK ) {
		return Fail( ARCHIVE_READ_ERROR, entry->ordinal );
	}
	unsigned char buffer[ 65536 ];
	bool		  success = true;
	while ( diagnostic.bytesRead < entry->size ) {
		if ( !Poll( ) ) {
			success = false;
			break;
		}
		const uint64_t remaining = uint64_t( entry->size ) - diagnostic.bytesRead;
		const int	   wanted	 = remaining < sizeof( buffer ) ? int( remaining ) : int( sizeof( buffer ) );
		const int	   received	 = unzReadCurrentFile( static_cast<unzFile>( handle ), buffer, wanted );
		if ( received <= 0 || received > wanted ) {
			success = Fail( ARCHIVE_READ_ERROR, entry->ordinal );
			break;
		}
		if ( memory != NULL ) {
			memcpy( memory + size_t( diagnostic.bytesRead ), buffer, received );
		}
		diagnostic.bytesRead += uint64_t( received );
		if ( out != NULL ) {
			const int written = out->Write( buffer, received );
			if ( written > 0 && written <= received ) {
				diagnostic.bytesWritten += uint64_t( written );
			}
			if ( written != received ) {
				success = Fail( ARCHIVE_WRITE_ERROR, entry->ordinal );
				break;
			}
		}
	}
	if ( success && unzReadCurrentFile( static_cast<unzFile>( handle ), buffer, 1 ) != 0 ) {
		success = Fail( ARCHIVE_READ_ERROR, entry->ordinal );
	}
	const int closed = unzCloseCurrentFile( static_cast<unzFile>( handle ) );
	if ( success && closed != UNZ_OK ) {
		success = Fail( closed == UNZ_CRCERROR ? ARCHIVE_CRC_ERROR : ARCHIVE_READ_ERROR, entry->ordinal );
	}
	return success;
}

bool archiveView_t::Read( int index, idList<unsigned char> &out, uint64_t byteLimit ) {
	out.Clear( );
	const archiveEntry_t *entry = Entry( index );
	if ( entry == NULL ) {
		diagnostic = archiveDiagnostic_t( );
		return Fail( ARCHIVE_BAD_ENTRY );
	}
	if ( MemoryBytes( ) + uint64_t( entry->size ) + 65536 + 4096 > settings.memoryLimit || entry->size > 0x7fffffffu ) {
		diagnostic = archiveDiagnostic_t( );
		return Fail( ARCHIVE_MEMORY_LIMIT, entry->ordinal );
	}
	if ( entry->size > byteLimit ) {
		diagnostic = archiveDiagnostic_t( );
		return Fail( ARCHIVE_WORK_LIMIT, entry->ordinal );
	}
	if ( settings.cancelled != NULL && settings.cancelled( settings.context ) ) {
		diagnostic = archiveDiagnostic_t( );
		return Fail( ARCHIVE_CANCELLED, entry->ordinal );
	}
	out.SetNum( int( entry->size ) );
	if ( !Transfer( index, out.Ptr( ), NULL, byteLimit, uint64_t( out.NumAllocated( ) ) ) ) {
		out.Clear( );
		return false;
	}
	return true;
}

bool archiveView_t::Stream( int index, idFile &out, uint64_t byteLimit ) {
	return Transfer( index, NULL, &out, byteLimit, 0 );
}
} // namespace q3converter
