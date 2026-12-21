#pragma once

namespace jkxSetup {
#if defined( JKX_SETUP ) && defined( USE_SDL3 ) && !defined( ID_DEDICATED )
bool Prepare( const char *name );
void RegisterCommands( );
bool Promote( );
#else
inline bool Prepare( const char * ) {
	return true;
}
#endif
}
