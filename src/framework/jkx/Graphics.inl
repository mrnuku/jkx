// Copyright (C) 2026 JKX
// Academy Setup uses the same draft, discard and confirmation lifecycle as
// the campaign video page. Do not apply a machine preset here: it would
// also change audio, frame rate and settings outside this menu.
static idCVar ui_academyQuality( "ui_academyQuality", "0", CVAR_GUI | CVAR_INTEGER | CVAR_ARCHIVE,
								 "Academy graphics selection: custom, low, medium, high, ultra", 0, 4 );

namespace {
struct academyGraphicsRow_t {
	const char *state;
	const char *cvar;
	int			count;
	int			choices[ 5 ];
	int			levels[ 4 ];
};

// Each column contains the actual cvar value, including non-contiguous
// resolutions. Keep unknown console values intact when editing other rows.
static const academyGraphicsRow_t academyGraphics[] = {
	{ "shadow", NULL, 4, { 0, 1, 2, 3 }, { 1, 2, 3, 3 } },
	{ "sun", "r_shadowMapSunSize", 5, { 0, 512, 1024, 2048, 4096 }, { 0, 1024, 2048, 4096 } },
	{ "cascade", "r_shadowMapCSM", 2, { 0, 1 }, { 0, 0, 1, 1 } },
	{ "pbr", "r_pbrMaterials", 2, { 0, 1 }, { 0, 1, 1, 1 } },
	{ "grid", "r_useLightGrid", 2, { 0, 1 }, { 1, 1, 1, 1 } },
	{ "ao", "r_ssao", 2, { 0, 1 }, { 0, 0, 1, 1 } },
	{ "tone", "r_hdrToneMap", 2, { 0, 1 }, { 0, 0, 1, 1 } },
	{ "bloom", "r_bloom", 2, { 0, 1 }, { 0, 0, 1, 1 } },
	{ "wind", "r_wind", 2, { 0, 1 }, { 0, 1, 1, 1 } },
	{ "aa", "r_postAA", 5, { 0, 1, 2, 3, 4 }, { 0, 1, 2, 3 } } };

static int AcademyGraphicsValue( const academyGraphicsRow_t &setting ) {
	if ( !setting.cvar ) {
		if ( !cvarSystem->GetCVarBool( "r_shadows" ) )
			return 0;
		if ( !cvarSystem->GetCVarBool( "r_useShadowMap" ) )
			return 1;
		return cvarSystem->GetCVarBool( "r_shadowMapPointLights" ) ? 3 : 2;
	}
	const int value = cvarSystem->GetCVarInteger( setting.cvar );
	if ( !idStr::Cmp( setting.state, "pbr" ) && !cvarSystem->GetCVarBool( "r_rendererModernQuality" ) )
		return 0;
	if ( !idStr::Cmp( setting.state, "tone" ) && !cvarSystem->GetCVarBool( "r_hdrSceneTarget" ) )
		return 0;
	return value;
}

static void ApplyAcademyGraphicsValue( const academyGraphicsRow_t &setting, int value ) {
	if ( !setting.cvar ) {
		cvarSystem->SetCVarBool( "r_shadows", value != 0 );
		cvarSystem->SetCVarBool( "r_useShadowMap", value >= 2 );
		if ( value >= 2 )
			cvarSystem->SetCVarBool( "r_shadowMapPointLights", value == 3 );
		return;
	}
	if ( value && !idStr::Cmp( setting.state, "pbr" ) )
		cvarSystem->SetCVarBool( "r_rendererModernQuality", true );
	if ( value && !idStr::Cmp( setting.state, "tone" ) )
		cvarSystem->SetCVarBool( "r_hdrSceneTarget", true );
	cvarSystem->SetCVarInteger( setting.cvar, value );
}

static void AcademyGraphicsDraft( idUserInterface *gui, int row, int selected = -1 ) {
	const int button	= row < 0 ? -row : row;
	const int direction = row < 0 ? -1 : 1;
	int		  saved		= ui_academyQuality.GetInteger( );
	if ( saved < 0 || saved > 4 )
		saved = 0;
	for ( const auto &setting : academyGraphics ) {
		if ( saved && AcademyGraphicsValue( setting ) != setting.levels[ saved - 1 ] )
			saved = 0;
	}
	int preset = row ? gui->State( ).GetInt( "jk.quality" ) : saved;
	if ( preset < 0 || preset > 4 )
		return;
	if ( button == 17 && selected >= 0 )
		preset = selected;
	else if ( button > 17 )
		preset = 0;
	bool dirty		 = preset != saved;
	int	 slot		 = 18;
	bool resizeAtlas = false;
	for ( const auto &setting : academyGraphics ) {
		const idStr field	 = va( "jk.gfx.%s", setting.state );
		const int	original = AcademyGraphicsValue( setting );
		int			value	 = row ? gui->State( ).GetInt( field ) : original;
		if ( button == 17 && selected >= 0 && preset )
			value = setting.levels[ preset - 1 ];
		int choice = 0;
		while ( choice < setting.count && setting.choices[ choice ] != value )
			++choice;
		if ( button == slot && selected >= 0 ) {
			value = setting.choices[ selected ];
		} else if ( button == slot ) {
			if ( choice == setting.count && direction > 0 )
				choice = -1;
			value = setting.choices[ ( choice + direction + setting.count ) % setting.count ];
		} else if ( choice == setting.count )
			value = original;
		gui->SetStateInt( field, value );
		if ( value != original ) {
			dirty = true;
			if ( row == 1 ) {
				ApplyAcademyGraphicsValue( setting, value );
				resizeAtlas |= slot <= 20;
			}
		}
		++slot;
	}
	if ( row == 1 ) {
		ui_academyQuality.SetInteger( preset );
		// A cascaded sun needs a 2x2 block in the projected atlas.
		if ( resizeAtlas && gui->State( ).GetInt( "jk.gfx.shadow" ) >= 2 ) {
			const int sun	  = gui->State( ).GetInt( "jk.gfx.sun" );
			const int minimum = sun * ( gui->State( ).GetInt( "jk.gfx.cascade" ) ? 2 : 1 );
			if ( minimum > cvarSystem->GetCVarInteger( "r_shadowMapAtlasSize" ) )
				cvarSystem->SetCVarInteger( "r_shadowMapAtlasSize", minimum );
		}
	}
	gui->SetStateInt( "jk.quality", preset );
	gui->SetStateBool( "jk.dirty", row != 1 && dirty );
}
}
