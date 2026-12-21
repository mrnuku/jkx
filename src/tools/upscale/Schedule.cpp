#if defined( JKX_NCNN )
#include "Schedule.h"
#include "Upscale.h"
#include "../setup/Setup.h"
#include "../../renderer/RendererModule.h"
#include <SDL3/SDL_timer.h>

namespace jkxUpscale {
namespace {
idCVar track( "jkx_trackEnhancement", "0", CVAR_SYSTEM | CVAR_BOOL | CVAR_ROM, "collect nearest eligible material" );
idCVar overrideModel( "jkx_enhanceModel", "", CVAR_SYSTEM,
					  "override setup for next map: original, auto, span, v3, v4" );
idCVar trace( "jkx_traceEnhancement", "0", CVAR_SYSTEM | CVAR_BOOL, "log live texture changes" );

struct Binding {
	idStr material;
	idStr image;
};

idList<Binding> applied;
Binding			next;
idStr			model;
idStr			base;
bool			probed;
bool			cacheOnly;
bool			busy;
bool			cached;
bool			fading;
bool			loaded;
Uint64			previousBlend;
Uint64			elapsedBlend;
Uint64			lastFrame;
Uint64			lastPermit;
Uint64			resume;

bool Fetch( bool all ) {
	char material[ MAX_STRING_CHARS ];
	char image[ MAX_STRING_CHARS ];
	if ( !( all ? R_NextLoadedEnhancement : R_NextEnhancement )( material, sizeof( material ), image,
																 sizeof( image ) ) ) {
		return false;
	}
	R_SkipEnhancement( material );
	next.material = material;
	next.image	  = image;
	if ( trace.GetBool( ) ) {
		common->Printf( "Enhance candidate %s %s\n", material, image );
	}
	if ( model == "auto" ) {
		const char *choices[] = { "v4", "v3", "span" };
		for ( const char *choice : choices ) {
			if ( BeginCached( image, choice ) ) {
				cached = true;
				busy   = true;
				return true;
			}
		}
	} else if ( BeginCached( image, model ) ) {
		cached = true;
		busy   = true;
		return true;
	}
	if ( !probed ) {
		int workers	   = 0;
		probed		   = true;
		idStr selected = model;
		cacheOnly	   = !Recommend( selected, workers ) || selected == "original";
		if ( !cacheOnly ) {
			model = selected;
		}
	}
	cached = false;
	busy   = !cacheOnly && Begin( image, model );
	return true;
}

void Pump( Uint64 now, bool allow, bool all ) {
	if ( busy ) {
		const int result = Poll( base );
		if ( result == 0 ) {
			const int intervals[] = { 80, 32, 0 };
			const int delay =
				all ? 0 : intervals[ idMath::ClampInt( 0, 2, cvarSystem->GetCVarInteger( "jkx_enhancementBudget" ) ) ];
			if ( allow && now - lastPermit >= static_cast<Uint64>( delay ) ) {
				AllowTile( );
				lastPermit = now;
			}
			return;
		}
		busy = false;
		if ( result < 0 ) {
			common->Warning( "Enhancement failed for %s", next.material.c_str( ) );
			base.Clear( );
		}
	}
	if ( base.IsEmpty( ) || ( !allow && !fading ) ) {
		return;
	}
	const bool first = !fading;
	// Cold pipeline compilation can stall a frame longer than the entire fade.
	// Count visible progress only, even when new transitions are suspended.
	if ( first ) {
		elapsedBlend = 0;
		fading		 = true;
	} else {
		const Uint64 delta = now - previousBlend;
		elapsedBlend += delta > 100 ? 100 : delta;
	}
	previousBlend	   = now;
	const float t	   = all ? 1.0f : idMath::ClampFloat( 0.0f, 1.0f, elapsedBlend / 1500.0f );
	const float weight = t * t * ( 3.0f - 2.0f * t );
	const bool	bound  = R_ApplyEnhancement( next.material, next.image, base, weight );
	if ( trace.GetBool( ) ) {
		common->Printf( "Enhance %s cached=%d applied=%d weight=%.5f\n", next.material.c_str( ), cached, bound,
						weight );
	}
	if ( bound && first ) {
		applied.Append( next );
	}
	if ( !bound || t >= 1.0f ) {
		fading = false;
		base.Clear( );
	}
}

void LoadAll( const char *map ) {
	const bool progress = jkxSetup::BeginProgress( map, false );
	while ( busy || !base.IsEmpty( ) || Fetch( true ) ) {
		if ( progress && !jkxSetup::Progress( 0, 0 ) ) {
			Cancel( );
			busy = false;
			base.Clear( );
			break;
		}
		Pump( SDL_GetTicks( ), true, true );
		if ( busy ) {
			SDL_Delay( 1 );
		}
	}
	if ( progress ) {
		jkxSetup::EndProgress( );
	}
	common->Printf( "JKX enhanced %d loaded materials\n", applied.Num( ) );
}
}

void EndMap( ) {
	if ( !loaded ) {
		return;
	}
	track.SetBool( false );
	Cancel( );
	for ( int i = 0; i < applied.Num( ); ++i ) {
		const Binding &binding = applied[ i ];
		R_ApplyEnhancement( binding.material, binding.image, nullptr, 0 );
	}
	applied.Clear( );
	R_ClearEnhancements( );
	busy	  = false;
	fading	  = false;
	probed	  = false;
	cacheOnly = false;
	loaded	  = false;
	base.Clear( );
	model.Clear( );
	next.material.Clear( );
	next.image.Clear( );
}

void StartMap( const char *map ) {
	EndMap( );
	if ( cvarSystem->GetCVarBool( "jkx_worker" ) || idStr::Icmp( cvarSystem->GetCVarString( "fs_game" ), "jkx" ) ) {
		return;
	}
	loaded							   = true;
	const jkxSetup::Settings *settings = jkxSetup::Active( );
	model							   = overrideModel.GetString( );
	if ( model.IsEmpty( ) ) {
		model = settings ? settings->model.c_str( ) : "original";
	}
	model.ToLower( );
	if ( model != "auto" && model != "span" && model != "v3" && model != "v4" ) {
		return;
	}
	if ( !cvarSystem->GetCVarBool( "r_pbrMaterials" ) || !cvarSystem->GetCVarBool( "r_rendererModernQuality" ) ) {
		return;
	}
	if ( settings && settings->schedule == "loading" ) {
		LoadAll( map );
		return;
	}
	lastFrame  = SDL_GetTicks( );
	resume	   = lastFrame + 500;
	lastPermit = 0;
	track.SetBool( true );
}

void Frame( ) {
	if ( !loaded || !track.GetBool( ) ) {
		return;
	}
	const Uint64 now	  = SDL_GetTicks( );
	const int	 limits[] = { 24, 34, 50 };
	if ( now - lastFrame >
		 static_cast<Uint64>(
			 limits[ idMath::ClampInt( 0, 2, cvarSystem->GetCVarInteger( "jkx_enhancementBudget" ) ) ] ) ) {
		resume = now + 200;
	}
	lastFrame = now;
	if ( !busy && base.IsEmpty( ) && now >= resume ) {
		Fetch( false );
	}
	Pump( now, now >= resume, false );
}

void Precompute( const idCmdArgs &args ) {
	if ( !loaded || args.Argc( ) != 2 ||
		 ( idStr::Icmp( args.Argv( 1 ), "span" ) && idStr::Icmp( args.Argv( 1 ), "v3" ) &&
		   idStr::Icmp( args.Argv( 1 ), "v4" ) ) ) {
		common->Printf( "Load a map then run jkxEnhanceMap span|v3|v4\n" );
		return;
	}
	EndMap( );
	loaded = true;
	model  = args.Argv( 1 );
	model.ToLower( );
	LoadAll( "JKX" );
}
}
#endif
