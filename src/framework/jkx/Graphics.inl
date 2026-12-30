// Copyright (C) 2026 JKX
// The archived name predates the shared Outcast and Academy video page.
// A machine preset would also change audio, frame rate and unrelated settings.
static idCVar ui_academyQuality( "ui_academyQuality", "0", CVAR_GUI | CVAR_INTEGER | CVAR_ARCHIVE,
								 "Classic graphics selection: custom, low, medium, high, ultra", 0, 4 );

int Com_GetNumStartupCommandLines( void );
const idCmdArgs *Com_GetStartupCommandLine( int index );

// Common discards command lines after startup. Retain only cvar names,
// never their values or other arguments.
static idStrList graphicsOverrides;

void jkx::CaptureGraphicsOverrides( ) {
	for ( int i = 0; i < Com_GetNumStartupCommandLines( ); ++i ) {
		const idCmdArgs *args = Com_GetStartupCommandLine( i );
		if ( args && args->Argc( ) >= 3 &&
			 ( !idStr::Icmp( args->Argv( 0 ), "set" ) || !idStr::Icmp( args->Argv( 0 ), "seta" ) ) ) {
			graphicsOverrides.Append( args->Argv( 1 ) );
		}
	}
}

namespace {
static bool GraphicsOverride( const char *name ) {
	for ( int i = 0; i < graphicsOverrides.Num( ); ++i ) {
		if ( !idStr::Icmp( graphicsOverrides[ i ], name ) ) {
			return true;
		}
	}
	return false;
}

struct classicGraphicsRow_t {
	const char *state;
	const char *cvar;
	int			count;
	int			choices[ 5 ];
	int			levels[ 4 ];
};

// Each column contains the actual cvar value, including non-contiguous
// resolutions. Keep unknown console values intact when editing other rows.
static const classicGraphicsRow_t classicGraphics[] = {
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

static int ClassicGraphicsValue( const classicGraphicsRow_t &setting ) {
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

static bool GraphicsChangeAllowed( const classicGraphicsRow_t &setting, int value ) {
	const glconfig_t &config = renderSystem->GetGLConfig( );
	// Vulkan embeds its own programs and never fills in GL capability bits.
	const bool vulkan = config.version_string && !idStr::Icmpn( config.version_string, "Vulkan", 6 );
	if ( !setting.cvar ) {
		if ( GraphicsOverride( "r_shadows" ) && cvarSystem->GetCVarBool( "r_shadows" ) != ( value != 0 ) )
			return false;
		if ( !value )
			return true;
		if ( config.disableARB2Interactions ||
			 ( GraphicsOverride( "r_useShadowMap" ) && cvarSystem->GetCVarBool( "r_useShadowMap" ) != ( value >= 2 ) ) )
			return false;
		if ( value == 1 )
			return true;
		if ( GraphicsOverride( "r_shadowMapPointLights" ) &&
			 cvarSystem->GetCVarBool( "r_shadowMapPointLights" ) != ( value == 3 ) )
			return false;
		return vulkan || ( config.GLSLProgramAvailable && config.backendCaps.hasFBO && config.maxTextureUnits >= 6 &&
						   config.maxTextureImageUnits >= 6 && ( value != 3 || config.cubeMapAvailable ) );
	}
	if ( GraphicsOverride( setting.cvar ) )
		return false;
	if ( !value )
		return true;
	const bool glsl = config.GLSLProgramAvailable && config.GLSL130Available;
	if ( !idStr::Cmp( setting.state, "pbr" ) ) {
		if ( GraphicsOverride( "r_rendererModernQuality" ) && !cvarSystem->GetCVarBool( "r_rendererModernQuality" ) )
			return false;
		return vulkan ||
			   ( glsl && config.backendCaps.hasFixedFunctionCompatibility && cvarSystem->GetCVarBool( "r_glPBR" ) );
	}
	if ( !idStr::Cmp( setting.state, "tone" ) && GraphicsOverride( "r_hdrSceneTarget" ) &&
		 !cvarSystem->GetCVarBool( "r_hdrSceneTarget" ) )
		return false;
	if ( !idStr::Cmp( setting.state, "aa" ) || !idStr::Cmp( setting.state, "tone" ) ||
		 !idStr::Cmp( setting.state, "ao" ) || !idStr::Cmp( setting.state, "bloom" ) )
		return !cvarSystem->GetCVarBool( "r_skipPostProcess" ) && ( vulkan || ( glsl && config.backendCaps.hasFBO ) );
	return true;
}

static void ApplyClassicGraphicsValue( const classicGraphicsRow_t &setting, int value ) {
	if ( !setting.cvar ) {
		if ( !GraphicsOverride( "r_shadows" ) )
			cvarSystem->SetCVarBool( "r_shadows", value != 0 );
		if ( value && !GraphicsOverride( "r_useShadowMap" ) )
			cvarSystem->SetCVarBool( "r_useShadowMap", value >= 2 );
		if ( value >= 2 && !GraphicsOverride( "r_shadowMapPointLights" ) )
			cvarSystem->SetCVarBool( "r_shadowMapPointLights", value == 3 );
		return;
	}
	if ( value && !idStr::Cmp( setting.state, "pbr" ) && !GraphicsOverride( "r_rendererModernQuality" ) )
		cvarSystem->SetCVarBool( "r_rendererModernQuality", true );
	if ( value && !idStr::Cmp( setting.state, "tone" ) && !GraphicsOverride( "r_hdrSceneTarget" ) )
		cvarSystem->SetCVarBool( "r_hdrSceneTarget", true );
	cvarSystem->SetCVarInteger( setting.cvar, value );
}

static void ClassicGraphicsDraft( idUserInterface *gui, int row, int selected = -1 ) {
	const int button	= row < 0 ? -row : row;
	const int direction = row < 0 ? -1 : 1;
	int		  saved		= ui_academyQuality.GetInteger( );
	if ( saved < 0 || saved > 4 )
		saved = 0;
	for ( const classicGraphicsRow_t &setting : classicGraphics ) {
		if ( saved && ClassicGraphicsValue( setting ) != setting.levels[ saved - 1 ] )
			saved = 0;
	}
	int preset = row ? gui->State( ).GetInt( "jk.quality" ) : saved;
	if ( button == 17 && selected >= 0 )
		preset = selected;
	else if ( button > 17 )
		preset = 0;
	if ( preset < 0 || preset > 4 )
		return;
	bool dirty		 = false;
	bool custom		 = false;
	int	 slot		 = 18;
	bool resizeAtlas = false;
	for ( const classicGraphicsRow_t &setting : classicGraphics ) {
		const idStr field	 = va( "jk.gfx.%s", setting.state );
		const int	original = ClassicGraphicsValue( setting );
		int			value	 = row ? gui->State( ).GetInt( field ) : original;
		if ( button == 17 && selected >= 0 && preset )
			value = setting.levels[ preset - 1 ];
		int choice = 0;
		while ( choice < setting.count && setting.choices[ choice ] != value )
			++choice;
		if ( button == slot && selected >= setting.count )
			return;
		if ( button == slot && selected >= 0 ) {
			value = setting.choices[ selected ];
		} else if ( button == slot ) {
			if ( choice == setting.count && direction > 0 )
				choice = -1;
			value = setting.choices[ ( choice + direction + setting.count ) % setting.count ];
		} else if ( choice == setting.count )
			value = original;
		if ( value != original && !GraphicsChangeAllowed( setting, value ) )
			value = original;
		if ( preset && value != setting.levels[ preset - 1 ] )
			custom = true;
		gui->SetStateInt( field, value );
		if ( value != original ) {
			dirty = true;
			if ( row == 1 ) {
				ApplyClassicGraphicsValue( setting, value );
				resizeAtlas |= slot <= 20;
			}
		}
		++slot;
	}
	if ( custom )
		preset = 0;
	if ( row == 1 ) {
		ui_academyQuality.SetInteger( preset );
		// A cascaded sun needs a 2x2 block in the projected atlas.
		if ( resizeAtlas && gui->State( ).GetInt( "jk.gfx.shadow" ) >= 2 ) {
			const int sun	  = gui->State( ).GetInt( "jk.gfx.sun" );
			const int tile	  = sun ? sun : cvarSystem->GetCVarInteger( "r_shadowMapSize" );
			const int minimum = tile * ( gui->State( ).GetInt( "jk.gfx.cascade" ) ? 2 : 1 );
			if ( minimum > cvarSystem->GetCVarInteger( "r_shadowMapAtlasSize" ) &&
				 minimum <= renderSystem->GetGLConfig( ).maxTextureSize && !GraphicsOverride( "r_shadowMapAtlasSize" ) )
				cvarSystem->SetCVarInteger( "r_shadowMapAtlasSize", minimum );
		}
	}
	gui->SetStateInt( "jk.quality", preset );
	gui->SetStateBool( "jk.dirty", row != 1 && ( dirty || preset != saved ) );
}
}
