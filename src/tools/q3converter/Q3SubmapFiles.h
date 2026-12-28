// Copyright (C) 2026 JKX
#pragma once

#include "Q3SubmapVariant.h"

namespace q3converter {
namespace submap {
inline int CompiledVariants( const idStr &map ) {
	if ( map.Icmpn( "maps/jk3/", 9 ) ) {
		return 0;
	}
	idFileLocal manifest( fileSystem->OpenFileRead( map + ".submaps", false ) );
	if ( !static_cast<idFile *>( manifest ) ) {
		return 0;
	}
	int bits = 0;
	if ( manifest->Length( ) != 4 || manifest->ReadInt( bits ) != 4 || bits <= 0 || bits >= ( 1 << COUNT ) ||
		 ( bits & 1 ) ) {
		common->Error( "Invalid submap selection for %s", map.c_str( ) );
	}
	return bits;
}
}
}
