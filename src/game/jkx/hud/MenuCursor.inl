#include "MenuCursor.h"

namespace jkx {
static idUserInterface *menuPointer;
static idUserInterface *failurePanels;

// Outcast ui.shader uses the same permutation for both random stages
// and 1D time samples of R_NoiseGet4f for the middle layer's stretch.
// Recreate the Windows release's seeded table without reseeding game RNG.
struct cursorNoise_t {
	float values[ 256 ];
	int	  permutation[ 256 ];

	static float Sample( unsigned &seed ) {
		seed = seed * 214013u + 2531011u;
		return float( ( seed >> 16 ) & 32767 ) / 32767.f;
	}

	cursorNoise_t( ) {
		unsigned seed = 1001;
		for ( int i = 0; i < 256; ++i ) {
			values[ i ]		 = Sample( seed ) * 2 - 1;
			permutation[ i ] = int( Sample( seed ) * 255 );
		}
	}

	float At( int point ) const {
		return values[ permutation[ permutation[ permutation[ permutation[ point & 255 ] ] ] ] ];
	}

	float Stretch( int now ) const {
		const int	point	 = now / 100;
		const float fraction = ( now % 100 ) * .01f;
		return 1.f + .02f * ( At( point ) * ( 1 - fraction ) + At( point + 1 ) * fraction );
	}
};

void ReleaseMenuArt( ) {
	if ( menuPointer ) {
		uiManager->DeAlloc( menuPointer );
		menuPointer = nullptr;
	}
	if ( failurePanels ) {
		uiManager->DeAlloc( failurePanels );
		failurePanels = nullptr;
	}
}

void DrawMenuCursor( bool academy, bool multiplayer, float x, float y, bool centered ) {
	if ( !menuPointer ) {
		menuPointer = uiManager->FindGui( "guis/hud/classic_cursor.rui", true, true );
		if ( !menuPointer ) {
			return;
		}
	}
	const int	now	 = multiplayer ? gameLocal.realClientTime : Sys_Milliseconds( );
	const float size = CursorExtent( academy, multiplayer );
	float		sx	 = 1.f;
	float		sy	 = 1.f;
	if ( centered ) {
		const float ratio = ( 640.f * Max( 1, renderSystem->GetScreenHeight( ) ) ) /
							( 480.f * Max( 1, renderSystem->GetScreenWidth( ) ) );
		sx				  = Min( 1.f, ratio );
		sy				  = Min( 1.f, 1.f / ratio );
	}
	menuPointer->SetStateFloat( "x", 320 + ( x - 320 ) * sx );
	menuPointer->SetStateFloat( "y", 240 + ( y - 240 ) * sy );
	menuPointer->SetStateFloat( "w", size * sx );
	menuPointer->SetStateFloat( "h", size * sy );
	menuPointer->SetStateBool( "academy", academy );
	if ( academy ) {
		menuPointer->SetStateFloat( "light", .5f + .35f * idMath::Sin( ( now % 5000 ) * .0006f * idMath::TWO_PI ) );
		menuPointer->SetStateFloat( "stretch", 1.f );
	} else {
		static const cursorNoise_t noise;
		const bool				   bright = noise.values[ noise.permutation[ now & 255 ] ] <= 0;
		menuPointer->SetStateFloat( "light", bright ? .75f : .5f );
		menuPointer->SetStateFloat( "flare", bright ? .6f : .5f );
		menuPointer->SetStateFloat( "stretch", noise.Stretch( now ) );
	}
	renderSystem->SetColor( colorWhite );
	menuPointer->StateChanged( now );
	menuPointer->Redraw( now );
	renderSystem->SetColor( colorWhite );
}

void DrawFailurePanels( int focus ) {
	if ( !failurePanels ) {
		failurePanels = uiManager->FindGui( "guis/hud/mission_failed.rui", true, true );
		if ( !failurePanels ) {
			return;
		}
		failurePanels->SetStateString( "glow",
									   declManager->FindMaterial( "jk3/classic/menu_buttonback" )->ImageName( ) );
	}
	failurePanels->SetStateInt( "choice", focus );
	failurePanels->StateChanged( gameLocal.realClientTime );
	failurePanels->Redraw( gameLocal.realClientTime );
	renderSystem->SetColor( colorWhite );
}
} // namespace jkx
