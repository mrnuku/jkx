// Copyright (C) 2026 JKX
#if defined( JKX_NCNN )
#include "Schedule.h"
#include "Upscale.h"
#include "../setup/Setup.h"
#include "../../renderer/RendererModule.h"
#include <SDL3/SDL_keyboard.h>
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
idStr			generationModel;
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
LoadingProgress progress;

void Fetch( const char *material, const char *image ) {
	R_SkipEnhancement( material );
	next.material = material;
	next.image	  = image;
	if ( trace.GetBool( ) ) {
		common->Printf( "Enhance candidate %s %s\n", material, image );
	}
	cached = Lookup( image, model, base );
	if ( cached ) {
		return;
	}
	if ( !probed ) {
		int workers		= 0;
		probed			= true;
		generationModel = model;
		cacheOnly		= !Recommend( generationModel, workers, trace.GetBool( ) ) || generationModel == "original";
	}
	busy = !cacheOnly && Begin( image, generationModel, cached );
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
	const float t	   = ( all || cached ) ? 1.0f : idMath::ClampFloat( 0.0f, 1.0f, elapsedBlend / 1500.0f );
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

enum class Batch {
	CachedOnly,
	MapLoad,
	Console
};

void LoadAll( const char *map, Batch batch ) {
	// Freeze the work list before uploads change material eligibility. Keep
	// names only so counting the batch never loads images or probes the GPU.
	idList<Binding> items;
	char			material[ MAX_STRING_CHARS ];
	char			image[ MAX_STRING_CHARS ];
	while ( R_NextLoadedEnhancement( material, sizeof( material ), image, sizeof( image ) ) ) {
		Binding &item = items.Alloc( );
		item.material = material;
		item.image	  = image;
	}
	const int total = items.Num( );
	if ( !total ) {
		common->Printf( "JKX no eligible loaded materials\n" );
		return;
	}
	int hits	 = 0;
	int failures = 0;
	if ( batch == Batch::CachedOnly ) {
		// Leave misses unmarked so the visible-material walk can prioritize
		// them after loading. Never benchmark or run inference in this pass.
		const Uint64 start = SDL_GetTicks( );
		for ( int i = 0; i < total; ++i ) {
			// Verification and first-use uploads can outlast a loading frame.
			session->PacifierUpdate( );
			const Binding &item = items[ i ];
			idStr		   path;
			if ( !Lookup( item.image, model, path ) ) {
				continue;
			}
			const bool bound = R_ApplyEnhancement( item.material, item.image, path, 1.0f );
			if ( trace.GetBool( ) ) {
				common->Printf( "Enhance %s cached=1 applied=%d weight=1.00000\n", item.material.c_str( ), bound );
			}
			if ( bound ) {
				applied.Append( item );
				R_SkipEnhancement( item.material );
				++hits;
			} else {
				++failures;
			}
		}
		common->Printf( "JKX PBR: %d materials, %d cached, %d missing, 0 generated, %d binding failures (%u ms)\n",
						total, hits, total - hits - failures, failures, unsigned( SDL_GetTicks( ) - start ) );
		return;
	}
	const bool loading = batch == Batch::MapLoad;
	if ( !loading && !jkxSetup::BeginProgress( map, false, total ) ) {
		return;
	}
	// Arm on release so Escape held while leaving the menu cannot skip the batch.
	bool		 canSkip   = false;
	const Uint64 start	   = SDL_GetTicks( );
	int completed = 0;
	while ( completed < total ) {
		const Binding &item = items[ completed ];
		bool		   skip;
		if ( loading ) {
			// Publish before Fetch. Cache reads and uploads can pump loading frames
			// themselves, and inference can occupy many frames for a single image.
			progress = { completed, total, hits, -1 };
			if ( completed > 0 ) {
				const Uint64 remaining = ( SDL_GetTicks( ) - start ) * ( total - completed ) / completed;
				progress.secondsLeft   = static_cast<int>( ( remaining + 999 ) / 1000 );
			}
			session->PacifierUpdate( );
			const bool escape = SDL_GetKeyboardState( nullptr )[ SDL_SCANCODE_ESCAPE ];
			canSkip			  = canSkip || !escape;
			skip			  = canSkip && escape;
		} else {
			skip = !jkxSetup::Progress( completed, total, item.image.c_str( ) );
		}
		if ( skip ) {
			Cancel( );
			busy = false;
			base.Clear( );
			break;
		}
		if ( !busy && base.IsEmpty( ) ) {
			Fetch( item.material, item.image );
		}
		const int before = applied.Num( );
		Pump( SDL_GetTicks( ), true, true );
		if ( busy ) {
			SDL_Delay( 1 );
		} else {
			if ( applied.Num( ) == before ) {
				++failures;
			} else if ( cached ) {
				++hits;
			}
			++completed;
			if ( trace.GetBool( ) ) {
				common->Printf( "JKX materials %d/%d processed, %d applied\n", completed, total, applied.Num( ) );
			}
		}
	}
	if ( loading ) {
		progress = { };
	} else {
		if ( completed == total ) {
			jkxSetup::Progress( completed, total );
		}
		jkxSetup::EndProgress( );
	}
	common->Printf( "JKX PBR: %d/%d materials processed, %d cached, %d generated, %d failed or skipped\n", completed,
					total, hits, applied.Num( ) - hits, failures );
}
}

const LoadingProgress *MapProgress( ) {
	return progress.total ? &progress : nullptr;
}

void EndMap( ) {
	progress = { };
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
	generationModel.Clear( );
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
		LoadAll( map, Batch::MapLoad );
		return;
	}
	LoadAll( map, Batch::CachedOnly );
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
		char material[ MAX_STRING_CHARS ];
		char image[ MAX_STRING_CHARS ];
		if ( R_NextEnhancement( material, sizeof( material ), image, sizeof( image ) ) ) {
			Fetch( material, image );
		}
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
	LoadAll( cvarSystem->GetCVarString( "si_map" ), Batch::Console );
}
}
#endif
