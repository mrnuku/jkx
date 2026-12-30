// Copyright (C) 2026 JKX
#pragma once

class idStr;

namespace q3converter {
struct mapEntry_t {
	const char *id;
	const char *source;
	const char *modes;
	const char *options;
	const char *lighting;
	const char *status;
	bool		derived;
};

idStr InstallationVersion( const char *title );
int MapCount( );
const mapEntry_t &MapEntry( int index );
const mapEntry_t *FindInstalledMap( const char *id );
const mapEntry_t *FindMap( const char *id, const char *mode, bool developer );
bool ValidateMapList( );
} // namespace q3converter
