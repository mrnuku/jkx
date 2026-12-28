// Copyright (C) 2026 JKX
#pragma once

#include "AmbientSetPolicy.h"

class idWorldspawn;
class idSoundEmitter;

class jkxAmbientSet {
public:
	void Update( idWorldspawn &world, const char *name );

private:
	struct track_t {
		idStr				 name;
		idStr				 loop;
		jkx::localSoundSet_t settings;
		int					 volume = -1;
		void Load( const idDict &args, const char *set );
	};

	void Present( idWorldspawn &world, idSoundEmitter &emitter, int slot, bool old, idRandom &random );
	track_t tracks[ 2 ];
	int		primary		  = 0;
	int		fadeTime	  = 0;
	int		lastTime[ 2 ] = { };
	int		lastUpdate	  = -1;
	bool	initialized	  = false;
};
