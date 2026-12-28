// Copyright (C) 2026 JKX
// Scoped retail PK3 access, using the engine's existing unzip implementation.
#ifndef __Q3_CONVERTER_ARCHIVE_H__
#define __Q3_CONVERTER_ARCHIVE_H__
#include "Q3Bsp.h"
class idFile;

namespace q3converter {
enum archiveError_t {
	ARCHIVE_OK,
	ARCHIVE_BAD_SOURCE,
	ARCHIVE_BAD_DIRECTORY,
	ARCHIVE_BAD_PATH,
	ARCHIVE_UNSUPPORTED,
	ARCHIVE_MEMORY_LIMIT,
	ARCHIVE_WORK_LIMIT,
	ARCHIVE_CANCELLED,
	ARCHIVE_BAD_ENTRY,
	ARCHIVE_READ_ERROR,
	ARCHIVE_CRC_ERROR,
	ARCHIVE_WRITE_ERROR
};

struct archiveEntry_t {
	char	 name[ 512 ];
	uint32_t directoryPosition;
	uint32_t size;
	uint32_t compressedSize;
	uint32_t crc;
	int		 ordinal;
	int		 method;
	bool operator<( const archiveEntry_t &other ) const;
};

struct archiveDiagnostic_t {
	archiveError_t error		   = ARCHIVE_OK;
	int			   ordinal		   = -1;
	uint64_t	   references	   = 0;
	uint64_t	   bytesRead	   = 0;
	uint64_t	   bytesWritten	   = 0;
	uint64_t	   peakMemoryBytes = 0;
};

class archiveView_t {
public:
	archiveView_t( ) = default;
	~archiveView_t( );
	archiveView_t( const archiveView_t & )			  = delete;
	archiveView_t &operator=( const archiveView_t & ) = delete;
	// fileBytes is the length obtained from the native read-only file handle.
	// The caller keeps the source immutable during indexing and reads.
	bool Open( const char *osPath, int fileBytes, const bspSettings_t &options = bspSettings_t( ) );
	void Close( );
	bool IsValid( ) const;
	int Count( ) const;
	// All repeated logical paths, including alternate spellings.
	int DuplicateCount( ) const;
	// Distinct extra spellings after case and separator normalization.
	int CollisionCount( ) const;
	const archiveEntry_t *Entry( int index ) const;
	// Case-insensitive normalized lookup. Last central-directory duplicate wins.
	int Find( const char *logicalPath ) const;
	bool Read( int index, idList<unsigned char> &out, uint64_t byteLimit = 64u * 1024u * 1024u );
	bool Stream( int index, idFile &out, uint64_t byteLimit = 512u * 1024u * 1024u );
	const archiveDiagnostic_t &Diagnostic( ) const;
	uint64_t MemoryBytes( ) const;
	static bool Normalize( const char *source, char out[ 512 ] );

private:
	void				  *handle	  = NULL;
	bool				   valid	  = false;
	int					   duplicates = 0;
	int					   collisions = 0;
	idList<archiveEntry_t> entries;
	bspSettings_t		   settings;
	archiveDiagnostic_t	   diagnostic;
	bool Fail( archiveError_t error, int ordinal = -1 );
	bool Poll( );
	bool Transfer( int index, unsigned char *memory, idFile *out, uint64_t byteLimit, uint64_t heldBytes );
};
} // namespace q3converter
#endif
