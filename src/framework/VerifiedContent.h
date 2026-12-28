// Copyright (C) 2026 JKX
#pragma once

// Verify one content archive before mounting it. Paths are absolute OS
// paths, and cacheDir is an existing trusted writable directory. A missing
// or unusable cache only disables reuse. Force refreshes a matching record.
bool FS_VerifyContentPack( const char *path, const char *sha256, const char *cacheDir, bool &hit, bool force );
