// Copyright (C) 2026 JKX
#include "src/bse/ParticleMath.h"

static_assert( [] {
	openq4::bse::TailRestart restart;
	if ( restart.Use( 100, false ) || !restart.Capture( 100 ) || restart.Capture( 100 ) ) {
		return false;
	}
	// Repeated views and pause retain the incoming sample. Bolted tails
	// always reconstruct a local sample and cannot inherit this history.
	if ( !restart.Use( 100, false ) || !restart.Use( 100, false ) || restart.Use( 100, true ) ||
		 restart.Use( 116, false ) || !restart.Capture( 116 ) || !restart.Use( 116, false ) ) {
		return false;
	}
	restart = openq4::bse::TailRestart( );
	return !restart.Use( 116, false ) && restart.Capture( 116 );
}( ) );
