// Copyright (C) 2026 JKX
#include "ViewTint.h"

void jkx::viewTint_t::Draw( int now, bool thirdPerson, bool raging, bool recovering, bool absorbing, bool protecting,
							bool carrying ) {
	if ( now < time ) {
		*this = viewTint_t( );
	}
	time = now;
	float		red;
	const float alpha = Rage( now, thirdPerson, raging, recovering, red );
	const float absorption = absorb.Update( now, absorbing, thirdPerson );
	const float protection = protect.Update( now, protecting, thirdPerson );
	const float carried	   = ysalamiri.Update( now, carrying, thirdPerson );
	if ( alpha <= 0 && absorption <= 0 && protection <= 0 && carried <= 0 )
		return;
	idUserInterface *gui = StatusDocument( STATUS_TINT );
	if ( !gui )
		return;
	gui->SetStateFloat( "rage", alpha );
	gui->SetStateFloat( "red", red );
	gui->SetStateFloat( "absorb", absorption );
	gui->SetStateFloat( "protect", protection );
	gui->SetStateFloat( "ysalamiri", carried );
	gui->StateChanged( now );
	const bool viewport = renderSystem->GetUseUIViewportFor2D( );
	renderSystem->SetUseUIViewportFor2D( false );
	gui->Redraw( now );
	renderSystem->SetUseUIViewportFor2D( viewport );
}
