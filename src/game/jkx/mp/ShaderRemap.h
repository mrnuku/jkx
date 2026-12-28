// Copyright (C) 2026 JKX
#pragma once

class idEntity;

namespace jkx {
struct shaderRemap_t {
	int sourceIndex;
	int time;
};

struct shaderState_t {
	static constexpr int limit			  = 128;
	shaderRemap_t		 entries[ limit ] = { };
	int					 count			  = 0;

	// Raven AddRemap updates an existing slot even when no new slots
	// remain. Its position determines the order of destination offsets.
	constexpr bool AddRemap( int slot, int sourceIndex, int time ) {
		if ( slot < 0 || slot > count || slot >= limit || sourceIndex < 0 || time < 0 ) {
			return false;
		}
		entries[ slot ] = { sourceIndex, time };
		if ( slot == count ) {
			++count;
		}
		return true;
	}
};

void RemapTargetShader( const idEntity &source );
}
