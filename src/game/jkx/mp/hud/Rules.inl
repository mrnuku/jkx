// Copyright (C) 2026 JKX
const char *rulesMP_t::ViewPrefix( ) const {
	return section == 5 ? "page5_" : va( "page%d_%d_", section, selected );
}

const char *rulesMP_t::DescriptionPrefix( ) const {
	return section == 5 ? va( "page5_%d_%d_", selected, move ) : ViewPrefix( );
}

// Rules buttons change only the displayed topic. Hover shows the short
// descText and keeps the selected item's scroll position intact.
static int RulesCountMP( ) {
	const rulesMP_t &rules = controls.rules;
	return rules.page->GetInt( va( "page%d_count", rules.section ) );
}

static void RulesSectionMP( int section ) {
	rulesMP_t &rules = controls.rules;
	rules.section	 = section;
	rules.selected	 = section ? rules.page->GetInt( va( "page%d_initial", section ) ) : -1;
	rules.focus		 = -1;
	rules.move		 = -1;
	rules.lastClick	 = -1;
	rules.captured	 = false;
	rules.first = rules.count = rules.height = 0;
}

static bool OpenRulesMP( ) {
	if ( !controls.multiplayer || !controls.document ) {
		return false;
	}
	const idDict *page = gameLocal.FindEntityDefDict( controls.academy ? "jk3/hud/rules" : "jk2/hud/rules", false );
	if ( !page || page->GetInt( "page0_count" ) < 4 ) {
		return false;
	}
	controls.rules.page = page;
	RulesSectionMP( 0 );
	return true;
}

static idVec4 RulesViewMP( ) {
	const rulesMP_t &rules = controls.rules;
	return rules.section && rules.selected >= 0 ? rules.page->GetVec4( va( "%sview", rules.ViewPrefix( ) ) )
												: idVec4( 0, 0, 0, 0 );
}

static bool RulesContainsMP( const idVec4 &rect ) {
	return MenuRect( controls.x, controls.y, rect.x, rect.y, rect.z, rect.w );
}

static void RulesFrameMP( ) {
	rulesMP_t &rules = controls.rules;
	if ( !rules.page ) {
		return;
	}
	const idVec4 view = RulesViewMP( );
	rules.height	  = int( view.w );
	rules.lineHeight  = rules.height ? rules.page->GetInt( va( "%sheight", rules.ViewPrefix( ) ) ) : 0;
	if ( rules.lineHeight <= 0 || view.z <= 26 || view.w <= 50 ) {
		rules.count = 0;
		return;
	}
	const char	*token	  = rules.page->GetString( va( "%sdesc", rules.DescriptionPrefix( ) ) );
	const char	*text	  = *token ? common->GetLocalizedString( token ) : "";
	const int	 face	  = controls.academy ? 4 : 2;
	const float	 scale	  = controls.academy ? 1.f : .7f;
	const int	 width	  = int( view.z ) - 26;
	const char	*language = cvarSystem->GetCVarString( "sys_lang" );
	const bool	 unspaced = !idStr::Icmp( language, "japanese" ) || !idStr::Icmp( language, "chinese" ) ||
							!idStr::Icmp( language, "taiwanese" ) || !idStr::Icmp( language, "thai" );
	static idStr previous;
	static int	 previousWidth;
	static float previousScale;
	static bool	 previousUnspaced;
	const float	 size = jkxClassicMatchHud::MenuLabelWidth( "M", face ) * scale;
	if ( !rules.count || previous != text || previousWidth != width || previousScale != size ||
		 previousUnspaced != unspaced ) {
		previous		 = text;
		previousWidth	 = width;
		previousScale	 = size;
		previousUnspaced = unspaced;
		rules.count		 = 0;
		const int length = previous.Length( );
		for ( int at = 0; at < length && rules.count < 256; ) {
			scrollLineMP_t &line = rules.lines[ rules.count++ ];
			if ( controls.academy ) {
				line = ScrollLineJK3MP(
					text, at, unspaced, width, [ text, length ]( int start, int &cursor, unsigned int &ch ) {
						const int escape = idStr::ColorEscapeLength( text + cursor );
						cursor += escape ? escape : Max( 1, LangDict_DecodeUtf8( text + cursor, length - cursor, ch ) );
						return jkxClassicMatchHud::MenuLabelWidth( idStr( text, start, cursor ), 4 );
					} );
			} else {
				line = ScrollLineJK2MP( text, at, width, [ text, length ]( int start, int &cursor, unsigned int &ch ) {
					cursor += Max( 1, LangDict_DecodeUtf8( text + cursor, length - cursor, ch ) );
					return jkxClassicMatchHud::MenuLabelWidth( idStr( text, start, cursor ), 2 ) * .7f;
				} );
			}
		}
		rules.Scroll( rules.first );
	}
	if ( rules.captured && rules.capture.step && rules.capture.Repeat( gameLocal.realClientTime ) &&
		 RulesContainsMP( view ) ) {
		rules.Scroll( rules.first + rules.capture.step );
	}
}

static void RulesBackMP( bool button ) {
	const rulesMP_t &rules = controls.rules;
	ArenaMenuSoundMP( rules.EscapeCue( controls.academy, button ) ? "esc" : "button1" );
	// Both rules.menu files clear ui_rules_backout on open. No shipped
	// script raises it, so Outcast's deferred root exit always continues.
	if ( rules.section ) {
		RulesSectionMP( 0 );
	} else {
		CloseControls( );
	}
}

static bool RulesInputMP( const char *op, bool control ) {
	rulesMP_t &rules = controls.rules;
	if ( !rules.page ) {
		return false;
	}
	const bool	 moves	 = rules.section == 5;
	const int	 count	 = moves ? 2 : RulesCountMP( );
	const bool	 move	 = MenuEqual( op, "move" );
	const bool	 click	 = MenuEqual( op, "click" );
	const bool	 reverse = MenuEqual( op, "rightclick" );
	const bool	 middle	 = MenuEqual( op, "middleclick" );
	const bool	 pointer = click || reverse || middle;
	const bool	 enter	 = MenuEqual( op, "enter" );
	const idVec4 view	 = RulesViewMP( );
	const int	 y		 = controls.y - int( view.y );
	if ( move && rules.captured ) {
		if ( !rules.capture.step ) {
			rules.capture.Drag( y, int( view.w ), rules.Limit( ), rules.first );
		}
		return true;
	}
	rules.captured = false;
	if ( MenuEqual( op, "enddrag" ) ) {
		return true;
	}
	if ( MenuEqual( op, "close" ) || MenuEqual( op, "back" ) ) {
		RulesBackMP( false );
		return true;
	}
	const idStr	 prefix	 = va( "page%d_", rules.section );
	const idVec4 back	 = rules.page->GetVec4( prefix + "back_rect" );
	const bool	 hasBack = back.z > 0;
	if ( move || pointer ) {
		controls.pointer   = true;
		const int previous = rules.focus;
		rules.focus		   = -1;
		for ( int i = 0; i < count; ++i ) {
			const char *key = moves ? ( i ? "list_rect" : "type_rect" ) : va( "%d_rect", i );
			if ( RulesContainsMP( rules.page->GetVec4( prefix + key ) ) ) {
				rules.focus = i;
				break;
			}
		}
		if ( RulesContainsMP( back ) ) {
			rules.focus = count;
		} else if ( RulesContainsMP( view ) ) {
			rules.focus = count + 1;
		}
		if ( rules.focus >= 0 && rules.focus != previous ) {
			ArenaMenuSoundMP( "menuroam" );
		}
		if ( move ) {
			return true;
		}
	}
	const bool up	 = MenuEqual( op, "up" );
	const bool down	 = MenuEqual( op, "down" );
	const bool wheel = MenuEqual( op, "wheelup" ) || MenuEqual( op, "wheeldown" );
	if ( rules.focus == count + 1 && view.z > 0 && !MenuEqual( op, "tab" ) ) {
		if ( pointer && controls.x > view.x + view.z - 16 ) {
			rules.Press( y, middle, gameLocal.realClientTime );
		} else if ( up || down || wheel ) {
			const int step = up || MenuEqual( op, "wheelup" ) ? -1 : 1;
			rules.Scroll( rules.first + step * ( wheel && control && controls.academy ? 5 : 1 ) );
		} else if ( MenuEqual( op, "pageup" ) || MenuEqual( op, "pagedown" ) ) {
			rules.Scroll( rules.first + ( MenuEqual( op, "pageup" ) ? -1 : 1 ) * rules.Rows( ) );
		} else if ( MenuEqual( op, "home" ) || MenuEqual( op, "end" ) ) {
			rules.Scroll( MenuEqual( op, "home" ) ? 0 : rules.Limit( ) );
		}
		return true;
	}
	if ( up || down || MenuEqual( op, "tab" ) ) {
		controls.pointer = false;
		const int next	 = rules.StepFocus( count, hasBack, view.z > 0, up );
		if ( next >= 0 && next != rules.focus ) {
			rules.focus = next;
			ArenaMenuSoundMP( "menuroam" );
		}
		return true;
	}
	if ( rules.focus == count && hasBack && ( click || reverse || enter ) ) {
		RulesBackMP( true );
		return true;
	}
	if ( rules.focus < 0 || rules.focus >= count || middle ) {
		return true;
	}
	if ( moves && rules.focus == 0 &&
		 ( click || reverse || enter || MenuEqual( op, "previous" ) || MenuEqual( op, "next" ) ) ) {
		const int step = reverse || MenuEqual( op, "previous" ) ? -1 : 1;
		rules.selected = ( rules.selected + 6 + step ) % 6;
		rules.move	   = -1;
	} else if ( moves && rules.focus == 1 && ( click || reverse ) ) {
		const idVec4 list  = rules.page->GetVec4( "page5_list_rect" );
		const int	 index = ( controls.y - int( list.y ) - 2 ) / 16;
		if ( controls.x >= list.x + list.z - 16 || index < 0 ||
			 index >= rules.page->GetInt( va( "page5_%d_count", rules.selected ) ) ) {
			return true;
		}
		rules.move	= index;
		rules.first = rules.count = 0;
		const int  now			  = gameLocal.realClientTime;
		const bool twice		  = rules.lastClick >= 0 && now < rules.lastClick + 300;
		rules.lastClick			  = now;
		if ( !twice ) {
			return true;
		}
	} else if ( !moves && ( click || reverse || enter ) ) {
		ArenaMenuSoundMP( "button1" );
		if ( rules.section == 0 ) {
			const int target = rules.page->GetInt( va( "page0_%d_target", rules.focus ) );
			if ( target > 0 && target <= ( controls.academy ? 5 : 4 ) ) {
				RulesSectionMP( target );
			}
		} else {
			rules.selected = rules.focus;
		}
	} else {
		return true;
	}
	rules.first = rules.count = 0;
	if ( moves ) {
		ArenaMenuSoundMP( "button1" );
	}
	return true;
}
