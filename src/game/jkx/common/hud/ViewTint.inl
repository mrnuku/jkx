// Copyright (C) 2026 JKX
#include "ViewTint.h"

static void DrawStatusTint( float red, float green, float blue, float alpha ) {
	if ( alpha <= 0.0f ) {
		return;
	}
	const bool viewport = renderSystem->GetUseUIViewportFor2D( );
	renderSystem->SetUseUIViewportFor2D( false );
	renderSystem->SetColor4( red, green, blue, alpha );
	renderSystem->DrawStretchPic( 0, 0, SCREEN_WIDTH, SCREEN_HEIGHT, 0, 0, 1, 1,
								  declManager->FindMaterial( "_white" ) );
	renderSystem->SetColor4( 1, 1, 1, 1 );
	renderSystem->SetUseUIViewportFor2D( viewport );
}

void jkx::viewTint_t::Draw( int now, bool thirdPerson, bool raging, bool recovering, bool absorbing, bool protecting,
							bool carrying ) {
	if ( now < time ) {
		*this = viewTint_t( );
	}
	time = now;
	float		red;
	const float alpha = Rage( now, thirdPerson, raging, recovering, red );
	const float grey  = red < 0.7f ? 0.2f : 0.0f;
	DrawStatusTint( red, grey, grey, alpha );
	DrawStatusTint( 0, 0, 0.7f, absorb.Update( now, absorbing, thirdPerson ) * 0.5f );
	DrawStatusTint( 0, 0.7f, 0, protect.Update( now, protecting, thirdPerson ) * 0.5f );
	DrawStatusTint( 0.7f, 0.7f, 0, ysalamiri.Update( now, carrying, thirdPerson ) * 0.5f );
}
