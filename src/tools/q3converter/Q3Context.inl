// Copyright (C) 2026 JKX
struct outputNamespace_t {
	bool		academy		= false;
	bool		stageRoster = false;
	bool		installedMenuImages = false;
	const char *assets		= "jk2";
	const char *maps		= "q3convert";

	// A refresh can write into a staging stem while referencing the final light directory.
	const char *lightStem = NULL;

	// Survey output prefixes and developer refresh names do not identify
	// the retail scene. Resolve conversion decisions against its BSP.
	char ruleStem[ 128 ] = { };

	// Both the installer and the console fit lights under temporary output
	// names. The original BSP selects the emission rules in every pass.
	bool SetRuleSource( const char *sourceBsp ) {
		idStr path = sourceBsp;
		path.BackSlashesToSlashes( );
		idStr sourceName;
		path.ExtractFileBase( sourceName );
		sourceName.ToLower( );
		if ( sourceName.IsEmpty( ) || sourceName.Length( ) >= int( sizeof( ruleStem ) ) ) {
			return false;
		}
		idStr::Copynz( ruleStem, sourceName, sizeof( ruleStem ) );
		return true;
	}

	const char *RuleStem( const char *output ) const {
		return ruleStem[ 0 ] ? ruleStem : output;
	}

	// Only the scene's own model exports participate in its arena material table.
	idList<mapRemap_t> *modelRemaps = NULL;

	const char *LightStem( const char *output ) const {
		return lightStem ? lightStem : output;
	}

	idStr Assets( const char *directory ) const {
		return idStr( directory ) + "/" + assets + "/";
	}

	idStr Map( const char *stem ) const {
		return idStr( "maps/" ) + maps + "/" + stem;
	}
};

// Legacy scene callbacks read this synchronous binding. Each invocation
// saves the caller's binding and installs its own defaults before dispatch.
static outputNamespace_t outputNamespace;

struct sceneMedia_t;
class icarusLibrary_t;

struct boundItem_t {
	idStr member;
	float extents[ 3 ];
};

enum outcastCast_t {
	CAST_NONE,
	CAST_KYLE,
	CAST_JAN,
	CAST_GALAK_MECH,
	CAST_GALAK,
	CAST_IMPERIAL,
	CAST_MOTHMA,
	CAST_MORGAN,
	CAST_STORMTROOPER,
	CAST_COUNT
};

struct outcastCastClips_t {
	// Each random spawn group can select any one of its authored models.
	static constexpr int bankCount = CAST_COUNT + sizeof( outcastHumanoids ) / sizeof( outcastHumanoids[ 0 ] );
	idStrList			 requested[ bankCount ];
	bool	  ready = false;
};

struct conversionContext_t {
	outputNamespace_t &output = outputNamespace;
	bspSettings_t	   limits;
	sourceIndex_t	   index;
	idAutoPtr<icarusLibrary_t> scripts;
	outcastCastClips_t		   castClips;
	conversionContext_t *recipe		   = NULL;
	sceneMedia_t		*media		   = NULL;
	campaignOutput_t	*installedOutput = NULL;
	idDict				 sceneBindings;
	idDict				 installedSounds;
	idDict				 installedImages;
	idDict				 skySources;
	idDict					   skyReports;
	idList<boundItem_t>	 items;
	idDict				 animatedScenery;
	int					 sceneryUses   = 0;
	int					 itemUses	   = 0;
	int					 chunkUses	   = 0;
	bool				 campaignEffects = false;
	bool				 recipeAcademy = false;
	idStrList		   mods;
	idStr			   sourceRoot;
	idStr				 productDirectory;
	bool					   captureLogic = false;

	conversionContext_t( )										  = default;
	conversionContext_t( const conversionContext_t & )			  = delete;
	conversionContext_t &operator=( const conversionContext_t & ) = delete;
};

// Console commands run synchronously on the main thread. Each invocation
// owns its context, including when another command is already active.
static conversionContext_t *activeConversion = NULL;

#ifdef JKX_SETUP
static bool InstalledImage( const char *source, const idList<byte> &bytes, idStr &path );
static bool ReadInstalledImage( const char *path, idFile *&file );
#endif

static bool ReuseSceneAudio( const idList<byte> &input, idFile &file, uint64_t limit, bool mp3, bool &found );

static conversionContext_t &ConversionContext( ) {
	assert( activeConversion != NULL );
	return *activeConversion;
}

class conversionScope_t {
	conversionContext_t *const previous;
	const outputNamespace_t	   callerOutput;

public:
	explicit conversionScope_t( conversionContext_t &context )
		: previous( activeConversion ), callerOutput( context.output ) {
		context.recipe	 = previous ? previous->recipe : NULL;
		context.output	 = outputNamespace_t( );
		activeConversion = &context;
	}

	conversionScope_t( const conversionScope_t & )			  = delete;
	conversionScope_t &operator=( const conversionScope_t & ) = delete;

	~conversionScope_t( ) {
		activeConversion->output = callerOutput;
		activeConversion		 = previous;
	}
};

class outputNamespaceScope_t {
	outputNamespace_t	   &output;
	const outputNamespace_t previous;

public:
	explicit outputNamespaceScope_t( const char *name ) : output( ConversionContext( ).output ), previous( output ) {
		output.assets = name;
		output.maps	  = name;
	}

	explicit outputNamespaceScope_t( idList<mapRemap_t> &remaps )
		: output( ConversionContext( ).output ), previous( output ) {
		output.modelRemaps = &remaps;
	}

	outputNamespaceScope_t( const outputNamespaceScope_t & )			= delete;
	outputNamespaceScope_t &operator=( const outputNamespaceScope_t & ) = delete;

	~outputNamespaceScope_t( ) {
		output = previous;
	}
};
