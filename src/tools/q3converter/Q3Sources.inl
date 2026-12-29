// Copyright (C) 2026 JKX
#include "Q3SourceIndex.inl"

// The winning PK3 member owns the texture, even when a BSP material is
// the first consumer to request it. Other directories keep their prefix.
static idStr RetailImagePath( const char *path ) {
	return outputNamespace.Assets( "textures" ) + ( !idStr::Cmpn( path, "textures/", 9 ) ? path + 9 : path );
}

static bool OpenSources( const char *base, assetSet_t &assets,
						 const bspSettings_t &limits = ConversionContext( ).limits ) {
	conversionContext_t &context = ConversionContext( );
	// Recipe subcommands still have independent output settings and budgets.
	// Only borrow an index with the same ordered sources. Some Outcast jobs
	// explicitly select the Academy adapter for shared effect definitions.
	if ( context.recipe && context.recipe != &context && !context.mods.Num( ) &&
		 context.output.academy == context.recipe->recipeAcademy && !context.recipe->sourceRoot.Cmp( base ) ) {
		return context.recipe->index.View( assets, limits );
	}
	if ( !context.index.Assets( ).Count( ) ) {
		if ( !context.index.Open( base, context.output.academy, context.mods, limits ) ) {
			return false;
		}
		context.sourceRoot = base;
	}
	if ( context.sourceRoot.Cmp( base ) != 0 ) {
		common->Warning( "jkxQ3Convert: source root changed inside one command" );
		return false;
	}
	return context.index.View( assets, limits );
}

// A nested scene may consume an installed effect only if it borrowed
// the same ordered PK3 tables. A mod or a different root needs its own
// definitions even when the source paths happen to match.
static bool SameCampaignSources( const assetSet_t &assets, conversionContext_t &owner ) {
	conversionContext_t &context = ConversionContext( );
	if ( context.mods.Num( ) || context.output.academy != owner.recipeAcademy ||
		 idStr::Cmp( context.output.assets, owner.recipeAcademy ? "jk3" : "jk2" ) ) {
		return false;
	}
	const assetSet_t &sources = owner.index.Assets( );
	if ( !sources.Count( ) || assets.Count( ) != sources.Count( ) ) {
		return false;
	}
	for ( int i = 0; i < sources.Count( ); ++i ) {
		if ( assets.Archive( i ) != sources.Archive( i ) ) {
			return false;
		}
	}
	return true;
}

static bool InstalledCampaignEffects( const assetSet_t &assets ) {
	conversionContext_t *parent = ConversionContext( ).recipe;
	return parent && parent->campaignEffects && SameCampaignSources( assets, *parent );
}

static campaignOutput_t *InstalledMaterialOutput( const assetSet_t &assets ) {
	conversionContext_t &context = ConversionContext( );
	conversionContext_t &owner	 = context.recipe ? *context.recipe : context;
	return owner.installedOutput && SameCampaignSources( assets, owner ) ? owner.installedOutput : NULL;
}

#include "Q3Inventory.inl"

static void HashSourceBytes( const unsigned char *bytes, size_t length, char hash[ 65 ] ) {
	unsigned char digest[ 32 ];
	idCrypto::SHA256( bytes, length, digest );
	const char *hex = "0123456789abcdef";
	for ( int i = 0; i < 32; ++i ) {
		hash[ i * 2 ]	  = hex[ digest[ i ] >> 4 ];
		hash[ i * 2 + 1 ] = hex[ digest[ i ] & 15 ];
	}
	hash[ 64 ] = '\0';
}

static void HashSourceBytes( const idList<unsigned char> &bytes, char hash[ 65 ] ) {
	HashSourceBytes( bytes.Ptr( ), bytes.Num( ), hash );
}

struct sharedAsset_t {
	const char *path;
	const char *hash;
	const char *kind;
	int			length;
};

static const sharedAsset_t sharedAssets[] = {
#include "SharedAssets.inc"
};

static const sharedAsset_t *SharedEntry( const char *name ) {
	idStr path = name;
	path.BackSlashesToSlashes( );
	path.ToLower( );
	int first = 0;
	int last  = sizeof( sharedAssets ) / sizeof( sharedAssets[ 0 ] );
	while ( first < last ) {
		const int			 mid   = ( first + last ) / 2;
		const sharedAsset_t &entry = sharedAssets[ mid ];
		const int			 order = strcmp( path.c_str( ), entry.path );
		if ( order < 0 ) {
			last = mid;
		} else if ( order > 0 ) {
			first = mid + 1;
		} else {
			return &entry;
		}
	}
	return NULL;
}

// A material keeps its title-specific definition even when the input image is common.
static bool SharedSource( const char *name, const idList<unsigned char> &bytes, const char *kind, idStr &output ) {
	if ( idStr::Cmp( outputNamespace.assets, outputNamespace.academy ? "jk3" : "jk2" ) != 0 ) {
		return false;
	}
	const sharedAsset_t *entry = SharedEntry( name );
	if ( entry == NULL || strcmp( entry->kind, kind ) ) {
		return false;
	}
	char hash[ 65 ];
	HashSourceBytes( bytes, hash );
	if ( entry->length != bytes.Num( ) || strcmp( hash, entry->hash ) != 0 ) {
		common->Warning( "jkxQ3Convert: modified source %s stays title-local", name );
		return false;
	}
	output = "textures/jkx/";
	output += !idStr::Icmpn( entry->path, "textures/", 9 ) ? entry->path + 9 : entry->path;
	return true;
}

// Q3_Set can supply a behavior path which was unknown at map conversion.
// RUN children share the root's title and native VFS precedence.
static bool LoadBehaviorRun( const char *path, idList<unsigned char> &bytes, int maximumBytes, void *context ) {
	char canonical[ 512 ];
	if ( !CanonicalIcarusPath( path, canonical ) || idStr::Cmp( canonical, path ) ) {
		return false;
	}
	const idStr source = idStr( static_cast<const char *>( context ) ) + ( canonical + 8 );
	idFile	   *file   = fileSystem->OpenFileRead( source );
	if ( !file ) {
		return false;
	}
	const int length = file->Length( );
	bool	  read	 = false;
	if ( length > 0 && length <= maximumBytes ) {
		bytes.SetNum( length );
		read = file->Read( bytes.Ptr( ), length ) == length;
	}
	fileSystem->CloseFile( file );
	return read;
}

bool TranslateBehavior( const char *path, const char *stem, bool academy, bool arena, bool declarations,
						void ( *emit )( void *, const char *, int ), void *context ) {
	char prefix[ 16 ];
	idStr::Copynz( prefix, academy ? "scripts/jk3/" : "scripts/jk2/", sizeof( prefix ) );
	char				  canonical[ 512 ];
	idList<unsigned char> bytes;
	icarusView_t		  script;
	if ( ( arena && !academy ) || !CanonicalIcarusPath( path, canonical ) ||
		 !LoadBehaviorRun( canonical, bytes, icarusView_t::MAX_BYTES, prefix ) ||
		 !script.Open( bytes.Ptr( ), bytes.Num( ), bspSettings_t( ), academy ) ) {
		return false;
	}
	icarusTranslation_t result;
	char				failure[ 512 ];
	uint64_t			work = 64u * 1024u * 1024u;
	idFile_Memory		output;
	if ( !WriteIcarusScriptWithRuns( script, canonical, stem, &output, result, failure, work, LoadBehaviorRun, prefix,
									 NULL, NULL, false, false, arena, NULL, NULL, NULL, declarations ) ) {
		common->Warning( "ICARUS late callback %s failed at %s byte %d", path, failure, result.offset );
		return false;
	}
	emit( context, output.GetDataPtr( ), output.Length( ) );
	return true;
}
