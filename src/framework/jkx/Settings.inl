// Copyright (C) 2026 JKX
// UI_DrawGLInfo has four header lines in single-player. Backend-specific
// device names remain useful on Vulkan, but GL extensions do not.
static void Session_CampaignDriver( idUserInterface *gui ) {
	const glconfig_t &config  = renderSystem->GetGLConfig( );
	const bool		  gl	  = config.glVersion > 0;
	const char		 *vendor  = config.vendor_string ? config.vendor_string : "";
	const char		 *version = config.version_string ? config.version_string : "";
	const char		 *device  = config.renderer_string ? config.renderer_string : "";
	gui->SetStateString( "jk.driver0", gl ? va( "GL_VENDOR: %s", vendor ) : vendor );
	gui->SetStateString( "jk.driver1", va( "%s%s: %s", gl ? "GL_VERSION: " : "", version, device ) );
	gui->SetStateString( "jk.driver2", gl ? "GL_PIXELFORMAT:" : "" );
	idStr format;
	if ( gl ) {
		format = common->GetLocalizedString( "#str_989925" );
		format.Replace( "{c}", va( "%d", config.colorBits ) );
		format.Replace( "{d}", va( "%d", config.depthBits ) );
		format.Replace( "{s}", va( "%d", config.stencilBits ) );
	}
	gui->SetStateString( "jk.driver3", format.c_str( ) );
	const char *at = gl ? config.extensions_string : NULL;
	for ( int i = 0; i < jkx::DriverRows( false, 280 ); ++i ) {
		char extension[ 256 ];
		jkx::NextDriverExtension( at, extension, sizeof( extension ) );
		gui->SetStateString( va( "jk.driver%d", i + 4 ), extension );
	}
}

// Outcast PC setup.menu shares FEEDER_Q3HEADS with the in-game editor.
// Rows are relative to the selected skin. Only converted names can enter userinfo.
static bool Session_OutcastProfile( idUserInterface *gui, int action, int selection = -1 ) {
	const idDeclEntityDef *decl = static_cast<const idDeclEntityDef *>(
		declManager->FindType( DECL_ENTITYDEF, "jk2/hud/player_setup", false, true ) );
	if ( !decl ) {
		return false;
	}
	const idDict &page	  = decl->dict;
	const int	  count	  = page.GetInt( "headcount" );
	const idStr	  model	  = cvarSystem->GetCVarString( "model" );
	const char	 *skins[] = { "default", "red", "blue" };
	int			  skin	  = 0;
	const int	  slash	  = model.Find( '/' );
	const idStr	  family  = slash < 0 ? model : model.Left( slash );
	if ( slash >= 0 ) {
		for ( int i = 1; i < 3; ++i ) {
			if ( !idStr::Icmp( model.c_str( ) + slash + 1, skins[ i ] ) ) {
				skin = i;
			}
		}
	}
	const bool changeSkin = action == 2 || action == -2;
	if ( changeSkin ) {
		skin = selection >= 0 ? selection : ( skin + ( action < 0 ? 2 : 1 ) ) % 3;
	}
	int			selected = -1;
	idList<int> heads;
	for ( int i = 0; i < count; ++i ) {
		const idStr head  = page.GetString( va( "head%d", i ) );
		const int	split = head.Find( '/' );
		if ( split <= 0 || idStr::Icmp( head.c_str( ) + split + 1, skins[ skin ] ) ) {
			continue;
		}
		if ( !idStr::Icmp( head.Left( split ), family ) ) {
			selected = heads.Num( );
		}
		heads.Append( i );
	}
	if ( !heads.Num( ) ) {
		return false;
	}
	if ( selected < 0 ) {
		selected = cvarSystem->GetCVarInteger( "ui_selectedModelIndex" );
		if ( selected < 0 || selected >= heads.Num( ) ) {
			selected = 0;
		}
	}
	const int last	= Max( 0, heads.Num( ) - 4 );
	int		  first = !action || changeSkin ? selected : gui->State( ).GetInt( "jk.firstHead" );
	if ( action == 3 || action == -3 ) {
		first += action / 3;
	}
	first = Min( last, Max( 0, first ) );
	if ( action >= 4 && action <= 7 ) {
		selected = first + action - 4;
		if ( selected >= heads.Num( ) ) {
			return false;
		}
	}
	if ( changeSkin || ( action >= 4 && action <= 7 ) ) {
		const idStr head = page.GetString( va( "head%d", heads[ selected ] ) );
		cvarSystem->SetCVarString( "model", head );
		cvarSystem->SetCVarString( "team_model", head );
		cvarSystem->SetCVarInteger( "ui_selectedModelIndex", selected );
	}
	if ( action == 8 ) {
		const idStr name = gui->State( ).GetString( "jk.playerName" );
		if ( !name.IsEmpty( ) && name.Length( ) <= RETAINED_MP_NAME_BYTES ) {
			cvarSystem->SetCVarString( "ui_name", name );
			cvarSystem->SetCVarString( "gui_ui_name", name );
		}
	}
	int saber = cvarSystem->GetCVarInteger( "color1" );
	if ( action == 1 || action == -1 ) {
		saber = selection >= 0 ? selection : saber + action;
		saber = saber > 5 ? 0 : saber < 0 ? 5 : saber;
		cvarSystem->SetCVarInteger( "color1", saber );
	}
	gui->SetStateString( "jk.playerName", cvarSystem->GetCVarString( "ui_name" ) );
	gui->SetStateInt( "jk.skin", skin );
	gui->SetStateInt( "jk.bladeColor", saber );
	gui->SetStateInt( "jk.firstHead", first );
	gui->SetStateInt( "jk.lastHead", last );
	gui->SetStateInt( "jk.thumb", 347 * 3 / 2 + ( last ? 288 * first / last : 0 ) );
	gui->SetStateInt( "jk.selectedHead", selected - first );
	gui->SetStateString( "jk.blade", va( "q4-decl/%s", page.GetString( va( "saber%d", saber ) ) ) );
	for ( int i = 0; i < 4; ++i ) {
		const idStr field = va( "jk.head%d", i );
		const char *icon  = first + i < heads.Num( ) ? page.GetString( va( "head%d_icon", heads[ first + i ] ) ) : "";
		gui->SetStateString( field, *icon ? va( "q4-decl/%s", icon ) : "" );
	}
	return true;
}

// Resolve the displayed value from the converted multi list. Raven's
// Item_Multi_FindCvarByValue steps from entry zero for an unknown cvar.
// Opening the menu alone must never replace a custom value.
static void Session_CampaignOptions( idUserInterface *gui, bool academy, int request, int selection = -1 ) {
	const bool			   more	 = gui->State( ).GetBool( "jk.video2" );
	const bool			   arena = gui->State( ).GetBool( "jk.arena" );
	const char			  *bank	 = arena ? ( academy ? "jk3/hud/controls_mp" : "jk2/hud/controls_mp" )
										 : ( academy ? "jk3/hud/controls_sp" : "jk2/hud/controls_sp" );
	const idDeclEntityDef *decl =
		static_cast<const idDeclEntityDef *>( declManager->FindType( DECL_ENTITYDEF, bank, false, true ) );
	if ( !decl ) {
		return;
	}
	const idDict &page	   = decl->dict;
	const bool	  censored = cvarSystem->GetCVarBool( "ui_iscensored" );
	const int	  delta	   = academy && request < 0 ? -1 : 1;
	gui->SetStateBool( "jk.censored", censored );
	if ( more ) {
		gui->SetStateInt( "jk.gamma", int( cvarSystem->GetCVarFloat( "r_gamma" ) * 100.0f + 0.5f ) );
		gui->SetStateBool( "jk.filterAvailable", renderSystem->GetGLConfig( ).anisotropicAvailable );
		gui->SetStateInt( "jk.filter", cvarSystem->GetCVarInteger( "image_anisotropy" ) );
	}
	for ( int row = more ? 37 : 44; row <= ( more ? 43 : arena ? 62 : 55 ); ++row ) {
		const bool	change = request == row || request == -row;
		const idStr field  = va( "jk.choice%d", row );
		if ( row == 51 ) {
			const char *language = cvarSystem->GetCVarString( "sys_lang" );
			int			current	 = 0;
			for ( int i = 0; i < jkx::SetupLanguageCount; ++i ) {
				if ( !idStr::Icmp( language, jkx::setupLanguages[ i ] ) ) {
					current = i;
					break;
				}
			}
			if ( change ) {
				if ( selection >= 0 ) {
					if ( selection >= jkx::SetupLanguageCount )
						return;
					current = selection;
				} else if ( !academy && cvarSystem->GetCVarBool( "ui_hidelang" ) ) {
					current = current == 0 ? jkx::SetupLanguageCount - 1 : 0;
				} else {
					current = ( current + delta + jkx::SetupLanguageCount ) % jkx::SetupLanguageCount;
				}
				cvarSystem->SetCVarString( "sys_lang", jkx::setupLanguages[ current ] );
				cmdSystem->BufferCommandText( CMD_EXEC_APPEND, "reloadLanguage\n" );
			}
			gui->SetStateInt( field, current );
			continue;
		}
		if ( row == 52 ) {
			const bool demo = cvarSystem->GetCVarInteger( "com_demo" ) == 1;
			gui->SetStateBool( "jk.hideVoice", demo );
			const char *bank	= cvarSystem->GetCVarString( "s_language" );
			int			current = 0;
			for ( int i = 0; i < jkx::VoiceLanguageCount; ++i ) {
				if ( !idStr::Icmp( bank, jkx::voiceLanguages[ i ] ) ) {
					current = i;
					break;
				}
			}
			if ( change && !demo ) {
				if ( selection >= jkx::VoiceLanguageCount )
					return;
				current = selection >= 0 ? selection
										 : ( current + delta + jkx::VoiceLanguageCount ) % jkx::VoiceLanguageCount;
				cvarSystem->SetCVarString( "s_language", jkx::voiceLanguages[ current ] );
			}
			gui->SetStateInt( field, current );
			continue;
		}
		// Both setup.menu files expose a binary cl_allowDownload. Keep the
		// native Always setting on open. Enabling here requests a prompt.
		if ( arena && row == 62 ) {
			const bool enabled = cvarSystem->GetCVarInteger( "net_clientDownload" ) != 0;
			if ( change ) {
				cvarSystem->SetCVarInteger( "net_clientDownload", enabled ? 0 : 1 );
			}
			gui->SetStateInt( field, change ? !enabled : enabled );
			continue;
		}
		// Only ingame_setup.menu retires Academy flares. The front
		// end still exposes that control under the video2 group.
		if ( arena && ( row == 38 || row == 61 ) ) {
			continue;
		}
		const char *option =
			arena && !more ? jkx::ArenaOptionName( row, academy ) : jkx::CampaignOptionName( row, academy, censored );
		if ( !option ) {
			continue;
		}
		const int raw	  = cvarSystem->GetCVarInteger( option );
		const int current = arena && !more ? jkx::ArenaOptionValue( row, raw ) : jkx::CampaignOptionValue( row, raw );
		// Outcast puts Sync in Video 2 on the front end, outside the in-game list.
		const int count = row == 41 ? 2 : page.GetInt( va( "setup%d_count", row ) );
		if ( count < 1 || count > 7 ) {
			gui->SetStateInt( field, -1 );
			continue;
		}
		int index = -1;
		for ( int i = 0; i < count; ++i ) {
			if ( ( row == 41 ? i : page.GetInt( va( "setup%d_choice%d_value", row, i ) ) ) == current ) {
				index = i;
				break;
			}
		}
		if ( change && ( !more || !GraphicsOverride( option ) ) ) {
			if ( selection >= count )
				return;
			const int	next  = selection >= 0 ? selection : ( Max( index, 0 ) + delta + count ) % count;
			const idStr key	  = va( "setup%d_choice%d_value", row, next );
			const int	value = row == 41 ? next : page.GetInt( key );
			if ( ( row == 41 || page.FindKey( key ) ) && jkx::CampaignOptionAllowed( row, value ) ) {
				cvarSystem->SetCVarInteger( option, row == 40 ? value + 1 : value );
				index = next;
			}
		}
		gui->SetStateInt( field, index );
	}
}

void idSessionLocal::OpenClassicPauseSettings( int title ) {
	if ( !mapSpawned || guiActive || ( title != 2 && title != 3 ) ||
		 idStr::Icmp( cvarSystem->GetCVarString( "fs_game" ), "jkx" ) ) {
		return;
	}
	idUserInterface *page = RetainedSettingsPage( );
	if ( page ) {
		Session_ResetCampaignSetup( page );
		page->SetStateInt( "jk.setup", title );
		page->SetStateBool( "jk.paused", true );
		page->SetStateBool( "jk.arena", IsMultiplayer( ) );
		if ( title == 2 ) {
			Session_PublishOutcastLogo( page );
		}
		if ( OpenRetainedSettingsPage( NULL ) ) {
			return;
		}
	}
	cmdSystem->BufferCommandText( CMD_EXEC_INSERT, "classicControls pause\n" );
}

bool idSessionLocal::HandleClassicSettingsRequest( idUserInterface *gui, const char *request ) {
	const int setupTitle = gui->State( ).GetInt( "jk.setup" );
	if ( setupTitle == 2 || setupTitle == 3 ) {
		const bool	arenaSetup	 = gui->State( ).GetBool( "jk.arena" );
		const char *buttonSound	 = setupTitle == 2 ? "sound/jk2/interface/button1" : "sound/jk3/interface/button1";
		const char *sectionSound = setupTitle == 3 && !arenaSetup ? "jk3/hud_select" : buttonSound;
		const bool	resumed		 = gui->State( ).GetBool( "jk.resume" );
		if ( gui->State( ).GetBool( "jk.reset" ) ) {
			const bool yes	  = !idStr::Icmp( request, "settingsDefaults" );
			const bool cancel = !idStr::Icmp( request, "jkDefaultsNo" ) || !idStr::Icmp( request, "settingsBack" );
			if ( !yes && !cancel ) {
				return true;
			}
			gui->SetStateBool( "jk.reset", false );
			gui->SetStateString( "jk.route", "" );
			if ( menuSoundWorld ) {
				menuSoundWorld->PlayShaderDirectly( setupTitle == 3 && !arenaSetup && !yes ? "sound/jk3/interface/esc"
																						   : buttonSound );
			}
			if ( yes ) {
				HandleMainMenuCommands( "exec cvar_restart ; resetdefaults ; exec s_restart" );
			}
			HandleRetainedSettingsPageRequest( gui, "settingsBack" );
			return true;
		}
		if ( !idStr::Icmp( request, "settingsDefaults" ) ) {
			return true;
		}
		if ( gui->State( ).GetBool( "jk.confirm" ) ) {
			const bool yes = !idStr::Icmp( request, "jkApplyYes" );
			const bool no  = !idStr::Icmp( request, "jkApplyNo" ) || !idStr::Icmp( request, "settingsBack" );
			if ( !yes && !no ) {
				return true;
			}
			gui->SetStateBool( "jk.confirm", false );
			if ( menuSoundWorld ) {
				menuSoundWorld->PlayShaderDirectly( yes || arenaSetup || setupTitle == 2 ? buttonSound
																						 : "sound/jk3/interface/esc" );
			}
			if ( yes ) {
				Session_CampaignVideo( gui, 1 );
				gui->SetStateString( "jk.route", "" );
			}
			gui->StateChanged( common->GetPresentationTime( ) );
			if ( yes ) {
				HandleRetainedSettingsPageRequest( gui, "settingsBack" );
			}
			return true;
		}
		if ( gui->State( ).GetBool( "jk.defer" ) ) {
			const bool apply   = !idStr::Icmp( request, "jkKeep" );
			const bool discard = !idStr::Icmp( request, "jkDiscard" );
			const bool escape  = !idStr::Icmp( request, "settingsBack" );
			if ( !apply && !discard && !escape ) {
				return true;
			}
			// Script_Defer resumes only the action tail. Clear the guard before
			// replay so the original section can open exactly once.
			const idStr tail = gui->State( ).GetString( "jk.tail" );
			gui->SetStateString( "jk.tail", "" );
			// Both arena vid_warning menus run the deferred action on
			// Escape as well as No. Campaign Escape reopens Setup instead.
			const bool arena  = gui->State( ).GetBool( "jk.arena" );
			const bool resume = discard || ( arena && escape );
			if ( menuSoundWorld ) {
				const char *button = setupTitle == 2 ? "sound/jk2/interface/button1" : "sound/jk3/interface/button1";
				menuSoundWorld->PlayShaderDirectly( setupTitle == 3 && !arena && !apply ? "sound/jk3/interface/esc"
																						: button );
				// The separate onClose sound is absent only in Academy SP.
				if ( setupTitle == 2 || arena ) {
					menuSoundWorld->PlayShaderDirectly( button );
				}
			}
			if ( !resume ) {
				gui->SetStateString( "jk.route", "" );
			}
			gui->SetStateBool( "jk.defer", false );
			Session_CampaignVideo( gui, apply ? 1 : 0 );
			gui->StateChanged( common->GetPresentationTime( ) );
			if ( apply || ( resume && !tail.IsEmpty( ) ) ) {
				gui->SetStateBool( "jk.resume", resume );
				HandleRetainedSettingsPageRequest( gui, apply ? "settingsBack" : tail.c_str( ) );
				gui->SetStateBool( "jk.resume", false );
			}
			return true;
		}
		if ( gui->State( ).GetBool( "jk.video" ) ) {
			const char *const verbs[] = { "jkQuality", "jkShadow", "jkSun", "jkAA" };
			const int		  rows[]  = { 17, 18, 19, 27 };
			int				  field, option;
			if ( Session_RetainedValueRequest( request, verbs, 4, field, option ) ) {
				const int row = rows[ field ];
				if ( option >= 0 && option < ( row == 17 ? 5 : classicGraphics[ row - 18 ].count ) ) {
					ClassicGraphicsDraft( gui, row, option );
					gui->StateChanged( common->GetPresentationTime( ) );
					if ( menuSoundWorld )
						menuSoundWorld->PlayShaderDirectly( buttonSound );
				}
				return true;
			}
		}
		if ( !idStr::Icmp( request, "jkVideo" ) ) {
			const int row = gui->State( ).GetInt( "jk.videoRow" );
			if ( row && ( !gui->State( ).GetBool( "jk.video" ) || row == 1 || row < -27 || row > 27 ||
						  gui->State( ).GetInt( "jk.optionTitle" ) != setupTitle ) ) {
				return true;
			}
			if ( menuSoundWorld && !resumed ) {
				menuSoundWorld->PlayShaderDirectly( row ? buttonSound : sectionSound );
			}
			if ( !row && gui->State( ).GetBool( "jk.video" ) && gui->State( ).GetBool( "jk.dirty" ) ) {
				gui->SetStateString( "jk.tail", request );
				gui->SetStateBool( "jk.defer", true );
			} else {
				Session_CampaignVideo( gui, row );
			}
			gui->StateChanged( common->GetPresentationTime( ) );
			return true;
		}
		if ( gui->State( ).GetBool( "jk.video" ) && gui->State( ).GetBool( "jk.dirty" ) ) {
			if ( !idStr::Icmp( request, "jkApply" ) ) {
				if ( menuSoundWorld ) {
					menuSoundWorld->PlayShaderDirectly( setupTitle == 2 ? "sound/jk2/interface/button1"
																		: "sound/jk3/interface/button1" );
				}
				gui->SetStateBool( "jk.confirm", true );
			} else if ( !idStr::Icmp( request, "jkPlayer" ) || !idStr::Icmp( request, "jkMixer" ) ||
						!idStr::Icmp( request, "jkOptions" ) || !idStr::Icmp( request, "settingsControls" ) ||
						!idStr::Icmp( request, "settingsDisplay" ) || !idStr::Icmp( request, "settingsGame" ) ||
						!idStr::Icmp( request, "settingsBack" ) || !idStr::Icmp( request, "jkMods" ) ||
						!idStr::Icmp( request, "jkDefaultsPage" ) ) {
				if ( menuSoundWorld &&
					 ( !idStr::Icmp( request, "jkMods" ) || !idStr::Icmp( request, "jkDefaultsPage" ) ||
					   !idStr::Icmp( request, "jkPlayer" ) || !idStr::Icmp( request, "jkMixer" ) ||
					   ( !idStr::Icmp( request, "jkOptions" ) &&
						 ( arenaSetup || gui->State( ).GetInt( "jk.option" ) == 35 ) ) ) ) {
					menuSoundWorld->PlayShaderDirectly( sectionSound );
				}
				gui->SetStateString( "jk.tail", request );
				gui->SetStateBool( "jk.defer", true );
			}
			gui->StateChanged( common->GetPresentationTime( ) );
			return true;
		}
		if ( gui->State( ).GetBool( "jk.driver" ) ) {
			const bool escape = !idStr::Icmp( request, "jkDriverEscape" ) || !idStr::Icmp( request, "settingsBack" );
			if ( escape || !idStr::Icmp( request, "jkDriverDone" ) ) {
				gui->SetStateBool( "jk.driver", false );
				if ( menuSoundWorld ) {
					if ( escape ) {
						menuSoundWorld->PlayShaderDirectly( setupTitle == 2 ? "sound/jk2/interface/button1"
																			: "sound/jk3/interface/esc" );
					}
					if ( setupTitle == 2 ) {
						menuSoundWorld->PlayShaderDirectly( "sound/jk2/interface/button1" );
					}
				}
				gui->StateChanged( common->GetPresentationTime( ) );
			}
			return true;
		}
		if ( !idStr::Icmp( request, "jkDefaultsPage" ) || !idStr::Icmp( request, "jkMods" ) ) {
			if ( menuSoundWorld && !resumed ) {
				menuSoundWorld->PlayShaderDirectly( sectionSound );
			}
			if ( !idStr::Icmp( request, "jkDefaultsPage" ) ) {
				gui->SetStateBool( "jk.reset", true );
				gui->StateChanged( common->GetPresentationTime( ) );
				return true;
			}
			gui->SetStateBool( "jk.mix", false );
			gui->SetStateBool( "jk.options", false );
			gui->SetStateBool( "jk.video", false );
			gui->SetStateBool( "jk.video2", false );
			gui->SetStateBool( "jk.player", false );
			gui->SetStateBool( "jk.mods", true );
			PublishRetainedMods( gui );
			return true;
		}
		if ( gui->State( ).GetBool( "jk.mods" ) ) {
			if ( !idStr::Icmp( request, "jkModPick" ) ) {
				SelectRetainedMod( gui, gui->State( ).GetInt( "mods.pick", "-1" ) );
				return true;
			}
			if ( !idStr::Icmp( request, "jkModLoad" ) ) {
				if ( retainedModSelected >= 0 && retainedModSelected < modsList.Num( ) ) {
					gui->SetStateBool( "jk.mods", false );
					Session_SelectModForCampaign( modsList[ retainedModSelected ].directory.c_str( ) );
					cmdSystem->BufferCommandText( CMD_EXEC_APPEND, "reloadEngine menu\n" );
				}
				return true;
			}
		}
		if ( gui->State( ).GetBool( "jk.video2" ) ) {
			if ( !idStr::Icmp( request, "jkDriver" ) ) {
				Session_CampaignDriver( gui );
				gui->SetStateBool( "jk.driver", true );
				if ( menuSoundWorld ) {
					menuSoundWorld->PlayShaderDirectly( setupTitle == 2 ? "sound/jk2/interface/button1"
																		: "sound/jk3/interface/button1" );
				}
				gui->StateChanged( common->GetPresentationTime( ) );
				return true;
			}
			const char *const verbs[] = { "jkGamma", "jkFilter" };
			int				  field	  = -1;
			int				  value	  = 0;
			if ( Session_RetainedValueRequest( request, verbs, 2, field, value ) ) {
				if ( field == 0 && value >= 50 && value <= 300 && !GraphicsOverride( "r_gamma" ) ) {
					cvarSystem->SetCVarFloat( "r_gamma", value * 0.01f );
				} else if ( field == 1 && value >= 1 && value <= 16 && !GraphicsOverride( "image_anisotropy" ) &&
							value <= renderSystem->GetGLConfig( ).maxTextureAnisotropy &&
							renderSystem->GetGLConfig( ).anisotropicAvailable ) {
					cvarSystem->SetCVarInteger( "image_anisotropy", value );
				} else {
					return true;
				}
				Session_CampaignOptions( gui, setupTitle == 3, 0 );
				gui->StateChanged( common->GetPresentationTime( ) );
				return true;
			}
		}
		if ( setupTitle == 2 && arenaSetup && gui->State( ).GetBool( "jk.player" ) ) {
			const char *const verbs[] = { "jkBladeColor", "jkTeamSkin" };
			int				  field, option;
			if ( Session_RetainedValueRequest( request, verbs, 2, field, option ) ) {
				if ( option >= 0 && option < ( field ? 3 : 6 ) && Session_OutcastProfile( gui, field + 1, option ) ) {
					gui->StateChanged( common->GetPresentationTime( ) );
					if ( menuSoundWorld ) {
						menuSoundWorld->PlayShaderDirectly( buttonSound );
					}
				}
				return true;
			}
		}
		if ( !idStr::Icmp( request, "jkPlayer" ) ) {
			const int action = gui->State( ).GetInt( "jk.playerAction" );
			if ( setupTitle != 2 || !gui->State( ).GetBool( "jk.arena" ) ||
				 ( action && !gui->State( ).GetBool( "jk.player" ) ) || action < -3 || action > 8 ||
				 !Session_OutcastProfile( gui, action ) ) {
				return true;
			}
			gui->SetStateBool( "jk.options", false );
			gui->SetStateBool( "jk.mods", false );
			gui->SetStateBool( "jk.video", false );
			gui->SetStateBool( "jk.video2", false );
			gui->SetStateBool( "jk.mix", false );
			gui->SetStateBool( "jk.player", true );
			if ( menuSoundWorld && !resumed && action != 8 ) {
				menuSoundWorld->PlayShaderDirectly( "sound/jk2/interface/button1" );
			}
			gui->StateChanged( common->GetPresentationTime( ) );
			return true;
		}
		if ( gui->State( ).GetBool( "jk.options" ) ) {
			const char *const verbs[] = { "jkChoice46", "jkLanguage", "jkVoice", "jkFootsteps" };
			const int		  rows[]  = { 46, 51, 52, 55 };
			int				  field, option;
			if ( Session_RetainedValueRequest( request, verbs, 4, field, option ) ) {
				if ( option >= 0 && ( field != 0 || !arenaSetup ) && ( field != 3 || setupTitle == 3 ) ) {
					Session_CampaignOptions( gui, setupTitle == 3, rows[ field ], option );
					gui->StateChanged( common->GetPresentationTime( ) );
					if ( menuSoundWorld )
						menuSoundWorld->PlayShaderDirectly( buttonSound );
				}
				return true;
			}
		}
		if ( !idStr::Icmp( request, "jkOptions" ) ) {
			const int  row	= gui->State( ).GetInt( "jk.option" );
			const bool more = row == 35 || ( row && gui->State( ).GetBool( "jk.video2" ) );
			if ( ( row == 40 || row == -40 ) && !renderSystem->GetGLConfig( ).anisotropicAvailable ) {
				return true;
			}
			if ( row && row != 35 &&
				 ( ( !more && !gui->State( ).GetBool( "jk.options" ) ) ||
				   gui->State( ).GetInt( "jk.optionTitle" ) != setupTitle ) ) {
				return true;
			}
			gui->SetStateBool( "jk.mix", false );
			gui->SetStateBool( "jk.mods", false );
			gui->SetStateBool( "jk.video", false );
			gui->SetStateBool( "jk.player", false );
			gui->SetStateBool( "jk.options", !more );
			gui->SetStateBool( "jk.video2", more );
			Session_CampaignOptions( gui, setupTitle == 3, row );
			if ( menuSoundWorld && ( !resumed || ( !arenaSetup && row == 0 ) ) ) {
				menuSoundWorld->PlayShaderDirectly( row && row != 35 ? buttonSound : sectionSound );
			}
			gui->StateChanged( common->GetPresentationTime( ) );
			return true;
		}
		if ( !idStr::Icmp( request, "jkMixer" ) ) {
			gui->SetStateBool( "jk.player", false );
			gui->SetStateBool( "jk.video2", false );
			gui->SetStateBool( "jk.options", false );
			gui->SetStateBool( "jk.mods", false );
			gui->SetStateBool( "jk.video", false );
			gui->SetStateBool( "jk.mix", true );
			PublishRetainedAudio( gui );
			if ( menuSoundWorld && !resumed ) {
				menuSoundWorld->PlayShaderDirectly( sectionSound );
			}
			return true;
		}
		if ( gui->State( ).GetBool( "jk.mix" ) ) {
			if ( !idStr::Icmp( request, "jkEax" ) ) {
				HandleRetainedAudioRequest( gui,
											cvarSystem->GetCVarBool( "s_useEAXReverb" ) ? "audioEax 0" : "audioEax 1" );
				return true;
			}
			int field = -1;
			int value = 0;
			// Raven's three sliders stop at unity. Keep higher native master
			// gain intact until the player actually moves that slider.
			if ( Session_RetainedValueRequest( request, RETAINED_AUDIO_VERBS, 3, field, value ) ) {
				if ( value >= 0 && value <= 100 ) {
					HandleRetainedAudioRequest( gui, request );
				}
				return true;
			}
		}
	}
	if ( !idStr::Icmp( request, "settingsBack" ) ) {
		if ( gui->State( ).GetBool( "jk.paused" ) && mapSpawned ) {
			Session_ResetCampaignSetup( gui );
			SetGUI( NULL, NULL );
			cmdSystem->BufferCommandText( CMD_EXEC_INSERT, "classicControls pause\n" );
			return true;
		}
		gui->SetStateBool( "jk.mods", false );
		gui->SetStateBool( "jk.video2", false );
		gui->SetStateBool( "jk.mix", false );
		gui->SetStateBool( "jk.options", false );
	} else if ( !idStr::Icmp( request, "settingsDefaults" ) ) {
		gui->SetStateBool( "jk.video2", false );
		gui->SetStateBool( "jk.mix", false );
		gui->SetStateBool( "jk.options", false );
	}
	return false;
}

void idSessionLocal::ReturnClassicSettingsPage( idUserInterface *gui ) {
	const int	title = gui->State( ).GetInt( "jk.setup" );
	const idStr route = gui->State( ).GetString( "jk.route" );
	if ( gui->State( ).GetBool( "jk.arena" ) ) {
		gui->SetStateBool( "jk.arena", false );
		gui->SetStateInt( "jk.setup", 0 );
		ReturnRetainedPage( );
		OpenClassicArenaPage( route == "new" ? idStr( "play" ) : route == "load" ? idStr( "profile" ) : route );
		return;
	}
	if ( menuSoundWorld && ( title == 2 || title == 3 ) && route != "load" && route != "controls" ) {
		const bool	academy = title == 3;
		const char *off		= academy ? "sound/jk3/weapons/saber/saberoff" : "saber_off";
		const char *button	= academy ? "sound/jk3/interface/button1" : "sound/jk2/interface/button1";
		menuSoundWorld->PlayShaderDirectly( route == "exit"				? off
											: academy && route != "new" ? "sound/jk3/interface/esc"
																		: button );
	}
	gui->SetStateInt( "jk.setup", 0 );
	ReturnRetainedPage( );
	OpenClassicCampaignPage( title, route );
}

void idSessionLocal::BeginClassicSettingsSection( idUserInterface *gui, int destination ) {
	const int campaign = gui->State( ).GetInt( "jk.setup" );
	gui->SetStateBool( "jk.video2", false );
	gui->SetStateBool( "jk.options", false );
	if ( destination != 36 ) {
		gui->SetStateBool( "jk.mix", false );
	}
	if ( menuSoundWorld && ( campaign == 2 || campaign == 3 ) ) {
		menuSoundWorld->PlayShaderDirectly( campaign == 2	   ? "sound/jk2/interface/button1"
											: destination == 4 ? "sound/jk3/interface/button1"
															   : "jk3/hud_select" );
	}
}

static void Session_ClassicControlsFade( idUserInterface *gui ) {
	// Academy controls.menu resets the hidden groups, not the current
	// one. Raven Fade advances one step per paint even after a long stall.
	if ( gui->State( ).GetInt( "jk.bindTitle" ) == 3 && !gui->State( ).GetBool( "jk.arena" ) ) {
		const int  group   = gui->State( ).GetInt( "jk.bindGroup" );
		const bool changed = gui->State( ).GetInt( "jk.fadeGroup" ) != group;
		const int  step	   = changed ? 0 : gui->State( ).GetInt( "jk.fadeStep" );
		const int  now	   = common->GetPresentationTime( );
		if ( step < 10 && ( changed || now > gui->State( ).GetInt( "jk.fadeNext" ) ) ) {
			gui->SetStateInt( "jk.fadeGroup", group );
			gui->SetStateInt( "jk.fadeNext", now + 1 );
			gui->SetStateInt( "jk.fadeStep", step + 1 );
			gui->SetStateFloat( "jk.bindAlpha", ( step + 1 ) * 0.1f );
			gui->StateChanged( now );
		}
	}
}
