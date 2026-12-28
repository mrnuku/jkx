// The front end has no active game world. Read the same imported Rules
// pages as the in-game controls, including each button's named show target.
static const char *Session_ArenaRuleText( const idDict &rules, const char *field ) {
	const char *key = rules.GetString( field );
	return *key ? common->GetLanguageDict( )->GetString( key ) : "";
}

static void Session_ArenaRules( idUserInterface *gui, bool academy, int page, int choice ) {
	const idDeclEntityDef *decl = static_cast<const idDeclEntityDef *>(
		declManager->FindType( DECL_ENTITYDEF, academy ? "jk3/hud/rules" : "jk2/hud/rules", false, true ) );
	const idDict  empty;
	const idDict &rules = decl ? decl->dict : empty;
	if ( !decl || page < 0 || page > ( academy ? 5 : 4 ) ) {
		page = 0;
	}
	const bool moves   = page == 5;
	const int  initial = rules.GetInt( va( "page%d_initial", page ) );
	int		   stance  = 0;
	if ( moves ) {
		// Moving to another stance clears the move and its description.
		stance = choice < 0 ? initial : gui->State( ).GetInt( "play.stance" );
		if ( choice >= 100 && choice < 106 ) {
			stance = choice - 100;
		}
		if ( stance < 0 || stance >= 6 ) {
			stance = 0;
		}
	}
	const idStr prefix	 = moves ? va( "page5_%d_", stance ) : va( "page%d_", page );
	const int	count	 = rules.GetInt( va( "%scount", prefix.c_str( ) ) );
	int			selected = choice < 0 && !moves ? initial : choice;
	if ( !page || selected < 0 || selected >= count || selected >= 15 ) {
		selected = -1;
	}
	gui->SetStateInt( "play.page", page );
	gui->SetStateInt( "play.selected", selected );
	gui->SetStateInt( "play.stance", stance );
	gui->SetStateString( "play.heading", Session_ArenaRuleText( rules, va( "page%d_header", page ) ) );
	gui->SetStateString(
		"play.desc", selected < 0 ? "" : Session_ArenaRuleText( rules, va( "%s%d_desc", prefix.c_str( ), selected ) ) );
	for ( int i = 0; i < 15; ++i ) {
		const char *text = i < count ? Session_ArenaRuleText( rules, va( "%s%d_text", prefix.c_str( ), i ) ) : "";
		const char *hint = i < count ? Session_ArenaRuleText( rules, va( "%s%d_hint", prefix.c_str( ), i ) ) : "";
		gui->SetStateString( va( "play.row%d", i ), text );
		gui->SetStateString( va( "play.hint%d", i ), hint );
	}
	for ( int i = 0; i < 6; ++i ) {
		const char *type = moves ? Session_ArenaRuleText( rules, va( "page5_%d_text", i ) ) : "";
		gui->SetStateString( va( "play.type%d", i ), type );
	}
	// Bacta has two pictures. Clear both the source and all bounds when
	// switching to a topic with fewer pictures or no initial selection.
	for ( int i = 0; i < 2; ++i ) {
		idStr image;
		float rect[ 4 ] = { };
		if ( selected >= 0 && !moves ) {
			const char *suffix = i ? "2" : "";
			const char *icon   = rules.GetString( va( "%s%d_icon%s", prefix.c_str( ), selected, suffix ) );
			const char *bounds = rules.GetString( va( "%s%d_iconrect%s", prefix.c_str( ), selected, suffix ) );
			float		x, y, w, h;
			if ( *icon && sscanf( bounds, "%f %f %f %f", &x, &y, &w, &h ) == 4 && w > 0 && h > 0 ) {
				image	  = va( "q4-decl/%s", icon );
				rect[ 0 ] = x;
				rect[ 1 ] = y;
				rect[ 2 ] = w;
				rect[ 3 ] = h;
			}
		}
		gui->SetStateString( va( "play.icon%d", i ), image.c_str( ) );
		for ( int axis = 0; axis < 4; ++axis ) {
			gui->SetStateFloat( va( "play.icon%d%c", i, "XYWH"[ axis ] ), rect[ axis ] );
		}
	}
}
