#include "EffectFlash.h"

void idPlayerView::QueueEffectFlash( const char *name, const idVec3 &origin ) {
	const bool pulse	  = !idStr::Icmp( name, "effects/jk2/demp2_pulse" );
	const bool concussion = !idStr::Icmp( name, "effects/jk3/concussion_explosion" );
	const bool walker	  = !idStr::Icmp( name, "effects/jk3/atst/side_alt_explosion" );
	if ( !pulse && !concussion && !walker && idStr::Icmp( name, "effects/rocket_wall" ) &&
		 idStr::Icmp( name, "effects/jk3/ships/mine_impact" ) &&
		 idStr::Icmp( name, "effects/jk3/ships/conc_impact" ) ) {
		return;
	}
	idPlayer		   *viewer		 = gameLocal.GetLocalPlayer( );
	const renderView_t *view		 = viewer ? viewer->GetRenderView( ) : NULL;
	const float			rangeSquared = view ? ( origin - view->vieworg ).LengthSqr( ) : 0;
	if ( !jkx::FlashInRange( pulse, walker, concussion, rangeSquared ) ) {
		return;
	}
	const int now = gameLocal.time;
	for ( int i = effectFlashes.Num( ) - 1; i >= 0; --i ) {
		if ( now > effectFlashes[ i ].end ) {
			effectFlashes.RemoveIndex( i );
		}
	}
	effectFlash_t &flash = effectFlashes.Alloc( );
	flash.point			 = origin;
	flash.start			 = now + ( pulse ? 50 : 0 );
	flash.end			 = flash.start + ( pulse ? 120 : 200 );
	flash.pulse			 = pulse;
	flash.scale			 = -1.0f;
	flash.seed			 = now ^ effectFlashes.Num( );
	flash.color.Set( 0.6f, 0.5f, 0.4f );
	idRandom sample( flash.seed );
	if ( concussion ) {
		flash.end	  = now + 80 + int( 20 * sample.RandomFloat( ) );
		flash.color.x = 0.3176f * sample.RandomFloat( );
		flash.color.y = 0.7137f - 0.1215f * sample.RandomFloat( );
		flash.color.z = 0.9843f + 0.0157f * sample.RandomFloat( );
	} else if ( !pulse && jkx::FlashEcho( walker, rangeSquared, sample.RandomFloat( ) ) ) {
		effectFlash_t echo = flash;
		echo.start		   = now + 100 + int( 50 * sample.RandomFloat( ) );
		echo.end		   = echo.start + 150;
		effectFlashes.Append( echo );
	}
}

void idPlayerView::DrawEffectFlashes( const renderView_t &view ) {
	if ( !effectFlashes.Num( ) ) {
		return;
	}
	const int now	= gameLocal.time;
	idVec3	  total = vec3_origin;
	for ( int i = effectFlashes.Num( ) - 1; i >= 0; --i ) {
		effectFlash_t &flash = effectFlashes[ i ];
		if ( now > flash.end ) {
			effectFlashes.RemoveIndex( i );
			continue;
		}
		if ( now < flash.start ) {
			continue;
		}
		if ( flash.scale < 0.0f ) {
			idVec3		direction = flash.point - view.vieworg;
			const float distance  = direction.Normalize( );
			flash.scale			  = jkx::FlashScale( distance, direction * view.viewaxis[ 0 ],
													 gameLocal.GameVariant( ) == jkx::gameVariant_t::JK3MP );
		}
		const int age = now - flash.start;
		idVec3	  rgb;
		if ( flash.pulse ) {
			idRandom initial( flash.seed );
			idRandom sample( flash.seed + age );
			rgb.Set( 0.7843f + 0.2157f * initial.RandomFloat( ), 1.0f, 1.0f );
			rgb *= jkx::PulseFlashWeight( age, sample.RandomFloat( ) );
		} else {
			// rocket/explosion uses the wave weight on a black start color.
			rgb = flash.color;
			rgb *= 1.0f - idMath::Cos( age * ( 5.5f * idMath::PI * 0.001f ) );
		}
		rgb *= flash.scale;
		for ( int channel = 0; channel < 3; ++channel ) {
			total[ channel ] += jkx::FlashChannel( rgb[ channel ] );
		}
	}
	if ( total == vec3_origin ) {
		return;
	}
	total.Clamp( vec3_origin, idVec3( 1, 1, 1 ) );
	if ( cvarSystem->GetCVarBool( "ui_reducedFlashing" ) ) {
		total *= 0.4f;
	}
	// The nearest, depth-disabled whiteFlash covers the viewport. Keep
	// the border and HUD outside that additive stage.
	const bool viewport = renderSystem->GetUseUIViewportFor2D( );
	renderSystem->SetUseUIViewportFor2D( false );
	renderSystem->SetColor4( total.x, total.y, total.z, 1.0f );
	renderSystem->DrawStretchPic( view.x, view.y, view.width, view.height, 0, 0, 1, 1,
								  declManager->FindMaterial( "jkx/effects/white_flash" ) );
	renderSystem->SetColor4( 1, 1, 1, 1 );
	renderSystem->SetUseUIViewportFor2D( viewport );
}
