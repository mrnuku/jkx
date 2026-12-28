// Copyright (C) 2026 JKX
#pragma once

namespace q3converter {
class campaignOutput_t;
}

namespace jkxSetup {
#if defined( JKX_SETUP ) && defined( USE_SDL3 ) && !defined( ID_DEDICATED )
bool Prepare( const char *name );
void RegisterCommands( );
struct Settings;
bool InstallSelection( const Settings &settings, bool &cancelled, int installMask );
void InstallProgress( int step, int total, const char *item, uint64_t bytes );
bool Promote( q3converter::campaignOutput_t *output, bool sharedScene = false );
bool ExportRecipe( const char *name, const char *base, q3converter::campaignOutput_t &output );
bool ExportCampaign( const char *title, const char *base, q3converter::campaignOutput_t &output );
#else
inline bool Prepare( const char * ) {
	return true;
}
#endif
}
