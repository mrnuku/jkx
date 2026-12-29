// Copyright (C) 2026 JKX
#include "CreditRoll.inl"

static bool Session_JediCredits( idUserInterface &gui, int now ) {
	const idDict &state = gui.State( );
	if ( !state.GetBool( "jedi.credits" ) )
		return false;
	const int			   title   = jkx::ParseHome( state.GetString( "jedi.variant" ) ).title;
	const idDeclEntityDef *credits = static_cast<const idDeclEntityDef *>(
		declManager->FindType( DECL_ENTITYDEF, va( "jk%d_credits", title ), false ) );
	const int elapsed = Max( 0, now - state.GetInt( "jedi.creditStart" ) );
	if ( !credits || !jkx::PublishCreditRoll( gui, credits->dict, elapsed, 14.f, 240 ) ) {
		gui.SetStateString( "jedi.route", "creditsBack" );
		return true;
	}
	gui.StateChanged( now );
	return false;
}
