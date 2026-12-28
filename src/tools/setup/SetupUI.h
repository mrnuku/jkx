// Copyright (C) 2026 JKX
#pragma once

namespace jkxSetup {

struct Settings {
	idStr quake4;
	idStr outcast;
	idStr academy;
	idStr model;
	idStr schedule;
	idStr preset;
};

enum Error {
	BAD_QUAKE,
	NO_JEDI,
	BAD_OUTCAST,
	BAD_ACADEMY,
	SAVE_FAILED,
	INSTALL_FAILED
};

enum class RepairReason {
	RECORDS,
	MISSING,
	DAMAGED,
	UPDATE
};
const char *RepairMessage( RepairReason reason );
const char *SetupError( Error error );
bool ValidChoices( const Settings &settings );
bool LocateSource( idStr &folder, bool academy );
bool ShowSetup( Settings &settings, const char *error = nullptr );
int ChooseMap( const idStrList &names );
bool BeginProgress( const char *map, bool baking, int materials = 0 );
bool BeginInstallProgress( const char *title );
bool Progress( int step, int total, const char *item = nullptr );
void EndProgress( );
bool AskBake( const char *map );

} // namespace jkxSetup
