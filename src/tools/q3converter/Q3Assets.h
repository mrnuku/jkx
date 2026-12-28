// Copyright (C) 2026 JKX
// Explicitly ordered source archives. No source game is mounted in the engine.
#ifndef __Q3_CONVERTER_ASSETS_H__
#define __Q3_CONVERTER_ASSETS_H__
#include "Q3Archive.h"

namespace q3converter {
struct assetReference_t {
	int	 archive	 = -1;
	int	 entry		 = -1;
	bool builtin	 = false;
	char name[ 512 ] = { 0 };
};

class assetSet_t {
public:
	~assetSet_t( );
	assetSet_t( )								= default;
	assetSet_t( const assetSet_t & )			= delete;
	assetSet_t &operator=( const assetSet_t & ) = delete;
	void Close( );
	// Add in ascending precedence order; last archive wins for each logical path.
	bool Add( const char *osPath, int fileBytes, const bspSettings_t &limits = bspSettings_t( ) );
	bool Find( const char *name, assetReference_t &out ) const;
	bool Image( const char *name, assetReference_t &out ) const;
	// Effective immediate children, sorted by logical path; archive overrides apply.
	bool List( const char *directory, const char *extension, idList<assetReference_t> &out,
			   const bspSettings_t &limits = bspSettings_t( ), bool recursive = false );
	bool Read( const assetReference_t &reference, idList<unsigned char> &out,
			   uint64_t byteLimit = 64u * 1024u * 1024u );
	int Count( ) const;
	const archiveView_t *Archive( int index ) const;
	uint64_t MemoryBytes( ) const;
	const archiveDiagnostic_t &Diagnostic( ) const;

private:
	friend class sourceIndex_t;
	// Command-local views borrow immutable directory tables. The command
	// index outlives every view. Reads on the handles are synchronous.
	bool Bind( const assetSet_t &owner, const bspSettings_t &limits );
	bool					borrowed = false;
	idList<archiveView_t *> archives;
	bspSettings_t			settings;
	archiveDiagnostic_t		diagnostic;
};
} // namespace q3converter
#endif
