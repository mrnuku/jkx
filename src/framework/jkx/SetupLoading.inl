// Copyright (C) 2026 JKX
namespace jkxSetup {
namespace {
idUserInterface *setupLoading;
Uint64			 nextPresent;
bool			 canCancel;
float			 globalFraction;
}

bool ShowLoadingProgress( const char *map, int step, int total, const char *item, int stage, int stages ) {
	if ( cvarSystem->GetCVarBool( "r_hiddenWindow" ) ) {
		return true;
	}
	// The engine owns its event queue. Leave quit, window and input events
	// there for normal dispatch while the parent waits for a worker.
	SDL_PumpEvents( );
	const bool escape = SDL_GetKeyboardState( nullptr )[ SDL_SCANCODE_ESCAPE ];
	canCancel		  = canCancel || !escape;
	if ( SDL_HasEvent( SDL_EVENT_QUIT ) || ( canCancel && escape ) ) {
		return false;
	}
	const Uint64 now = SDL_GetTicks( );
	if ( now < nextPresent && ( total <= 0 || step < total ) ) {
		return true;
	}
	nextPresent = now + 50;
	if ( !setupLoading ) {
		setupLoading = sessLocal.FindRetainedGui( "guis/loading/initialization.rui", true, false );
		if ( !setupLoading ) {
			return false;
		}
	}
	const int	done	 = idMath::ClampInt( 0, Max( 0, total ), step );
	const float fraction = total > 0 ? static_cast<float>( done ) / total : 0.0f;
	if ( stages > 0 ) {
		globalFraction = Max( globalFraction, idMath::ClampFloat( 0.0f, 1.0f, ( stage + fraction ) / stages ) );
	}
	const char *subject = map ? map : "";
	setupLoading->SetStateString( "message", total > 0 ? va( "%s   %d/%d", subject, done, total ) : subject );
	setupLoading->SetStateString( "setup.item", item ? item : "" );
	setupLoading->SetStateFloat( "setup.fraction", total > 0 ? fraction : -1.0f );
	setupLoading->SetStateFloat( "setup.overall", globalFraction );
	setupLoading->SetStateString( "setup.stages", stages > 0 ? va( "%d/%d", Min( stages, stage + 1 ), stages ) : "" );
	Session_BeginBlockingLoadPresentationFrame( );
	setupLoading->StateChanged( common->GetPresentationTime( ) );
	sessLocal.UpdateScreen( true );
	return true;
}

void CloseLoadingProgress( ) {
	setupLoading   = nullptr;
	nextPresent	   = 0;
	canCancel	   = false;
	globalFraction = 0.0f;
}
}
