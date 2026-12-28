// Copyright (C) 2026 JKX
#pragma once

class idFile;

// A synchronous override for relative file operations on the calling thread.
// Return false to defer to the filesystem. True is authoritative, including
// a missing file (NULL) or a failed mutation (result=false). The filesystem
// owns returned handles and closes them through the ordinary idFile destructor.
class idFileOverlay {
public:
	virtual ~idFileOverlay( )											   = default;
	virtual bool Read( const char *path, idFile *&file )				   = 0;
	virtual bool Write( const char *path, idFile *&file )				   = 0;
	virtual bool Promote( const char *from, const char *to, bool &result ) = 0;
	virtual bool Remove( const char *path, bool &result )				   = 0;
};

// The overlay must outlive the scope. Close any handles that depend on the
// overlay before leaving it. Nested scopes restore their predecessor.
class idFileOverlayScope {
public:
	explicit idFileOverlayScope( idFileOverlay &overlay );
	~idFileOverlayScope( );
	idFileOverlayScope( const idFileOverlayScope & )			= delete;
	idFileOverlayScope &operator=( const idFileOverlayScope & ) = delete;

	// Query only the active overlay. A handled NULL hides other copies.
	// The caller closes any returned handle before leaving the scope.
	static bool ReadGenerated( const char *path, idFile *&file );

private:
	idFileOverlay *const previous;
};
