// Native engine tool command, independent of campaign state.
#include "Q3Convert.h"
#include "../setup/MapCache.h"
#include "../../framework/ForceTemplate.h"
#include "../../imagetools/PNG/PNGCodec.h"
#include "Q3Lwo.h"
#include "Q3Md3.h"
#include "../../idlib/Endian.h"
#include "Q3Map.h"
#include "Q3Flyby.h"
#include "Q3Wave.h"
#include "Q3Rotor.h"
#include "Q3Ghoul.h"
#include "Q3Rack.h"
#include "Q3GametypeItem.h"
#include "Q3SubmapEntities.h"
#include "Q3SubmapGeometry.h"
#include "Q3Speaker.h"
#include "Q3TargetMusic.h"
#include "Q3Score.h"
#include "Q3BotPersonality.h"
#include "Q3ArsenalPickups.h"
#include "Q3CampaignSupply.h"
#include "Q3Proc.h"
#include "Q3Lights.h"
#include "Q3LightLayout.h"
#include "Q3BespinReceivers.h"
#include "Q3BespinGroups.h"
#include "Q3BespinRanking.h"
#include "Q3BespinShaping.h"
#include "Q3TriangleTrace.h"
#include "Q3SourceGrid.h"
#include "Q3Waypoints.h"
#include "Q3WaypointPolicy.h"
#include "../../idlib/hashing/MD4.h"
#include "Q3SourceGridWrite.h"
#include "Q3Icarus.h"
#include "Q3ScriptRegistry.h"
#include "Q3SkipBinding.h"
#include "Q3Skeletal.h"
#include "Q3Combat.h"
#include "Q3Archive.h"
#include "Q3Shader.h"
#include "Q3RunnerShader.h"
#include "Q3RavenGroup.h"
#include "Q3RunnerCurve.h"
#include "Q3RunnerRotation.h"
#include "Q3DefaultImage.h"
#include "Q3Material.h"
#include "Q3Assets.h"
#include "Q3SourceIndex.h"
#include "Q3Inventory.h"
#include "Q3MapList.h"
#include "Q3JobGraph.h"
#include "Q3Arena.h"
#include "Q3Academy.h"
#include "Q3TargetPrint.h"
#include "Q3HudMenu.h"
#include "Q3ArenaNPC.h"
#include "Q3NPCProfile.h"
#include "Q3Loading.h"
#include "Q3PickupText.h"
#include "../../idlib/LangDict.h"
#include "Q3ShaderLibrary.h"
#include "Q3DoorSoundSets.h"
#include "Q3AmbientBank.h"
#include "RavenFlags.h"
#include <SDL3/SDL.h>
#include <minimp3.h>
#include <zlib-ng.h>
#include "../../framework/DurableFile.h"
#include "../../framework/FileOverlay.h"
#include "../../framework/GameDirPolicy.h"
#include "../../framework/Session_local.h"
#include "../../idlib/CryptoHash.h"
#include "../../renderer/Material.h"
#include "../../renderer/tr_local.h"
#include "../../imagetools/ImageTools.h"

namespace q3converter {

#include "Q3MapRules.h"

#include "Q3Context.inl"

static const char *const CINEMATIC_HAND_DEFS	 = "def/cinematic_hand_props.def";
static const char *const CINEMATIC_COMLINK_MODEL = "models/jk2/cinematic_comlink.md5mesh";
static const char *const CINEMATIC_CRYSTAL_MODEL = "models/jk2/cinematic_crystal.md5mesh";

static bool HaveCinematicHandProp( const char *model ) {
	return fileSystem->ReadFile( CINEMATIC_HAND_DEFS, NULL ) > 0 && fileSystem->ReadFile( model, NULL ) > 0;
}

static bool HaveCinematic3Actors( ) {
	return fileSystem->ReadFile( "def/cinematic3_actors.def", NULL ) > 0 &&
		   fileSystem->ReadFile( "models/jk2/cinematic3_kyle.md5mesh", NULL ) > 0 &&
		   fileSystem->ReadFile( "models/jk2/cinematic3_jan.md5mesh", NULL ) > 0 &&
		   fileSystem->ReadFile( "models/jk2/cinematic3_mon_mothma.md5mesh", NULL ) > 0;
}

#include "Q3Sources.inl"

#include "Q3ImageExport.inl"

static bool IsOpaqueOccluder( const materialPlan_t &plan, materialCoverage_t coverage ) {
	return coverage == MC_OPAQUE && !plan.noShadows && !plan.nonSolid && !plan.sourceWater && !plan.sourceForcefield &&
		   !plan.sourcePolygonOffset && !plan.sourceSprite && !plan.sourceWaveDeform && !plan.sourceSky &&
		   !plan.sourceFog;
}

static bool ClassifyTriangleOccluder( const bspShader_t &shader, const shaderLibrary_t &library,
									  materialSettings_t settings, uint64_t &work, bool &opaque ) {
	opaque = false;
	if ( ( shader.surfaceFlags & ( raven::SURF_SKY | raven::SURF_NODRAW ) ) != 0 ||
		 ( shader.contents & ( raven::CONTENTS_FOG | raven::CONTENTS_SLIME | raven::CONTENTS_TRANSLUCENT ) ) != 0 ) {
		return true;
	}
	const libraryDefinition_t *definition = library.Definition( library.Find( shader.name ) );
	const libraryFile_t		  *file		  = definition != NULL ? library.File( definition->file ) : NULL;
	settings.limits.maximumReferences	  = work;
	settings.assumeZeroEntityTextureOffset = true;
	materialPlan_t		 plan;
	materialDiagnostic_t diagnostic;
	const bool planned = file != NULL ? PlanMaterial( file->view, definition->shader, settings, plan, diagnostic )
									  : PlanImplicitMaterial( shader.name, settings, plan, diagnostic );
	if ( !planned || diagnostic.references > work ) {
		common->Warning( "jkxQ3Convert: cannot classify triangle occluder '%s'", shader.name );
		return false;
	}
	work -= diagnostic.references;
	opaque = IsOpaqueOccluder( plan, PlannedCoverage( plan ) );
	return true;
}

// Keep the neutral and customizable contributions independently lightable.
// The two RGB values sum to the original texel at white tint.
static bool WriteTintLayers( const idList<byte> &source, const idStrList &outputs, int &created, uint64_t available,
							 uint64_t &work, uint64_t &remaining ) {
	pngInfo_t info;
	if ( PNG_ReadInfo( source.Ptr( ), source.Num( ), info ) != PNG_OK ) {
		return false;
	}
	const uint64_t count = uint64_t( info.width ) * info.height;
	if ( !count || count > work || count > available / 20 || source.Num( ) + count * 20 > available ) {
		return false;
	}
	work -= count;
	idList<byte> pixels;
	pixels.SetNum( int( count * 4 ) );
	if ( PNG_DecodeRGBA8( source.Ptr( ), source.Num( ), pixels.Ptr( ), pixels.Num( ), NULL ) != PNG_OK ) {
		return false;
	}
	idList<byte> layer;
	layer.SetNum( int( count * 3 ) );
	for ( int index = 0; index < 2; ++index ) {
		for ( int i = 0; i < int( count ); ++i ) {
			const int alpha = pixels[ 4 * i + 3 ];
			for ( int channel = 0; channel < 3; ++channel ) {
				const int value			 = pixels[ 4 * i + channel ];
				const int fixed			 = ( value * alpha + 127 ) / 255;
				layer[ 3 * i + channel ] = byte( index ? fixed : value - fixed );
			}
		}
		byte					*data	 = NULL;
		size_t					 size	 = 0;
		const pngEncodeOptions_t options = { 2, PNG_WRITE_RGB, false };
		if ( PNG_Encode( layer.Ptr( ), info.width, info.height, 3, 0, &options, &data, &size ) != PNG_OK ) {
			return false;
		}
		idFileLocal file( fileSystem->OpenFileWrite( outputs[ created ] + ".pending" ) );
		const bool	opened = static_cast<idFile *>( file ) != NULL;
		if ( opened ) {
			++created;
		}
		const bool success =
			opened && size <= remaining && file->Write( data, int( size ) ) == int( size ) && file->Sync( );
		PNG_FreeEncoded( data );
		if ( !success ) {
			return false;
		}
		remaining -= size;
	}
	return true;
}

// The decoded buffer always has four channels. Only an explicit skin
// alpha can mask the glow behind the chair panel.
static bool MountedSkinAlpha( const char *path, const idList<unsigned char> &bytes ) {
	if ( idStr::CheckExtension( path, ".tga" ) ) {
		return bytes.Num( ) >= 18 && bytes[ 16 ] == 32 && ( bytes[ 17 ] & 15 ) == 8;
	}
	pngInfo_t info;
	return idStr::CheckExtension( path, ".png" ) && PNG_ReadInfo( bytes.Ptr( ), bytes.Num( ), info ) == PNG_OK &&
		   info.bitDepth == 8 && ( info.colorType == PNG_COLOR_RGBA || info.colorType == PNG_COLOR_GRAY_ALPHA );
}

static idStr ChairPhase( int frame ) {
	return va( "textures/jkx/turret_chair_skin_0/emission_%02d.tga", frame );
}

// The projection, gain and alpha gate affect every texel. Use the actual
// winning source, including its encoding, independently of the material
// that requested the cube. ImageManager strips ".tga" from image names.
static bool InstalledReflection( assetSet_t &assets, const materialPlan_t &plan, campaignOutput_t &output, idStr &root,
								 bool &reuse ) {
	assetReference_t source;
	char			 logical[ 512 ];
	if ( !assets.Image( plan.nativeReflectionImage, source ) || source.builtin ||
		 !archiveView_t::Normalize( source.name, logical ) ) {
		return false;
	}
	idStr member = logical;
	idStr extension;
	member.ExtractFileExtension( extension );
	member.StripFileExtension( );
	const bool backing =
		plan.nativeReflectionStage == 0 || plan.reflectionScale[ 0 ] != 1.0f || plan.reflectionScale[ 1 ] != 1.0f;
	root			   = outputNamespace.Assets( "textures" ) + "reflections/" + member + "/" + extension +
						 va( "_%d%d_%08x_%08x_%08x/reflection", backing, plan.nativeReflectionAlpha,
							 idMath_FloatBits( plan.nativeReflectionGain ),
							 idMath_FloatBits( backing ? plan.reflectionScale[ 0 ] : 1.0f ),
							 idMath_FloatBits( backing ? plan.reflectionScale[ 1 ] : 1.0f ) );
	if ( root.Length( ) + 7 >= MAX_IMAGE_NAME ) {
		common->Warning( "jkxQ3Convert: reflection path too long for %s", source.name );
		return false;
	}
	int found = 0;
	for ( const char *face : reflectionFaceNames ) {
		if ( output.HasOutput( root + "_" + face + ".tga" ) ) {
			++found;
		}
	}
	reuse = found == 6;
	return !found || reuse;
}

static bool ExportMaterial( assetSet_t &assets, const shaderView_t &source, const idList<unsigned char> &shaderBytes,
							int shader, uint64_t otherHeld, const char *stem, idStr &nativeName, idList<idStr> &owned,
							uint64_t &remainingWork, uint64_t &remainingOutput, uint64_t &remainingImageWork,
							const char *implicitImage = NULL, const bspShader_t *compiledShader = NULL,
							bool actorFill = false, bool *opaqueOccluder = NULL, bool entityModeFrames = false,
							bool vertexAlphaIsOpaque = false, bool boundWorldMirror = false, bool noSelfShadow = false,
							bool vertexColorIsWhite = false, bool staticModel = false, bool customizable = false,
							bool *terrainBlend = NULL, const float *brushVertexLight = NULL,
							bool remotePortal = false ) {
	if ( opaqueOccluder != NULL ) {
		*opaqueOccluder = false;
	}
	materialSettings_t settings;
	settings.academyWater				   = outputNamespace.academy;
	settings.brushBlendWeights			   = terrainBlend != NULL;
	settings.brushVertexLight			   = brushVertexLight;
	settings.noSelfShadow				   = noSelfShadow;
	settings.actorFill					   = actorFill;
	// Outcast arena bodies omit campaign fill but still draw Force Speed images.
	settings.actorImages = actorFill || !idStr::Icmpn( stem, "mpbot_", 6 ) || !idStr::Icmpn( stem, "kyle_mp_", 8 );
	settings.entityModeFrames			   = entityModeFrames;
	settings.entityShaderClock			   = compiledShader != NULL || staticModel;
	settings.vertexAlphaIsOpaque		   = vertexAlphaIsOpaque;
	settings.vertexColorIsWhite			   = vertexColorIsWhite;
	settings.boundWorldMirror			   = boundWorldMirror;
	settings.remotePortal				   = remotePortal;
	settings.limits.maximumReferences	   = remainingWork;
	settings.assumeZeroEntityTextureOffset = compiledShader != NULL || staticModel;
	const uint64_t	   globalBudget = settings.limits.memoryLimit;
	if ( assets.MemoryBytes( ) + otherHeld + 262144 >= globalBudget ) {
		common->Warning( "jkxQ3Convert: source archive metadata leaves no material working budget" );
		return false;
	}
	settings.limits.memoryLimit -= size_t( assets.MemoryBytes( ) + otherHeld + 262144 );
	materialPlan_t		 plan;
	materialDiagnostic_t diagnostic;
	const bool planned = implicitImage != NULL ? PlanImplicitMaterial( implicitImage, settings, plan, diagnostic )
											   : PlanMaterial( source, shader, settings, plan, diagnostic );
	if ( terrainBlend ) {
		*terrainBlend = planned && plan.terrainBlend;
	}
	if ( !planned ) {
		char operation[ 256 ] = { 0 };
		char materialName[ 512 ] = { 0 };
		source.CopyToken( diagnostic.token, operation, sizeof( operation ) );
		const shaderRecord_t *record = source.Shader( shader );
		if ( record != NULL ) {
			source.CopyToken( record->nameToken, materialName, sizeof( materialName ) );
		}
		common->Warning( "jkxQ3Convert: material '%s' planning failed (%d, line %d, token '%s')",
						 implicitImage != NULL ? implicitImage : materialName, int( diagnostic.error ), diagnostic.line,
						 operation );
		return false;
	}
	if ( plan.sourceFog && plan.stages.Num( ) == 0 ) {
		common->Warning( "jkxQ3Convert: source fog requires native volume binding (RGB %g %g %g, opaque depth %g)",
						 double( plan.fogColor[ 0 ] ), double( plan.fogColor[ 1 ] ), double( plan.fogColor[ 2 ] ),
						 double( plan.fogDepth ) );
		return false;
	}
	remainingWork -= diagnostic.references;
	if ( compiledShader != NULL && ( compiledShader->surfaceFlags & raven::SURF_SKY ) != 0 && !plan.sourceSky ) {
		// Academy's ShaderForShaderNum resolves the runtime stages by name.
		// A compiled sky flag can survive a change to an ordinary painted ceiling.
		if ( !outputNamespace.academy || plan.implicitImage || !plan.stages.Num( ) ) {
			common->Warning( "jkxQ3Convert: compiled sky requires a supported authored skybox definition" );
			return false;
		}
		common->Warning( "jkxQ3Convert: compiled sky '%s' uses authored flat shader stages", compiledShader->name );
	}
	if ( compiledShader != NULL ) {
		plan.surface = NativeRavenSurface( compiledShader->surfaceFlags );
		// Explicit shader tags carry the artist's material choice even when the BSP omitted it.
		if ( plan.sourceMaterial <= 0 ) {
			plan.sourceMaterial = int( compiledShader->surfaceFlags & raven::MATERIAL_MASK );
		}
		plan.noMarks = ( plan.surface.flags & SURFACE_NO_MARKS ) != 0;
	}
	if ( plan.nativeBodyOverride ) {
		common->Printf( "jkxQ3Convert: composite shader excluded; native lit body uses %s\n", plan.stages[ 0 ].image );
	}
	if ( plan.HasSkyCube( ) ) {
		settings.academySky = outputNamespace.academy && compiledShader != NULL;
		return ExportSkyMaterial( assets, source, shaderBytes, plan, otherHeld, stem, nativeName, owned, remainingWork,
								  remainingOutput, remainingImageWork, settings );
	}
	const bool	   materialVideo = plan.stages.Num( ) == 1 && plan.stages[ 0 ].video;
	const uint64_t bookkeeping = uint64_t( MaterialImageCount( plan ) ) * 512 + uint64_t( owned.Num( ) );
	if ( bookkeeping > remainingWork ) {
		common->Warning( "jkxQ3Convert: material dependency bookkeeping exceeds remaining work budget" );
		return false;
	}
	remainingWork -= bookkeeping;
	const idStr prefix = outputNamespace.Assets( "textures" ) + stem + "/";
	campaignOutput_t *installed = InstalledMaterialOutput( assets );
	nativeName		   = prefix + "material";
	idList<assetReference_t> images;
	idList<idStr>			 paths;
	idList<int>				 mountedGlowPhases;
	idList<int>				 imageForSlot;
	const int				 imageCount = MaterialImageCount( plan );
	bool					 rendererDefault = false;
	imageForSlot.SetNum( imageCount );
	int slot = 0;
	for ( int i = 0; i < plan.stages.Num( ); ++i ) {
		for ( int frame = 0; frame < plan.stages[ i ].frameCount; ++frame ) {
			assetReference_t image;
			const bool		 inverseAlpha = plan.stages[ i ].inverseAlphaEmission;
			const char		*dependency = plan.stages[ i ].FrameImage( frame );
			const bool found = materialVideo ? assets.Find( dependency, image ) : assets.Image( dependency, image );
			if ( shader == -1 && assets.Count( ) > 0 &&
				 PlanAcademyDefaultImage( outputNamespace.academy, compiledShader, implicitImage, found, plan ) ) {
				common->Warning( "jkxQ3Convert: implicit BSP shader '%s' has no image, using Academy renderer default",
								 dependency );
				rendererDefault		   = true;
				imageForSlot[ slot++ ] = images.Append( assetReference_t( ) );
				mountedGlowPhases.Append( -1 );
				paths.Append( prefix + "renderer_default.tga" );
				continue;
			}
			if ( !found ) {
				common->Warning( "jkxQ3Convert: missing %s dependency %s", materialVideo ? "RoQ" : "image",
								 dependency );
				return false;
			}
			int selected = -1;
			for ( int j = 0; j < images.Num( ); ++j ) {
				if ( !inverseAlpha && mountedGlowPhases[ j ] < 0 && strcmp( images[ j ].name, image.name ) == 0 ) {
					selected = j;
					break;
				}
			}
			if ( selected < 0 ) {
				selected = images.Append( image );
				mountedGlowPhases.Append( inverseAlpha ? frame : -1 );
				if ( image.builtin ) {
					paths.Append( "_white" );
				} else if ( materialVideo ) {
					paths.Append( ( outputNamespace.Assets( "video" ) + "material/" ) + stem + ".roq" );
				} else if ( inverseAlpha ) {
					paths.Append( installed && !idStr::Cmp( stem, "turret_chair_skin_0" )
									  ? ChairPhase( frame )
									  : prefix + va( "emission_%02d.tga", frame ) );
				} else {
					idStr output = prefix;
					output += va( "image_%d", selected );
					output += image.name + strlen( image.name ) - 4;
					paths.Append( output );
				}
			}
			imageForSlot[ slot++ ] = selected;
		}
	}
	if ( plan.implicitImage && !rendererDefault ) {
		common->Printf( "jkxQ3Convert: implicit image material %s (native relighting approximation)\n",
						plan.stages[ 0 ].image );
	}
	const idStr	  materialPath = outputNamespace.Assets( "materials" ) + stem + ".mtr";
	idList<idStr> outputs;
	for ( int i = 0; i < images.Num( ); ++i ) {
		if ( !images[ i ].builtin ) {
			outputs.Append( paths[ i ] );
		}
	}
	idStr	   tintLayerSource;
	const bool layers = customizable && plan.stages.Num( ) && plan.stages[ 0 ].tintMask;
	if ( plan.stages.Num( ) ) {
		plan.stages[ 0 ].tintMask = layers;
	}
	if ( layers ) {
		if ( images.Num( ) != 1 || images[ 0 ].builtin || !idStr::CheckExtension( paths[ 0 ], ".png" ) ) {
			return false;
		}
		tintLayerSource			 = paths[ 0 ];
		settings.tintLayerSource = tintLayerSource.c_str( );
		idStr base = paths[ 0 ];
		base.StripFileExtension( );
		outputs.Append( base + "_tint.png" );
		outputs.Append( base + "_fixed.png" );
	}
	const bool	reflection	   = plan.nativeReflectionImage[ 0 ] != '\0';
	idStr		reflectionRoot = prefix + "reflection";
	bool		reuseCube	   = false;
	if ( reflection && installed && !InstalledReflection( assets, plan, *installed, reflectionRoot, reuseCube ) ) {
		return false;
	}
	if ( reflection && !reuseCube ) {
		for ( int face = 0; face < 6; ++face ) {
			outputs.Append( reflectionRoot + "_" + reflectionFaceNames[ face ] + ".tga" );
		}
	}
	const idStr sourcePath = outputNamespace.Assets( "source" ) + stem + ( plan.implicitImage ? ".image" : ".shader" );
	outputs.Append( sourcePath );
	outputs.Append( materialPath );
	for ( int i = 0; i < outputs.Num( ); ++i ) {
		const idStr pending = outputs[ i ] + ".pending";
		if ( fileSystem->ReadFile( outputs[ i ], NULL ) >= 0 || fileSystem->ReadFile( pending, NULL ) >= 0 ) {
			common->Warning( "jkxQ3Convert: material output set already exists: %s", outputs[ i ].c_str( ) );
			return false;
		}
	}
	// Account for all held parser/planner state before reading a dependency buffer.
	const uint64_t held =
		assets.MemoryBytes( ) + otherHeld + source.MemoryBytes( ) + uint64_t( shaderBytes.NumAllocated( ) ) +
		uint64_t( plan.stages.NumAllocated( ) ) * sizeof( materialStage_t ) + 262144 +
		uint64_t( owned.Num( ) + outputs.Num( ) + 16 ) * sizeof( idStr ) + uint64_t( outputs.Num( ) ) * 512;
	if ( held >= globalBudget ) {
		common->Warning( "jkxQ3Convert: material state exceeds the working-memory budget" );
		return false;
	}
	const uint64_t imageLimit = globalBudget - held < 64u * 1024u * 1024u ? globalBudget - held : 64u * 1024u * 1024u;
	idList<byte>	   glowPixels;
	mountedGlowFrame_t glowFrame  = { };
	uint64_t		   glowMemory = 0;
	if ( plan.mountedGlowImage[ 0 ] != '\0' ) {
		assetReference_t	  glow;
		idList<unsigned char> encoded;
		uint64_t			  peak = 0;
		if ( !assets.Image( plan.mountedGlowImage, glow ) ||
			 !ReadSourcePixels( assets, glow, imageLimit, encoded, glowPixels, glowFrame.width, glowFrame.height,
								remainingWork, peak, remainingImageWork, settings ) ) {
			common->Warning( "jkxQ3Convert: missing or invalid mounted glow image %s", plan.mountedGlowImage );
			return false;
		}
		glowFrame.rgba = glowPixels.Ptr( );
		glowMemory	   = glowPixels.NumAllocated( );
		if ( glowFrame.width < 1 || glowFrame.height < 1 || glowMemory >= imageLimit ) {
			return false;
		}
	}
	bool		   success	  = true;
	int			   created	  = 0;
	int			   promoted	  = 0;
	idList<unsigned char> bytes;
	idList<byte>		  mountedSkinPixels;
	int					  mountedWidth	= 0;
	int					  mountedHeight = 0;
	for ( int i = 0; i < images.Num( ) && success; ++i ) {
		if ( images[ i ].builtin ) {
			continue;
		}
		if ( rendererDefault ) {
			academyDefaultPixels_t pixels;
			AcademyDefaultPixels( pixels );
			idFileLocal file( fileSystem->OpenFileWrite( paths[ i ] + ".pending" ) );
			if ( static_cast<idFile *>( file ) == NULL ) {
				success = false;
				break;
			}
			++created;
			success = WriteSquareTga( *static_cast<idFile *>( file ), pixels, ACADEMY_DEFAULT_EDGE, remainingImageWork,
									  remainingOutput, settings );
			continue;
		}
		if ( mountedGlowPhases[ i ] >= 0 ) {
			uint64_t peak = 0;
			if ( mountedSkinPixels.Num( ) == 0 &&
				 ( !ReadSourcePixels( assets, images[ i ], imageLimit - glowMemory, bytes, mountedSkinPixels,
									  mountedWidth, mountedHeight, remainingWork, peak, remainingImageWork,
									  settings ) ||
				   !MountedSkinAlpha( images[ i ].name, bytes ) ) ) {
				common->Warning( "jkxQ3Convert: mounted glow requires an authored 8-bit skin alpha in %s",
								 images[ i ].name );
				success = false;
				break;
			}
			idFileLocal file( fileSystem->OpenFileWrite( paths[ i ] + ".pending" ) );
			if ( static_cast<idFile *>( file ) == NULL ) {
				success = false;
				break;
			}
			++created;
			materialSettings_t maskSettings		  = settings;
			maskSettings.outputLimit			  = remainingOutput;
			maskSettings.limits.maximumReferences = remainingImageWork;
			glowFrame.phase						  = mountedGlowPhases[ i ];
			success = WriteInverseAlphaEmission( *static_cast<idFile *>( file ), mountedSkinPixels.Ptr( ),
												 mountedSkinPixels.Num( ), mountedWidth, mountedHeight, maskSettings,
												 diagnostic, &glowFrame ) &&
					  file->Sync( );
			remainingOutput -= diagnostic.bytesWritten;
			remainingImageWork -= diagnostic.references;
			continue;
		}
		const uint64_t dependencyLimit = materialVideo && MAX_ROQ_BYTES < imageLimit ? MAX_ROQ_BYTES : imageLimit;
		const uint64_t readLimit	   = remainingOutput < dependencyLimit ? remainingOutput : dependencyLimit;
		if ( !assets.Read( images[ i ], bytes, readLimit ) ) {
			success = false;
			break;
		}
		if ( assets.Diagnostic( ).references > remainingWork ) {
			success = false;
			break;
		}
		remainingWork -= assets.Diagnostic( ).references;
		if ( materialVideo ) {
			roqInfo_t info;
			if ( !InspectRoq( bytes, info, remainingWork ) || info.audioChunks != 0 || info.width > 512 ||
				 info.height > 512 ) {
				common->Warning( "jkxQ3Convert: unsupported material RoQ '%s' at byte %d", images[ i ].name,
								 info.offset );
				success = false;
				break;
			}
		}
#ifdef JKX_SETUP
		// A videoMap may use the retail member only after its material-specific
		// checks above. The native parser opens it again to decode frame zero.
		if ( InstalledImage( images[ i ].name, bytes, paths[ i ] ) ) {
			outputs.RemoveIndex( created );
			continue;
		}
#endif
		// Generated passes and videos have different processing contracts.
		idStr shared;
		if ( !layers && !materialVideo && SharedSource( images[ i ].name, bytes, "image", shared ) ) {
			const int length = fileSystem->ReadFile( shared, NULL );
			if ( fileSystem->ReadFile( shared + ".pending", NULL ) >= 0 ) {
				success = false;
				break;
			}
			paths[ i ] = shared;
			if ( length >= 0 ) {
				void *existing = NULL;
				success		   = length == bytes.Num( ) && fileSystem->ReadFile( shared, &existing ) == length &&
								 existing != NULL && memcmp( existing, bytes.Ptr( ), length ) == 0;
				if ( existing != NULL ) {
					fileSystem->FreeFile( existing );
				}
				if ( !success ) {
					common->Warning( "jkxQ3Convert: conflicting shared image %s", shared.c_str( ) );
					break;
				}
				// Never promote or roll back an output owned by an earlier conversion.
				outputs.RemoveIndex( created );
				continue;
			}
			outputs[ created ] = shared;
		}
		const idStr pending = paths[ i ] + ".pending";
		idFileLocal file( fileSystem->OpenFileWrite( pending ) );
		if ( static_cast<idFile *>( file ) == NULL ) {
			success = false;
			break;
		}
		++created;
		success = file->Write( bytes.Ptr( ), bytes.Num( ) ) == bytes.Num( ) && file->Sync( );
		remainingOutput -= uint64_t( bytes.Num( ) );
	}
	if ( success && layers ) {
		success = WriteTintLayers( bytes, outputs, created, imageLimit, remainingImageWork, remainingOutput );
	}
	bytes.Clear( );
	if ( success && reflection && !reuseCube ) {
		success = ExportReflectionCube( assets, plan, reflectionRoot, imageLimit, created, remainingWork,
										remainingOutput, remainingImageWork, settings );
	}
	if ( success ) {
		const idStr pending = sourcePath + ".pending";
		idFileLocal file( fileSystem->OpenFileWrite( pending ) );
		if ( static_cast<idFile *>( file ) == NULL ) {
			success = false;
		} else {
			++created;
			const shaderRecord_t *record = source.Shader( shader );
			const void			 *descriptor = plan.implicitImage
												   ? static_cast<const void *>( plan.stages[ 0 ].image )
												   : static_cast<const void *>( shaderBytes.Ptr( ) + record->offset );
			const int descriptorBytes = plan.implicitImage ? int( strlen( plan.stages[ 0 ].image ) ) : record->length;
			success					  = uint64_t( descriptorBytes ) <= remainingOutput &&
										file->Write( descriptor, descriptorBytes ) == descriptorBytes && file->Sync( );
			if ( success ) {
				remainingOutput -= uint64_t( descriptorBytes );
			}
		}
	}
	if ( success ) {
		const idStr pending = materialPath + ".pending";
		idFileLocal file( fileSystem->OpenFileWrite( pending ) );
		if ( static_cast<idFile *>( file ) == NULL ) {
			success = false;
		} else {
			++created;
			idList<const char *> resolved;
			resolved.SetNum( imageCount );
			for ( int i = 0; i < imageCount; ++i ) {
				resolved[ i ] = paths[ imageForSlot[ i ] ].c_str( );
			}
			if ( reflection ) {
				resolved.Append( reflectionRoot.c_str( ) );
			}
			settings.limits.maximumReferences = remainingWork;
			if ( remainingOutput < settings.outputLimit ) {
				settings.outputLimit = remainingOutput;
			}
			success = WriteMaterial( source, plan, nativeName, resolved.Ptr( ), resolved.Num( ),
									 *static_cast<idFile *>( file ), settings, diagnostic ) &&
					  file->Sync( );
			remainingWork -= diagnostic.references;
			remainingOutput -= diagnostic.bytesWritten;
		}
	}
	for ( int i = 0; i < outputs.Num( ) && success; ++i ) {
		success = fileSystem->PromoteFile( outputs[ i ] + ".pending", outputs[ i ] );
		if ( success ) {
			++promoted;
		}
	}
	if ( !success ) {
		for ( int i = 0; i < created; ++i ) {
			fileSystem->RemoveFileChecked( outputs[ i ] + ".pending" );
		}
		for ( int i = 0; i < promoted; ++i ) {
			fileSystem->RemoveFileChecked( outputs[ i ] );
		}
		common->Warning( "jkxQ3Convert: material output failed; incomplete owned outputs removed" );
		return false;
	}
	const idMaterial *native =
		DeclManager_RegisterFile( materialPath, DECL_MATERIAL ) ? declManager->FindMaterial( nativeName, false ) : NULL;
	const surfTypes_t  surfaceTypes[ SURFACE_TYPE_COUNT ] = { SURFTYPE_NONE,  SURFTYPE_WOOD,   SURFTYPE_METAL,
															  SURFTYPE_STONE, SURFTYPE_GLASS,  SURFTYPE_LIQUID,
															  SURFTYPE_FLESH, SURFTYPE_PLASTIC };
	const materialCoverage_t expectedCoverage					= PlannedCoverage( plan );
	if ( native == NULL || native->TestMaterialFlag( MF_DEFAULTED ) || native->Coverage( ) != expectedCoverage ||
		 native->GetSurfaceType( ) != surfaceTypes[ plan.surface.type ] ||
		 ( materialVideo && native->CinematicLength( ) <= 0 ) ||
		 idStr::Icmp( native->GetFileName( ), materialPath ) != 0 ) {
		for ( int i = 0; i < outputs.Num( ); ++i ) {
			fileSystem->RemoveFileChecked( outputs[ i ] );
		}
		common->Warning( "jkxQ3Convert: native material '%s' failed verification (coverage %d, expected %d)",
						 nativeName.c_str( ), native != NULL ? int( native->Coverage( ) ) : -1,
						 int( expectedCoverage ) );
		return false;
	}
	if ( opaqueOccluder != NULL ) {
		*opaqueOccluder = IsOpaqueOccluder( plan, expectedCoverage );
	}
	common->Printf(
		"jkxQ3Convert: native material parse verified (coverage %d, %d native stages, surface type %d, flags 0x%x)\n",
		int( native->Coverage( ) ), native->GetNumStages( ), int( native->GetSurfaceType( ) ),
		native->GetSurfaceFlags( ) );
	common->Printf( "jkxQ3Convert: generated native material %s (%d source stages, %d frame passes, %d unique image "
					"references, %d removed lightmap stages, "
					"%d retained lighting records, %d approximations)\n",
					nativeName.c_str( ), plan.stages.Num( ), imageCount, images.Num( ), plan.excludedLightmapStages,
					plan.retainedLightingLines, plan.approximations );
	if ( plan.replacedEnvironmentStages != 0 || plan.enabledDetailStages != 0 ) {
		common->Printf(
			"jkxQ3Convert: %d environment stages replaced by one native specular profile; %d detail stages enabled\n",
			plan.replacedEnvironmentStages, plan.enabledDetailStages );
	}
	if ( plan.excludedSurfaceSpriteStages != 0 ) {
		common->Printf( "jkxQ3Convert: %s keeps the base material and omits %d Raven surface-sprite stages\n",
						nativeName.c_str( ), plan.excludedSurfaceSpriteStages );
	}
	if ( plan.sourceFlare[ 0 ] != '\0' ) {
		common->Printf( "jkxQ3Convert: %s records flare '%s'; native flare rendering is unimplemented\n",
						nativeName.c_str( ), plan.sourceFlare );
	}
	owned.Resize( owned.Num( ) + outputs.Num( ) );
	for ( int i = 0; i < outputs.Num( ); ++i ) {
		owned.Append( outputs[ i ] );
	}
	return true;
}

#include "Q3MaterialCommands.inl"

struct cinematicAudioSource_t {
	int			entity;
	const char *classname;
	const char *alias;
	const char *sourceKey;
	const char *sourceValue;
	const char *sample;
	int			flags;
	bool		music;
};

static bool RunnerText( const entityView_t &entities, int index, const char *key, char *out, int capacity );

static bool PrepareStarts( const bspView_t &bsp, int modelIndex, const entityView_t &entities,
						   idList<mapStart_t> &starts, geometrySettings_t &geometry, bool campaign, bool academy,
						   bool multiplayer ) {
	int count = 0;
	if ( modelIndex == 0 ) {
		for ( int i = 0; i < entities.Count( ); ++i ) {
			if ( PlayerStartClass( entities, i, academy, multiplayer ) ) {
				++count;
			}
		}
	}
	const uint64_t held = entities.MemoryBytes( ) + uint64_t( count + 16 ) * sizeof( mapStart_t ) + 4096;
	if ( held + uint64_t( bsp.FileBytes( ) ) + 65536 > geometry.limits.memoryLimit ) {
		common->Warning( "jkxQ3Convert: source entity/start metadata exceeds the working-memory budget" );
		return false;
	}
	starts.SetNum( count );
	int next = 0;
	for ( int i = 0; i < entities.Count( ) && next < count; ++i ) {
		if ( !PlayerStartClass( entities, i, academy, multiplayer ) ) {
			continue;
		}
		mapStart_t &start  = starts[ next++ ];
		start			   = mapStart_t( );
		start.sourceEntity = i;
		float angles[ 3 ]  = { 0, 0, 0 };
		bool  found;
		if ( !entities.Vector( i, "origin", start.origin, found ) || !entities.Vector( i, "angles", angles, found ) ||
			 ( !found && !entities.Scalar( i, "angle", angles[ 1 ], found ) ) ) {
			common->Warning( "jkxQ3Convert: invalid player-start pose at source entity %d", i );
			return false;
		}
		const idMat3 axis = idAngles( angles[ 0 ], angles[ 1 ], angles[ 2 ] ).ToMat3( );
		memcpy( start.rotation, axis.ToFloatPtr( ), sizeof( start.rotation ) );
		if ( ( ( academy && multiplayer ) || campaign ) &&
			 !RunnerText( entities, i, "targetname", start.spawnGroup, sizeof( start.spawnGroup ) ) ) {
			common->Warning( "jkxQ3Convert: invalid player-start targetname at source entity %d", i );
			return false;
		}
		if ( campaign && !RunnerText( entities, i, "target", start.campaignTarget, sizeof( start.campaignTarget ) ) ) {
			common->Warning( "jkxQ3Convert: invalid player-start target at source entity %d", i );
			return false;
		}
	}
	geometry.limits.memoryLimit -= size_t( held );
	geometry.limits.maximumReferences -= entities.Diagnostic( ).references;
	return true;
}

static const uint64_t RUNNER_SCRATCH_BYTES = 20u * 1024u * 1024u;
static const int	  RUNNER_LIMIT		   = 1024;
static const int	  RUNNER_SCRIPT_LIMIT  = 2 * 1024 * 1024;
static const int	  COMBAT_POINT_LIMIT   = 1024;

struct icarusSoundEntry_t {
	assetReference_t reference;
	idStr			 path;
	icarusSoundMode_t mode;
	bool			 music = false;
	bool			  looping = false;
};

static const int ICARUS_SOUND_LIMIT = 256;

struct campaignSoundContext_t {
	const assetSet_t		   &assets;
	const char				   *stem;
	idList<icarusSoundEntry_t> &entries;
};

struct campaignRunners_t {
	scriptRegistry_t		   programs;
	char					   railSounds[ 30 ][ 128 ] = { };
	bool					   readRailSounds		   = false;
	idList<flightClip_t>	   arenaRoffs;
	idList<icarusRoffRequest_t> motions;
	idList<int>				   vehicleCallbacks;
	idList<mapScriptRunner_t>  entries;
	idFile_Memory			  script;
	idList<icarusSoundEntry_t> sounds;
	idList<icarusSoundEntry_t> siegeSounds;
	idStr					   ambienceEntities;
	idStr					   objectImpactRoot;
	bool					   installedGuns	= false;
	bool					   objectHurt		= false;
	const char				  *playerDefinition = NULL;
};

// Shader identifiers carry playback policy. The decoded sample keeps the
// winning PK3 member's relative path even when several cues use it.
static idStr RetailWavePath( const char *member ) {
	idStr wave = outputNamespace.Assets( "sound" ) + ( !idStr::Icmpn( member, "sound/", 6 ) ? member + 6 : member );
	wave.SetFileExtension( "wav" );
	wave.ToLower( );
	return wave;
}

static bool ResolveIcarusSound( const assetSet_t &assets, const char *sample, assetReference_t &reference );
#ifdef JKX_SETUP
static bool InstalledSound( const char *path, bool &found );
#endif

static bool BindRetailSound( assetSet_t &assets, const assetReference_t &source, idStr &wave, idStrList &owned,
							 uint64_t limit, uint64_t *outputBudget, uint64_t *workBudget );

static bool ExportResolvedSound( assetSet_t &assets, const assetReference_t &reference, const idStr &output,
								 uint64_t inputLimit = 16u * 1024u * 1024u, uint64_t *outputBudget = NULL,
								 uint64_t *workBudget = NULL, bool refreshOwned = false, bool compareExisting = false );

static bool ExportIcarusSoundShader( const idStr &key, const idStr &sample, idStr &output, uint64_t &outputBudget,
									 bool music = false, bool globalVoice = false, bool looping = false,
									 bool arena = false );
static bool ExportJK2SceneCaptions( assetSet_t &assets, const char *sourceBsp, const char *stem,
									const idList<icarusSoundEntry_t> &sounds, idStrList &owned );
static bool PublishGeneratedFile( const idStr &output, const void *data, int length );

static bool HasAmbientSet( const entityView_t &entities, int i ) {
	const entityString_t *name = entities.Find( i, "soundSet" );
	return name && name->length;
}

struct localSoundSet_t {
	ambientBank_t bank = ambientBank_t::LOCAL;
	idStr	  name;
	idStr	  loop;
	idStrList oneShots;
	idStr	  bindings;
	int		  radius		= 250;
	int		  minimumWait	= 10;
	int		  maximumWait	= 25;
	int		  minimumVolume = 255;
	int		  maximumVolume = 255;
	bool	  exported		= false;
};

static int FindAmbientSoundSet( const idList<localSoundSet_t> &sets, const char *name ) {
	int match = -1;
	for ( int i = 0; i < sets.Num( ); ++i ) {
		if ( !sets[ i ].name.Icmp( name ) &&
			 ( match < 0 || ReplaceAmbientSet( sets[ match ].bank, sets[ i ].bank ) ) ) {
			match = i;
		}
	}
	return match;
}

static bool ReadAmbientSoundSets( assetSet_t &assets, idList<localSoundSet_t> &sets, uint64_t &work ) {
	assetReference_t	  source;
	idList<unsigned char> bytes;
	if ( !assets.Find( "sound/sound.txt", source ) || !assets.Read( source, bytes, 1024u * 1024u ) || !bytes.Num( ) ||
		 uint64_t( bytes.Num( ) ) > work ) {
		return false;
	}
	work -= uint64_t( bytes.Num( ) );
	bytes.Append( 0 );
	idLexer lexer( LEXFL_ALLOWPATHNAMES | LEXFL_NOFATALERRORS );
	if ( !lexer.LoadMemory( reinterpret_cast<const char *>( bytes.Ptr( ) ), bytes.Num( ) - 1, source.name ) ) {
		return false;
	}
	localSoundSet_t *set = NULL;
	idToken			 key;
	while ( lexer.ReadToken( &key ) ) {
		const bool general = !key.Icmp( "generalSet" );
		const bool bmodel  = !key.Icmp( "bmodelSet" );
		if ( general || bmodel || !key.Icmp( "localSet" ) ) {
			idToken name;
			if ( sets.Num( ) >= 512 || !lexer.ReadTokenOnLine( &name ) ||
				 !idGameDirPolicy::IsPortableSegment( name ) ) {
				return false;
			}
			set		  = &sets.Alloc( );
			set->name = name;
			set->bank = general ? ambientBank_t::GENERAL : bmodel ? ambientBank_t::BMODEL : ambientBank_t::LOCAL;
		} else if ( set != NULL ) {
			if ( key == ";" ) {
				set = NULL;
			} else if ( !key.Icmp( "subWaves" ) ||
						( set->bank != ambientBank_t::BMODEL && !key.Icmp( "loopedWave" ) ) ) {
				idToken sample;
				if ( !lexer.ReadTokenOnLine( &sample ) ) {
					return false;
				}
				if ( key.Icmp( "loopedWave" ) == 0 ) {
					set->loop = idStr( "sound/" ) + sample;
				} else {
					const idStr directory = idStr( "sound/" ) + sample + "/";
					while ( lexer.ReadTokenOnLine( &sample ) && sample != ";" ) {
						if ( set->oneShots.Num( ) >= 8 ) {
							common->Warning( "jkxQ3Convert: excess ambient waves on %s", set->name.c_str( ) );
							break;
						}
						set->oneShots.Append( directory + sample );
					}
				}
			} else if ( set->bank == ambientBank_t::LOCAL && key.Icmp( "radius" ) == 0 ) {
				set->radius = lexer.ParseInt( );
			} else if ( set->bank != ambientBank_t::BMODEL && !key.Icmp( "timeBetweenWaves" ) ) {
				set->minimumWait = lexer.ParseInt( );
				set->maximumWait = lexer.ParseInt( );
				if ( set->minimumWait > set->maximumWait ) {
					SwapValues( set->minimumWait, set->maximumWait );
				}
			} else if ( set->bank != ambientBank_t::BMODEL && !key.Icmp( "volRange" ) ) {
				set->minimumVolume = lexer.ParseInt( );
				set->maximumVolume = lexer.ParseInt( );
				if ( set->minimumVolume > set->maximumVolume ) {
					SwapValues( set->minimumVolume, set->maximumVolume );
				}
			}
		}
		lexer.SkipRestOfLine( );
	}
	return !lexer.HadError( );
}

static bool PublishLocalSound( assetSet_t &assets, const idStr &name, const idStr &sample, int slot,
							   localSoundSet_t &set, uint64_t &outputBudget, uint64_t &work, idStrList &owned ) {
	assetReference_t source;
	if ( !ResolveIcarusSound( assets, sample, source ) ) {
		// Keep the original subwave index. Removing a missing entry would increase
		// the chance of picking every other sound in AS_PlayLocalSet.
		common->Warning( "jkxQ3Convert: unresolved local sound set '%s' slot %d '%s'", set.name.c_str( ), slot,
						 sample.c_str( ) );
		return true;
	}
	const idStr leaf = name + ( slot ? va( "_%d", slot ) : "_loop" );
	idStr		path;
	if ( !BindRetailSound( assets, source, path, owned, 16u * 1024u * 1024u, &outputBudget, &work ) ) {
		common->Warning( "jkxQ3Convert: cannot export local ambient sample '%s'", sample.c_str( ) );
		return false;
	}

	// The set's own gain and radius are applied in addition to normal spatialization.
	const idStr shader = idStr( outputNamespace.assets ) + "_" + leaf;
	idStr		decl   = shader + "\n{\nvolume 1\n";
	if ( !slot ) {
		decl += "looping\n";
	}
	decl += path + "\n}\n";
	const idStr declaration = idStr( "sound/" ) + shader + ".sndshd";
	if ( uint64_t( decl.Length( ) ) > outputBudget || fileSystem->ReadFile( declaration, NULL ) >= 0 ||
		 !PublishGeneratedFile( declaration, decl.c_str( ), decl.Length( ) ) ) {
		return false;
	}
	outputBudget -= uint64_t( decl.Length( ) );
	owned.Append( declaration );
	set.bindings += slot ? va( "\"snd_set%d\" \"%s\"\n", slot, shader.c_str( ) )
						 : va( "\"snd_set_loop\" \"%s\"\n", shader.c_str( ) );
	return true;
}

static bool ExportLocalAmbience( const bspView_t &bsp, assetSet_t &assets, const char *stem, bool multiplayer,
								 idStr &entitiesText, uint64_t &outputBudget, uint64_t &work, idStrList &owned ) {
	entityView_t	 entities;
	entitySettings_t settings;
	settings.limits.memoryLimit		  = size_t( bsp.FileBytes( ) ) + 8u * 1024u * 1024u;
	settings.limits.maximumReferences = work;
	if ( !entities.Open( bsp, settings ) ) {
		common->Warning( "jkxQ3Convert: cannot read local ambient speaker entities (error %d)",
						 int( entities.Diagnostic( ).error ) );
		return false;
	}
	work -= entities.Diagnostic( ).references;
	idList<localSoundSet_t> sets;
	bool					loadedSets = false;
	int						count	   = 0;
	for ( int i = 1; i < entities.Count( ); ++i ) {
		const entityString_t *classname = entities.Find( i, "classname" );
		const entityString_t *soundSet	= entities.Find( i, "soundSet" );
		if ( classname == NULL || soundSet == NULL || !soundSet->length ||
			 !entities.Equal( *classname, "target_speaker" ) ) {
			continue;
		}
		if ( !loadedSets ) {
			if ( !ReadAmbientSoundSets( assets, sets, work ) ) {
				common->Warning( "jkxQ3Convert: cannot read retail local ambient sound sets" );
				return false;
			}
			loadedSets = true;
		}
		float origin[ 3 ];
		bool  found;
		if ( !entities.Vector( i, "origin", origin, found ) || !found || count >= 1024 ) {
			common->Warning( "jkxQ3Convert: invalid local ambient speaker %d or speaker limit exceeded", i );
			return false;
		}
		char key[ 128 ];
		if ( !RunnerText( entities, i, "soundSet", key, sizeof( key ) ) || uint64_t( sets.Num( ) ) > work ) {
			return false;
		}
		work -= uint64_t( sets.Num( ) );
		// S_AddLocalSet resolves the same name table as the listener mix.
		const int index = FindAmbientSoundSet( sets, key );
		if ( index < 0 ) {
			common->Warning( "jkxQ3Convert: source speaker %d has no local sound set '%.*s'", i,
							 int( soundSet->length ), entities.StringData( *soundSet ) );
			continue;
		}
		localSoundSet_t &set = sets[ index ];
		if ( !set.exported ) {
			// Retain the original numbering of published local samples.
			int ordinal = 0;
			for ( int j = 0; j < index; ++j ) {
				if ( sets[ j ].bank == set.bank ) {
					++ordinal;
				}
			}
			const char *bank = set.bank == ambientBank_t::LOCAL	   ? ""
							   : set.bank == ambientBank_t::BMODEL ? "brush_"
																   : "general_";
			const idStr name = va( "%s_ambient_%s%d", stem, bank, ordinal );
			if ( set.radius < 0 || set.radius > 8192 || set.minimumWait < 0 || set.maximumWait < set.minimumWait ||
				 set.maximumWait > 600 || set.minimumVolume < 0 || set.maximumVolume < set.minimumVolume ||
				 set.maximumVolume > 255 ) {
				common->Warning( "jkxQ3Convert: invalid local sound set '%s'", set.name.c_str( ) );
				return false;
			}
			if ( !set.loop.IsEmpty( ) &&
				 !PublishLocalSound( assets, name, set.loop, 0, set, outputBudget, work, owned ) ) {
				return false;
			}
			for ( int j = 0; j < set.oneShots.Num( ); ++j ) {
				if ( !set.oneShots[ j ].Right( 5 ).Icmp( "/null" ) ) {
					continue;
				}
				if ( !PublishLocalSound( assets, name, set.oneShots[ j ], j + 1, set, outputBudget, work, owned ) ) {
					return false;
				}
			}
			set.exported = true;
		}
		entitiesText +=
			va( "{\n\"classname\" \"target_speaker\"\n\"name\" \"q3_local_ambient_%d\"\n"
				"\"q3_source_entity\" \"%d\"\n\"source_classname\" \"target_speaker\"\n"
				"\"origin\" \"%.9g %.9g %.9g\"\n\"speaker_set\" \"1\"\n\"set_radius\" \"%d\"\n"
				"\"set_wait_min\" \"%d\"\n\"set_wait_max\" \"%d\"\n"
				"\"set_volume_min\" \"%d\"\n\"set_volume_max\" \"%d\"\n\"set_count\" \"%d\"\n",
				i, i, double( origin[ 0 ] ), double( origin[ 1 ] ), double( origin[ 2 ] ), set.radius, set.minimumWait,
				set.maximumWait, set.minimumVolume, set.maximumVolume, set.oneShots.Num( ) );
		if ( !multiplayer ) {
			float flags = 0;
			if ( !entities.Scalar( i, "spawnflags", flags, found ) || flags < 0 || flags > 2147483520.0f ) {
				return false;
			}
			if ( int( flags ) & 256 ) {
				entitiesText += "\"not_easy\" \"1\"\n";
			}
			if ( int( flags ) & 512 ) {
				entitiesText += "\"not_medium\" \"1\"\n";
			}
			if ( int( flags ) & 1024 ) {
				entitiesText += "\"not_hard\" \"1\"\n";
			}
		}
		entitiesText += set.bindings;
		entitiesText += "}\n";
		++count;
	}
	common->Printf( "jkxQ3Convert: exported %d local ambient source speakers\n", count );
	return true;
}

struct campaignRunContext_t {
	assetSet_t &assets;
	uint64_t   &work;
	idStrList  *skips = NULL;
	bool		arenaUse = false;
	idList<flightClip_t> *tracks   = NULL;
	scriptRegistry_t	 *programs = NULL;
};

// CROFFSystem::Cache tries the exact archive member first, then scripts/<stem>.rof.
static bool CacheArenaRoff( assetSet_t &assets, uint64_t &work, idList<flightClip_t> &tracks, const char *path ) {
	if ( !path || !*path || strlen( path ) >= 128 || strstr( path, ".." ) ||
		 strspn( path, "abcdefghijklmnopqrstuvwxyzABCDEFGHIJKLMNOPQRSTUVWXYZ0123456789_./-" ) != strlen( path ) ) {
		return false;
	}
	for ( int i = 0; i < tracks.Num( ); ++i ) {
		const flightClip_t &track = tracks[ i ];
		if ( !track.name.Icmp( path ) ) {
			return true;
		}
	}
	assetReference_t source;
	idStr			 member = path;
	if ( !assets.Find( member, source ) ) {
		member = idStr( "scripts/" ) + path;
		member.SetFileExtension( "rof" );
		if ( !assets.Find( member, source ) ) {
			return false;
		}
	}
	flightClip_t clip;
	idList<byte> bytes;
	if ( tracks.Num( ) >= 64 || !assets.Read( source, bytes, 20 + ROFF_FLIGHT_LIMIT * 32 + ROFF_NOTE_BYTES ) ||
		 assets.Diagnostic( ).references + uint64_t( bytes.Num( ) ) > work ||
		 !ReadRoffClip( bytes.Ptr( ), bytes.Num( ), clip, true ) ) {
		return false;
	}
	work -= assets.Diagnostic( ).references + uint64_t( bytes.Num( ) );
	clip.name = path;
	tracks.Append( clip );
	return true;
}

static bool LoadCampaignIcarusRun( const char *path, idList<unsigned char> &bytes, int maximumBytes, void *context ) {
	campaignRunContext_t &campaign = *static_cast<campaignRunContext_t *>( context );
	assetReference_t	  reference;
	if ( !campaign.assets.Find( path, reference ) ) {
		return false;
	}
	const scriptRegistry_t::program_t *cached =
		campaign.programs ? campaign.programs->Find( reference.archive, reference.entry ) : NULL;
	if ( cached ) {
		if ( cached->bytes.Num( ) > maximumBytes || cached->work > campaign.work ) {
			return false;
		}
		bytes = cached->bytes;
	} else if ( !campaign.assets.Read( reference, bytes, uint64_t( maximumBytes ) ) ) {
		return false;
	}
	const uint64_t archiveWork = cached ? cached->work : campaign.assets.Diagnostic( ).references;
	if ( archiveWork > campaign.work ) {
		return false;
	}
	campaign.work -= archiveWork;
	if ( campaign.programs && !cached ) {
		campaign.programs->Register( reference.archive, reference.entry, archiveWork, bytes );
	}
	if ( campaign.programs && idStr::CheckExtension( path, ".rof" ) ) {
		// Camera paths share the archive lookup, but are sampled data, not IBI.
		return true;
	}
	if ( campaign.arenaUse ? campaign.tracks != NULL : campaign.skips != NULL ) {
		icarusView_t script;
		if ( uint64_t( bytes.Num( ) ) > campaign.work ||
			 !script.Open( bytes.Ptr( ), bytes.Num( ), bspSettings_t( ), true ) ) {
			return false;
		}
		campaign.work -= bytes.Num( );
		icarusInstruction_t instruction;
		int					offset = icarusView_t::FIRST_INSTRUCTION;
		while ( script.ReadInstruction( offset, instruction ) ) {
			offset = instruction.nextOffset;
			icarusMember_t field;
			if ( campaign.arenaUse ) {
				if ( instruction.opcode == ravenIcarus::ID_PLAY ) {
					icarusMember_t name;
					if ( !script.ReadMember( instruction, 1, name ) ||
						 !CacheArenaRoff( campaign.assets, campaign.work, *campaign.tracks, name.Text( ) ) ) {
						common->Warning( "jkxQ3Convert: invalid arena motion in %s at %d", path, instruction.offset );
						return false;
					}
				}
				continue;
			}
			const char *dependency = script.LiteralDependency( instruction );
			if ( dependency == NULL || instruction.opcode != ravenIcarus::ID_SET ||
				 !script.ReadMember( instruction, 0, field ) || !field.Text( ) ||
				 idStr::Icmp( field.Text( ), "set_cinematic_skipscript" ) != 0 ) {
				continue;
			}
			char target[ 512 ];
			if ( !CanonicalIcarusPath( dependency, target ) || campaign.skips->Num( ) >= 64 ) {
				return false;
			}
			campaign.skips->AddUnique( idStr( target ) );
		}
	}
	return true;
}

static bool CollectCampaignAudio( campaignSoundContext_t &campaign, const char *sample, icarusSoundMode_t mode,
								  bool music, char ( &path )[ 128 ], bool looping = false ) {
	assetReference_t reference;
	if ( strlen( campaign.stem ) > 100 || ( music ? !campaign.assets.Find( sample, reference )
												  : !ResolveIcarusSound( campaign.assets, sample, reference ) ) ) {
		return false;
	}
	int index = 0;
	for ( ; index < campaign.entries.Num( ); ++index ) {
		const assetReference_t &previous = campaign.entries[ index ].reference;
		if ( previous.archive == reference.archive && previous.entry == reference.entry &&
			 campaign.entries[ index ].mode == mode && campaign.entries[ index ].music == music &&
			 campaign.entries[ index ].looping == looping ) {
			break;
		}
	}
	idStr::snPrintf( path, sizeof( path ), "%s%s_cue_%d", outputNamespace.Assets( "sound" ).c_str( ), campaign.stem,
					 index );
	if ( index == campaign.entries.Num( ) ) {
		if ( index >= ICARUS_SOUND_LIMIT ) {
			return false;
		}
		icarusSoundEntry_t entry = { reference, idStr( path ) + ".wav", mode, music, looping };
		campaign.entries.Append( entry );
	}
	return true;
}

static bool AdmitMissingKejimPatrolVoice( const char *sample, int offset, char ( &path )[ 128 ] ) {
	if ( offset != 107 || idStr::Icmp( sample, "sound/chars/st3/misc/30st3047.mp3" ) != 0 ) {
		return false;
	}
	path[ 0 ] = '\0';
	common->Warning( "jkxQ3Convert: missing retail patrol voice '%s' at byte %d; completing the voice task silently",
					 sample, offset );
	return true;
}

static bool CollectCampaignSound( const char *sample, int offset, icarusSoundMode_t mode, char ( &path )[ 128 ],
								  void *context ) {
	return CollectCampaignAudio( *static_cast<campaignSoundContext_t *>( context ), sample, mode, false, path,
								 mode == ICARUS_SOUND_LOOP ) ||
		   ( !outputNamespace.academy && AdmitMissingKejimPatrolVoice( sample, offset, path ) );
}

static bool RunnerText( const entityView_t &entities, int index, const char *key, char *out, int capacity ) {
	out[ 0 ]					= '\0';
	const entityString_t *value = entities.Find( index, key );
	if ( value != NULL && !entities.CopyString( *value, out, capacity ) ) {
		return false;
	}
	for ( const char *at = out; *at != '\0'; ++at ) {
		if ( *at < 32 || *at > 126 || *at == '"' || *at == '\\' ) {
			return false;
		}
	}
	return true;
}

static bool CollectDoorSounds( const doorSoundLibrary_t &library, const char *name, mapScriptRunner_t &runner,
							   campaignSoundContext_t &sounds, bool loopMovement ) {
	const doorSoundSet_t *set = library.Find( name );
	if ( set == NULL ) {
		return false;
	}
	for ( int cue = 0; cue < DOOR_SOUND_CUE_COUNT; ++cue ) {
		const idStr &sample = set->samples[ cue ];
		if ( !sample.IsEmpty( ) && !CollectCampaignAudio( sounds, sample.c_str( ), ICARUS_SOUND_DEFAULT, false,
														  runner.doorSounds[ cue ], loopMovement && cue == 1 ) ) {
			return false;
		}
	}
	return true;
}

static bool CanonicalIcarusPath( const char *value, idStr &path ) {
	char normalized[ 512 ];
	if ( !CanonicalIcarusPath( value, normalized ) ) {
		return false;
	}
	path = normalized;
	return true;
}

static int NavGoalSize( const entityView_t &entities, const entityString_t &classname ) {
	const char *const classes[] = { "waypoint_navgoal", "waypoint_navgoal_8", "waypoint_navgoal_4",
									"waypoint_navgoal_2", "waypoint_navgoal_1" };
	const int		  sizes[]	= { 16, 8, 4, 2, 1 };
	for ( int i = 0; i < 5; ++i ) {
		if ( entities.Equal( classname, classes[ i ] ) ) {
			return sizes[ i ];
		}
	}
	return 0;
}

static bool MapInlinesSourceWorld( idMapFile &map ) {
	const idMapEntity *worldModel = map.FindEntity( "q3_source_world" );
	return ( worldModel != NULL && worldModel->epairs.GetBool( "inline" ) ) ||
		   ( map.GetNumEntities( ) > 0 && map.GetEntity( 0 )->epairs.GetBool( "q3_brush_world" ) );
}

static bool HasCompiledAreaGeometry( const idList<procAreaBounds_t> &bounds ) {
	for ( int i = 0; i < bounds.Num( ); ++i ) {
		if ( bounds[ i ].hasVertices ) {
			return true;
		}
	}
	return false;
}

static bool ResolveKejimBaseDestination( assetSet_t &assets, const char *stem, const bspSettings_t &limits,
										 uint64_t &work, idStr &nextMap, const char *playerDefinition ) {
	if ( !idGameDirPolicy::IsPortableSegment( stem ) || strchr( stem, '.' ) != NULL || strlen( stem ) > 100 ) {
		return false;
	}
	assetReference_t	  reference;
	idList<unsigned char> bytes;
	const uint64_t		  maximumSourceBytes = 32u * 1024u * 1024u;
	const uint64_t sourceLimit = limits.memoryLimit < maximumSourceBytes ? limits.memoryLimit : maximumSourceBytes;
	if ( !assets.Find( "maps/kejim_base.bsp", reference ) || !assets.Read( reference, bytes, sourceLimit ) ||
		 assets.Diagnostic( ).references > work ) {
		return false;
	}
	work -= assets.Diagnostic( ).references;
	unsigned char digest[ idCrypto::SHA256_DIGEST_BYTES ];
	idCrypto::SHA256( bytes.Ptr( ), size_t( bytes.Num( ) ), digest );
	bytes.Clear( );
	char		hash[ sizeof( digest ) * 2 + 1 ];
	const char *digits = "0123456789abcdef";
	for ( int i = 0; i < int( sizeof( digest ) ); ++i ) {
		hash[ i * 2 ]	  = digits[ digest[ i ] >> 4 ];
		hash[ i * 2 + 1 ] = digits[ digest[ i ] & 15 ];
	}
	hash[ sizeof( digest ) * 2 ] = '\0';
	const idStr path			 = outputNamespace.Map( stem );
	idStr		alternateProc	 = path;
	alternateProc.SetFileExtension( MD5R_PROC_FILE_EXT );
	if ( fileSystem->ReadFile( alternateProc, NULL ) >= 0 ||
		 fileSystem->ReadFile( alternateProc + Lexer::sCompiledFileSuffix, NULL ) >= 0 ||
		 fileSystem->ReadFile( path + ".procc", NULL ) >= 0 || fileSystem->ReadFile( path + ".mapc", NULL ) >= 0 ) {
		return false;
	}
	{
		idFileLocal sidecar( fileSystem->OpenFileRead( path + ".entities.json", false ) );
		char		header[ 256 ];
		const int count = static_cast<idFile *>( sidecar ) != NULL ? sidecar->Read( header, sizeof( header ) - 1 ) : 0;
		if ( count <= 0 ) {
			return false;
		}
		header[ count ]		 = '\0';
		const idStr expected = va( "\"sourceBspSha256\":\"%s\"", hash );
		if ( strstr( header, expected.c_str( ) ) == NULL ) {
			return false;
		}
	}
	uint32_t crc;
	bool	 inlineWorld = false;
	{
		const int length = fileSystem->ReadFile( path + ".map", NULL );
		idMapFile map;
		if ( length <= 0 || length > 128 * 1024 * 1024 || uint64_t( length ) > limits.memoryLimit / 4 ||
			 !map.Parse( path.c_str( ), true, false, false ) || map.GetNumEntities( ) <= 0 ||
			 idStr::Icmp( map.GetEntity( 0 )->epairs.GetString( "title" ), "jk2" ) != 0 ||
			 ( playerDefinition != NULL &&
			   idStr::Icmp( map.GetEntity( 0 )->epairs.GetString( "player" ), playerDefinition ) != 0 ) ) {
			return false;
		}
		crc = map.GetGeometryCRC( );
		inlineWorld = MapInlinesSourceWorld( map );
	}
	idFileLocal			 proc( fileSystem->OpenFileRead( path + ".proc", false ) );
	procAreaView_t		 ownership;
	procAreaDiagnostic_t diagnostic;
	bspSettings_t		 procLimits = limits;
	procLimits.maximumReferences	= work;
	idList<procAreaBounds_t> compiledBounds;
	if ( static_cast<idFile *>( proc ) == NULL ||
		 !ReadProcAreas( *proc, crc, procLimits, ownership, diagnostic, inlineWorld ? &compiledBounds : NULL ) ) {
		return false;
	}
	if ( inlineWorld && !HasCompiledAreaGeometry( compiledBounds ) ) {
		common->Warning( "jkxQ3Convert: inline Base destination '%s' has an empty area PROC; recompile the map", stem );
		return false;
	}
	nextMap = idStr( outputNamespace.maps ) + "/" + stem;
	return true;
}

struct kejimBeamTrain_t {
	int			entity;
	int			model;
	const char *alias;
	const char *firstCorner;
	int			speed;
	bool		startOn;
};

static bool FindBeamTrainCorner( const entityView_t &entities, const char *alias, uint64_t &work, int &corner,
								 bool &hasOutput ) {
	corner	  = -1;
	hasOutput = false;
	for ( int i = 0; i < entities.Count( ); ++i ) {
		const uint64_t charge = uint64_t( entities.Entity( i )->pairCount ) + 1;
		if ( charge > work ) {
			return false;
		}
		work -= charge;
		const entityString_t *name = entities.Find( i, "targetname" );
		if ( name == NULL || !entities.Equal( *name, alias ) ) {
			continue;
		}
		const entityString_t *classname = entities.Find( i, "classname" );
		if ( classname == NULL ) {
			return false;
		}
		if ( entities.Equal( *classname, "path_corner" ) ) {
			if ( corner >= 0 ) {
				return false;
			}
			corner = i;
		} else {
			hasOutput = true;
		}
	}
	return true;
}

static bool ReadKejimBeamTrain( const bspView_t &bsp, const entityView_t &entities, const kejimBeamTrain_t &train,
								float flags, mapScriptRunner_t &runner, uint64_t &work ) {
	char		modelName[ 32 ];
	char		expectedModel[ 32 ];
	char		firstAlias[ 64 ];
	float		speed = 0;
	bool		found;
	bspModel_t	model;
	bspBrush_t	brush;
	bspShader_t shader;
	idStr::snPrintf( expectedModel, sizeof( expectedModel ), "*%d", train.model );
	if ( strcmp( runner.targetName, train.alias ) != 0 || flags != ( train.startOn ? 1 : 0 ) ||
		 !RunnerText( entities, train.entity, "model", modelName, sizeof( modelName ) ) ||
		 strcmp( modelName, expectedModel ) != 0 ||
		 !RunnerText( entities, train.entity, "target", firstAlias, sizeof( firstAlias ) ) ||
		 strcmp( firstAlias, train.firstCorner ) != 0 || !entities.Scalar( train.entity, "speed", speed, found ) ||
		 !found || speed != float( train.speed ) || !bsp.ReadModel( train.model, model ) || model.surfaceCount != 0 ||
		 model.brushCount != 1 || !bsp.ReadBrush( model.firstBrush, brush ) || brush.sideCount != 6 ||
		 !bsp.ReadShader( brush.shader, shader ) || shader.contents != raven::CONTENTS_TRANSLUCENT ||
		 strcmp( shader.name, "textures/system/nodraw" ) != 0 ) {
		return false;
	}
	for ( int i = 0; i < brush.sideCount; ++i ) {
		bspBrushSide_t side;
		if ( !bsp.ReadBrushSide( brush.firstSide + i, side ) || !bsp.ReadShader( side.shader, shader ) ||
			 strcmp( shader.name, "textures/system/nodraw" ) != 0 ) {
			return false;
		}
	}
	int	 corner;
	bool hasOutput;
	if ( !FindBeamTrainCorner( entities, firstAlias, work, corner, hasOutput ) || corner < 0 ) {
		return false;
	}
	int visited[ MAX_KEJIM_BEAM_TRAIN_CORNERS ];
	while ( runner.beamTrainCount < MAX_KEJIM_BEAM_TRAIN_CORNERS ) {
		const int index				= runner.beamTrainCount++;
		visited[ index ]			= corner;
		mapBeamTrainCorner_t &point = runner.beamTrainCorners[ index ];
		char				  next[ 64 ];
		point.speed = speed;
		if ( !entities.Vector( corner, "origin", point.origin, found ) || !found ||
			 !entities.Scalar( corner, "speed", point.speed, found ) || point.speed < 1 || point.speed > 4096 ||
			 !entities.Scalar( corner, "wait", point.wait, found ) ||
			 !entities.Scalar( corner, "spawnflags", point.flags, found ) ||
			 entities.Find( corner, "linear" ) != NULL ||
			 !RunnerText( entities, corner, "target", next, sizeof( next ) ) ) {
			return false;
		}
		if ( next[ 0 ] == '\0' ) {
			break;
		}
		if ( !FindBeamTrainCorner( entities, next, work, corner, hasOutput ) ) {
			return false;
		}
		if ( corner < 0 ) {
			if ( train.entity != 159 || strcmp( next, "laser_border6" ) != 0 || hasOutput ) {
				return false;
			}
			common->Printf( "jkxQ3Convert: Kejim beam train %d stops before absent '%s'\n", train.entity, next );
			break;
		}
		if ( hasOutput ) {
			idStr::Copynz( point.fire, next, sizeof( point.fire ) );
		}
		if ( corner == visited[ 0 ] ) {
			runner.beamTrainLoop = true;
			break;
		}
		for ( int i = 1; i <= index; ++i ) {
			if ( corner == visited[ i ] ) {
				return false;
			}
		}
		if ( runner.beamTrainCount == MAX_KEJIM_BEAM_TRAIN_CORNERS ) {
			return false;
		}
	}
	runner.beamTrainStartOn = train.startOn;
	return runner.beamTrainCount >= 2;
}

static bool ReadShotSwitch( const bspView_t &bsp, int modelIndex, mapScriptRunner_t &runner ) {
	bspModel_t	model;
	bspBrush_t	brush;
	bspShader_t shader;
	if ( !bsp.ReadModel( modelIndex, model ) || model.surfaceCount != 0 || model.brushCount != 1 ||
		 !bsp.ReadBrush( model.firstBrush, brush ) || brush.sideCount != 6 || !bsp.ReadShader( brush.shader, shader ) ||
		 strcmp( shader.name, "textures/system/shotonlyclip" ) != 0 ||
		 shader.contents != ( raven::CONTENTS_SHOTCLIP | raven::CONTENTS_TRANSLUCENT ) ) {
		return false;
	}
	int faces = 0;
	for ( int i = 0; i < brush.sideCount; ++i ) {
		bspBrushSide_t side;
		bspPlane_t	   plane;
		if ( !bsp.ReadBrushSide( brush.firstSide + i, side ) || side.shader != brush.shader ||
			 !bsp.ReadPlane( side.plane, plane ) ) {
			return false;
		}
		for ( int axis = 0; axis < 3; ++axis ) {
			const float normal = plane.normal[ axis ];
			if ( plane.normal[ ( axis + 1 ) % 3 ] != 0 || plane.normal[ ( axis + 2 ) % 3 ] != 0 ) {
				continue;
			}
			if ( normal == 1 && plane.distance == model.maximum[ axis ] ) {
				faces |= 1 << ( axis * 2 );
			} else if ( normal == -1 && -plane.distance == model.minimum[ axis ] ) {
				faces |= 1 << ( axis * 2 + 1 );
			}
		}
	}
	if ( faces != 63 ) {
		return false;
	}
	for ( int axis = 0; axis < 3; ++axis ) {
		if ( model.minimum[ axis ] >= model.maximum[ axis ] ) {
			return false;
		}
		runner.origin[ axis ]				 = 0.5f * model.minimum[ axis ] + 0.5f * model.maximum[ axis ];
		runner.shotSwitchBounds[ 0 ][ axis ] = model.minimum[ axis ] - runner.origin[ axis ];
		runner.shotSwitchBounds[ 1 ][ axis ] = model.maximum[ axis ] - runner.origin[ axis ];
	}
	return true;
}

static bool BindEncounterActorScript( assetSet_t &assets, const char *path, const char *stem, bool &bound,
									  idList<unsigned char> &bytes, idFile_Memory &translated, uint64_t &work,
									  campaignRunners_t &runners, campaignSoundContext_t *sounds = NULL,
									  bool actorPatrol = false ) {
	if ( bound ) {
		return true;
	}
	assetReference_t	reference;
	icarusView_t		view;
	icarusTranslation_t result = { };
	translated.Clear( false );
	if ( !assets.Find( path, reference ) || !assets.Read( reference, bytes, 4096u ) ||
		 !view.Open( bytes.Ptr( ), bytes.Num( ) ) ||
		 !( actorPatrol ? WriteIcarusActorPatrolScript( view, stem, &translated, result )
						: WriteIcarusScript( view, stem, &translated, result,
											 sounds != NULL ? CollectCampaignSound : NULL, sounds ) ) ) {
		common->Warning( "jkxQ3Convert: cannot translate encounter actor script '%s' (opcode %u at byte %d)", path,
						 result.opcode, result.offset );
		return false;
	}
	const uint64_t scriptWork = uint64_t( bytes.Num( ) ) * 3;
	const int	   length	  = translated.Length( );
	if ( scriptWork > work || length > RUNNER_SCRIPT_LIMIT - runners.script.Length( ) ||
		 runners.script.Write( translated.GetDataPtr( ), length ) != length ) {
		return false;
	}
	work -= scriptWork;
	bound = true;
	return true;
}

// This fallback serves map-authored, target-activated humanoids with native archetypes.
static bool IsPostTriggeredHumanoid( const entityView_t &entities, int index, const entityString_t &target ) {
	return target.length > 0 && entities.Find( index, "NPC_target" ) == NULL &&
		   entities.Find( index, "painScript" ) == NULL && entities.Find( index, "NPC_type" ) == NULL;
}

struct actorScriptBinding_t {
	const char *path;
	const char *stem;
	bool		navWait;
	bool		aim;
	int			instructions;
	bool		tripMine;
	bool		bound = false;

	idStr RetailScript( ) const {
		return idStr( path ).Mid( 8, idStr::Length( path ) - 12 );
	}
};

struct janBoothClip_t {
	const char *clip;
	const char *stem;
};

static bool CollectBoothClips( const mapRules_t &rules, idList<janBoothClip_t> &clips ) {
	idDict seen;
	for ( int i = 0; i < rules.entries.Num( ); ++i ) {
		const mapRule_t &rule = rules.entries[ i ];
		if ( rule.kind == "clip" ) {
			const char *clip = rule.match.GetString( "animation" );
			const char *stem = rule.set.GetString( "stem" );
			if ( idStr::Icmp( rule.match.GetString( "actor" ), "jan" ) || !*clip || !*stem || seen.FindKey( clip ) ) {
				return rule.Error( "invalid or duplicate booth animation" );
			}
			seen.Set( clip, stem );
			clips.Append( janBoothClip_t{ clip, stem } );
		}
	}
	return clips.Num( ) > 0;
}

struct postDeathDonor_t {
	int			entity;
	float		yaw;
	const char *target;
	const char *alias;
	const char *spawn;
	const char *anger;
	const char *firstGoal;
	const char *secondGoal;
	int			delayMilliseconds;
};

static bool MatchPostDeathDonorField( const entityView_t &entities, int index, const char *key, const char *expected,
									  bool script = false ) {
	const entityString_t *field = entities.Find( index, key );
	if ( expected[ 0 ] == '\0' ) {
		return field == NULL;
	}
	if ( field == NULL ) {
		return false;
	}
	const idStr value = script ? idStr( "kejim_post/" ) + expected : idStr( expected );
	return entities.Equal( *field, value.c_str( ) );
}

static bool HaveJanBoothClips( const mapRules_t &rules ) {
	idList<janBoothClip_t> clips;
	if ( !CollectBoothClips( rules, clips ) ) {
		return false;
	}
	if ( fileSystem->ReadFile( "def/jan_booth.def", NULL ) <= 0 ) {
		return false;
	}
	for ( int i = 0; i < clips.Num( ); ++i ) {
		const janBoothClip_t &clip = clips[ i ];
		if ( fileSystem->ReadFile( va( "models/jk2/%s.md5anim", clip.stem ), NULL ) <= 0 ) {
			return false;
		}
	}
	return true;
}

struct postCoreTroop_t {
	int			sourceEntity;
	int			flags;
	const char *firstGoal;
	const char *secondGoal;
	int			delayMilliseconds;
};

struct postWalkwayBrush_t {
	int			sourceEntity;
	int			model;
	int			flags;
	int			firstSurface;
	int			surfaceCount;
	int			firstBrush;
	int			brushCount;
	const char *alias;
	bool		replacement;
};

struct postFuelPulse_t {
	int			entity;
	int			aimEntity;
	const char *alias;
	const char *aimAlias;
	int			delay;
	int			jitter;
	bool		large;
};

struct postFuelSmoke_t {
	int			entity;
	int			aimEntity;
	const char *aimAlias;
};

struct postHallSteam_t {
	int			sourceEntity;
	const char *alias;
	const char *target;
	int			targetEntity;
};

static const char *const POST_HALL_EXPLOSIONS[] = {
	"effects/jk2/post_hall_huge.fx",
	"effects/jk2/post_hall_small.fx",
	"effects/jk2/post_hall_ion.fx",
};

struct walkwayExplosionSource_t {
	int			entity;
	const char *alias;
	const char *sourceEffect;
	int			nativeEffect;
};

// Keep the verified source profile in native types. Pointers into the rule file
// remain valid for the duration of a single campaign conversion.
template<class T> struct sourceTable_t {
	idList<T> entries;
	idDict	  slots;

	const T *Find( int index ) const {
		const int slot = slots.GetInt( va( "%d", index ), "-1" );
		return slot < 0 ? NULL : &entries[ slot ];
	}

	bool Insert( int index, const T &value ) {
		if ( Find( index ) ) {
			return false;
		}
		slots.SetInt( va( "%d", index ), entries.Append( value ) );
		return true;
	}
};

struct sourceFields_t {
	const idDict &data;
	int			  count = 0;
	bool		  valid = true;

	const char *Optional( const char *key ) {
		const idKeyValue *entry = data.FindKey( key );
		if ( !entry ) {
			return NULL;
		}
		++count;
		return entry->GetValue( );
	}

	const char *Text( const char *key ) {
		const char *value = Optional( key );
		if ( !value || strlen( value ) > 127 || strstr( value, ".." ) || strpbrk( value, "\\\"\r\n\t" ) ) {
			valid = false;
			return "";
		}
		return value;
	}

	int Number( const char *key ) {
		const char *value = Text( key );
		if ( !*value || strlen( value ) > 8 || strspn( value, "0123456789" ) != strlen( value ) ) {
			valid = false;
			return 0;
		}
		return data.GetInt( key );
	}

	bool Switch( const char *key ) {
		const int value = Number( key );
		valid &= value <= 1;
		return value == 1;
	}
};

struct campaignProfiles_t {
	sourceTable_t<const mapRule_t *> guards;
	idList<actorScriptBinding_t>	 encounters;

	actorScriptBinding_t *Encounter( const char *stem ) {
		for ( int i = 0; i < encounters.Num( ); ++i ) {
			if ( !idStr::Icmp( encounters[ i ].stem, stem ) ) {
				return &encounters[ i ];
			}
		}
		return NULL;
	}

	idList<actorScriptBinding_t>			squad;
	idList<actorScriptBinding_t>			spawn;
	sourceTable_t<int>						crystals;
	sourceTable_t<const mapRule_t *>		callbacks;
	sourceTable_t<cinematicAudioSource_t>	audio;
	sourceTable_t<kejimBeamTrain_t>			beam;
	sourceTable_t<postDeathDonor_t>			donor;
	sourceTable_t<postCoreTroop_t>			troop;
	sourceTable_t<postWalkwayBrush_t>		walkway;
	sourceTable_t<postFuelPulse_t>			pulse;
	sourceTable_t<postFuelSmoke_t>			smoke;
	sourceTable_t<postHallSteam_t>			steam;
	sourceTable_t<walkwayExplosionSource_t> explosion;

	bool Read( const mapRules_t &rules, const entityView_t &entities ) {
		for ( int i = 0; i < rules.entries.Num( ); ++i ) {
			const mapRule_t &rule = rules.entries[ i ];
			if ( rule.kind == "callback" ) {
				const idStr			 group	 = rule.match.GetString( "group" );
				actorScriptBinding_t binding = { rule.match.GetString( "script" ),	rule.set.GetString( "stem" ),
												 rule.set.GetBool( "navWait" ),		rule.set.GetBool( "aim" ),
												 rule.set.GetInt( "instructions" ), rule.set.GetBool( "tripMine" ) };
				if ( ( group != "squad" && group != "spawn" && group != "encounter" ) || !*binding.path ||
					 !*binding.stem || strlen( binding.path ) > 100 || strlen( binding.stem ) > 48 ||
					 ( group == "spawn" && binding.instructions <= 0 ) ||
					 ( group == "encounter" &&
					   ( strlen( binding.path ) <= 12 || idStr::Cmpn( binding.path, "scripts/", 8 ) ||
						 !idStr::CheckExtension( binding.path, ".ibi" ) ) ) ) {
					return rule.Error( "invalid actor callback binding" );
				}
				idList<actorScriptBinding_t> &items = group == "squad" ? squad : group == "spawn" ? spawn : encounters;
				for ( int j = 0; j < items.Num( ); ++j ) {
					if ( !idStr::Icmp( items[ j ].path, binding.path ) ||
						 !idStr::Icmp( items[ j ].stem, binding.stem ) ) {
						return rule.Error( "duplicate actor callback" );
					}
				}
				items.Append( binding );
				continue;
			}
			if ( rule.kind != "source" ) {
				continue;
			}
			const idStr profile	  = rule.match.GetString( "profile" );
			const int	index	  = rule.match.GetInt( "index" );
			const char *classname = rule.match.GetString( "classname" );
			if ( rule.expect != 1 || rule.require.GetNumKeyVals( ) || rule.match.GetNumKeyVals( ) != 3 || index <= 0 ||
				 !*classname ) {
				return rule.Error( "invalid indexed source profile" );
			}
			const entityString_t *type = index < entities.Count( ) ? entities.Find( index, "classname" ) : NULL;
			if ( !type || !entities.Equal( *type, classname ) ) {
				if ( rule.optional ) {
					continue;
				}
				return rule.Error( va( "expected entity %d of class %s", index, classname ) );
			}
			sourceFields_t fields = { rule.set };
			if ( profile == "guard" ) {
				const char			 *role	 = fields.Text( "role" );
				const char			 *target = fields.Optional( "target" );
				const entityString_t *name	 = entities.Find( index, "targetname" );
				const char			 *alias	 = fields.Optional( "alias" );
				const entityString_t *npc	 = entities.Find( index, "NPC_targetname" );
				if ( ( target && ( !name || !entities.Equal( *name, target ) ) ) ||
					 ( alias && ( !npc || !entities.Equal( *npc, alias ) ) ) || !guards.Insert( index, &rule ) ) {
					return rule.Error( va( "invalid or repeated actor identity for %d", index ) );
				}
				const char *const roles[] = {
					"field",  "turret",		  "pod",	"sentry",	   "elevator",	 "coolant",	  "catwalk", "miner",
					"cutter", "interrogator", "bridge", "tower",	   "upper",		 "warehouse", "rescue",	 "monitor",
					"patrol", "probeSquad",	  "radar",	"walkwayKyle", "cinematic2", "cinematic3" };
				bool supported = false;
				for ( const char *candidate : roles ) {
					supported |= !idStr::Cmp( role, candidate );
				}
				fields.valid &= supported;
				const char *const numbers[] = { "flags", "wait", "yaw" };
				for ( const char *key : numbers ) {
					if ( rule.set.FindKey( key ) ) {
						fields.Number( key );
					}
				}
				const char *const identifiers[] = { "goal", "spawn", "use" };
				for ( const char *key : identifiers ) {
					if ( rule.set.FindKey( key ) ) {
						fields.Text( key );
					}
				}
				if ( rule.set.FindKey( "special" ) ) {
					fields.Switch( "special" );
				}
			} else if ( profile == "crystal" ) {
				const entityString_t *alias = entities.Find( index, "script_targetname" );
				if ( !alias || !entities.Equal( *alias, fields.Text( "alias" ) ) || !crystals.Insert( index, index ) ) {
					return rule.Error( va( "invalid crystal pod %d", index ) );
				}
			} else if ( profile == "runner" ) {
				const entityString_t *use		= entities.Find( index, "usescript" );
				const char			 *script	= fields.Text( "script" );
				const idStr			  operation = fields.Text( "operation" );
				const char			 *alias		= fields.Optional( "alias" );
				const entityString_t *target	= entities.Find( index, "targetname" );
				if ( !use || !entities.Equal( *use, script ) ||
					 ( alias && ( !target || !entities.Equal( *target, alias ) ) ) ||
					 !callbacks.Insert( index, &rule ) ) {
					return rule.Error( va( "invalid script receiver %d", index ) );
				}
				if ( operation == "danger" ) {
					const int preset = fields.Number( "preset" );
					fields.valid &= preset > 0 && preset <= 3;
				} else if ( operation == "crystals" || operation == "busy" ) {
					fields.valid &= *fields.Text( "alternate" ) != 0 && *fields.Text( "stem" ) != 0;
				} else if ( operation == "comlink" || operation == "crystalProp" ) {
					fields.valid &= *fields.Text( "skip" ) != 0;
				} else if ( operation != "checkDoor" && operation != "finishDoor" && operation != "coolant" &&
							operation != "shutdown" && operation != "zaps" && operation != "rescue" &&
							operation != "dish" ) {
					return rule.Error( "unknown runner operation" );
				}
			} else if ( profile == "audio" ) {
				cinematicAudioSource_t row = { };
				row.entity				   = index;
				row.classname			   = classname;
				row.alias				   = fields.Text( "alias" );
				row.sourceKey			   = fields.Text( "sourceKey" );
				row.sourceValue			   = fields.Text( "sourceValue" );
				row.sample				   = fields.Text( "sample" );
				row.flags				   = fields.Number( "flags" );
				row.music				   = fields.Switch( "music" );
				if ( !audio.Insert( index, row ) ) {
					return rule.Error( "duplicate audio binding" );
				}
			} else if ( profile == "beam" ) {
				kejimBeamTrain_t row = { };
				row.entity			 = index;
				row.model			 = fields.Number( "model" );
				row.alias			 = fields.Text( "alias" );
				row.firstCorner		 = fields.Text( "firstCorner" );
				row.speed			 = fields.Number( "speed" );
				row.startOn			 = fields.Switch( "startOn" );
				if ( !beam.Insert( index, row ) ) {
					return rule.Error( "duplicate beam binding" );
				}
			} else if ( profile == "donor" ) {
				postDeathDonor_t row  = { };
				row.entity			  = index;
				row.yaw				  = fields.Number( "yaw" );
				row.target			  = fields.Text( "target" );
				row.alias			  = fields.Text( "alias" );
				row.spawn			  = fields.Text( "spawn" );
				row.anger			  = fields.Text( "anger" );
				row.firstGoal		  = fields.Text( "firstGoal" );
				row.secondGoal		  = fields.Text( "secondGoal" );
				row.delayMilliseconds = fields.Number( "delayMilliseconds" );
				if ( !donor.Insert( index, row ) ) {
					return rule.Error( "duplicate donor binding" );
				}
			} else if ( profile == "troop" ) {
				postCoreTroop_t row	  = { };
				row.sourceEntity	  = index;
				row.flags			  = fields.Number( "flags" );
				row.firstGoal		  = fields.Text( "firstGoal" );
				row.secondGoal		  = rule.set.FindKey( "secondGoal" ) ? fields.Text( "secondGoal" ) : NULL;
				row.delayMilliseconds = fields.Number( "delayMilliseconds" );
				if ( !troop.Insert( index, row ) ) {
					return rule.Error( "duplicate troop binding" );
				}
			} else if ( profile == "walkway" ) {
				postWalkwayBrush_t row = { };
				row.sourceEntity	   = index;
				row.model			   = fields.Number( "model" );
				row.flags			   = fields.Number( "flags" );
				row.firstSurface	   = fields.Number( "firstSurface" );
				row.surfaceCount	   = fields.Number( "surfaceCount" );
				row.firstBrush		   = fields.Number( "firstBrush" );
				row.brushCount		   = fields.Number( "brushCount" );
				row.alias			   = fields.Text( "alias" );
				row.replacement		   = fields.Switch( "replacement" );
				if ( !walkway.Insert( index, row ) ) {
					return rule.Error( "duplicate walkway binding" );
				}
			} else if ( profile == "pulse" ) {
				postFuelPulse_t row = { };
				row.entity			= index;
				row.aimEntity		= fields.Number( "aimEntity" );
				row.alias			= fields.Text( "alias" );
				row.aimAlias		= fields.Text( "aimAlias" );
				row.delay			= fields.Number( "delay" );
				row.jitter			= fields.Number( "jitter" );
				row.large			= fields.Switch( "large" );
				if ( !pulse.Insert( index, row ) ) {
					return rule.Error( "duplicate pulse binding" );
				}
			} else if ( profile == "smoke" ) {
				postFuelSmoke_t row = { };
				row.entity			= index;
				row.aimEntity		= fields.Number( "aimEntity" );
				row.aimAlias		= fields.Text( "aimAlias" );
				if ( !smoke.Insert( index, row ) ) {
					return rule.Error( "duplicate smoke binding" );
				}
			} else if ( profile == "steam" ) {
				postHallSteam_t row = { };
				row.sourceEntity	= index;
				row.alias			= fields.Text( "alias" );
				row.target			= fields.Text( "target" );
				row.targetEntity	= fields.Number( "targetEntity" );
				if ( !steam.Insert( index, row ) ) {
					return rule.Error( "duplicate steam binding" );
				}
			} else if ( profile == "explosion" ) {
				walkwayExplosionSource_t row = { };
				row.entity					 = index;
				row.alias					 = fields.Text( "alias" );
				row.sourceEffect			 = fields.Text( "sourceEffect" );
				row.nativeEffect			 = fields.Number( "nativeEffect" );
				if ( row.nativeEffect > 3 ) {
					return rule.Error( "invalid explosion effect" );
				}
				if ( !explosion.Insert( index, row ) ) {
					return rule.Error( "duplicate explosion binding" );
				}
			} else {
				return rule.Error( "unknown source profile" );
			}
			if ( !fields.valid || fields.count != rule.set.GetNumKeyVals( ) ) {
				return rule.Error( va( "invalid fields in %s profile", profile.c_str( ) ) );
			}
		}
		return true;
	}
};

struct firstWalkwayCallback_t {
	int			sourceEntity;
	const char *alias;
	const char *path;
	int			length;
	const char *sha256;
};

static const firstWalkwayCallback_t *FirstWalkwayCallback( const idList<firstWalkwayCallback_t> &callbacks,
														   int									 index ) {
	for ( int i = 0; i < callbacks.Num( ); ++i ) {
		if ( index == callbacks[ i ].sourceEntity ) {
			return &callbacks[ i ];
		}
	}
	return NULL;
}

static bool FirstWalkwayCallbackIdentity( const firstWalkwayCallback_t &callback, const idList<unsigned char> &bytes ) {
	if ( bytes.Num( ) != callback.length ) {
		return false;
	}
	unsigned char digest[ idCrypto::SHA256_DIGEST_BYTES ];
	idCrypto::SHA256( bytes.Ptr( ), size_t( bytes.Num( ) ), digest );
	const char *hex = "0123456789abcdef";
	for ( int i = 0; i < int( sizeof( digest ) ); ++i ) {
		if ( hex[ digest[ i ] >> 4 ] != callback.sha256[ i * 2 ] ||
			 hex[ digest[ i ] & 15 ] != callback.sha256[ i * 2 + 1 ] ) {
			return false;
		}
	}
	return true;
}

static const mapScriptRunner_t *FirstWalkwayReceiver( const campaignRunners_t &runners, int sourceEntity,
													  const char *alias ) {
	for ( int i = 0; i < runners.entries.Num( ); ++i ) {
		const mapScriptRunner_t &entry = runners.entries[ i ];
		if ( entry.sourceEntity == sourceEntity &&
			 ( strcmp( entry.targetName, alias ) == 0 || strcmp( entry.scriptTargetName, alias ) == 0 ||
			   ( entry.triggerModel > 0 && strcmp( entry.relayTarget, alias ) == 0 ) ) ) {
			return &entry;
		}
	}
	return NULL;
}

static bool CheckFirstWalkwayClosure( const entityView_t &entities, const campaignRunners_t &runners,
									  const mapRules_t &rules ) {
	bool complete = true;
	for ( int i = 0; i < rules.entries.Num( ); ++i ) {
		const mapRule_t &rule = rules.entries[ i ];
		if ( rule.kind != "receiver" ) {
			continue;
		}
		const int	index = rule.match.GetInt( "index", "-1" );
		const char *alias = rule.match.GetString( "alias" );
		if ( rule.set.GetBool( "absent" ) ) {
			const char *const aliasKeys[] = { "targetname", "script_targetname", "NPC_targetname" };
			for ( int j = 0; j < entities.Count( ); ++j ) {
				for ( const char *key : aliasKeys ) {
					const entityString_t *field = entities.Find( j, key );
					if ( field && entities.Equal( *field, alias ) ) {
						return rule.Error( va( "expected no receiver for %s, found %d", alias, j ) );
					}
				}
			}
			continue;
		}
		// Hazard brushes come directly from the BSP entity table.
		const entityString_t *type	 = entities.Find( index, "classname" );
		const entityString_t *name	 = entities.Find( index, "targetname" );
		const char			 *script = rule.set.GetString( "script" );
		if ( !*script && type && name && entities.Equal( *type, "trigger_hurt" ) && entities.Equal( *name, alias ) ) {
			continue;
		}
		const mapScriptRunner_t *entry = FirstWalkwayReceiver( runners, index, alias );
		if ( ( !entry && !rule.optional ) || ( entry && *script && strcmp( entry->sourceScript, script ) ) ) {
			return rule.Error( va( "missing receiver %d '%s' or wrong script", index, alias ) );
		}
	}
	for ( const hallRoffBinding_t &binding : HALL_ROFF_BINDINGS ) {
		if ( binding.frameCount != 160 ) {
			continue;
		}
		const mapScriptRunner_t *mover = FirstWalkwayReceiver( runners, binding.sourceEntity, binding.alias );
		if ( mover == NULL || !mover->scriptedMover || mover->usableModel != binding.model ||
			 mover->scriptedRoffs.Num( ) != 1 || mover->scriptedRoffs[ 0 ].frameCount != binding.frameCount ) {
			common->Warning( "jkxQ3Convert: first walkway missing exact motion %d '%s'", binding.sourceEntity,
							 binding.alias );
			complete = false;
		}
	}
	const mapScriptRunner_t *trigger  = FirstWalkwayReceiver( runners, 18, "run_hall_fall" );
	const mapScriptRunner_t *timer	  = FirstWalkwayReceiver( runners, 316, "run_explosion_timer" );
	const mapScriptRunner_t *camera	  = FirstWalkwayReceiver( runners, 1788, "hall_fall_cam1" );
	const mapScriptRunner_t *hall2b	  = FirstWalkwayReceiver( runners, 1781, "hall2b" );
	const mapScriptRunner_t *pipeClip = FirstWalkwayReceiver( runners, 13, "broken_pipes" );
	const mapScriptRunner_t *pipeJet  = FirstWalkwayReceiver( runners, 1552, "fuel_smoke2" );
	const mapScriptRunner_t *trail	  = FirstWalkwayReceiver( runners, 1770, "hall_trail" );
	if ( trigger == NULL || trigger->triggerModel != 8 || trigger->inactive || trigger->wait != -1 ||
		 trigger->triggerUse || trigger->triggerFacing || trigger->triggerNPCOnly || trigger->triggerAnyActor ||
		 timer == NULL || timer->triggerModel != 135 || timer->inactive || timer->wait != -1 || timer->triggerUse ||
		 timer->triggerFacing || timer->triggerNPCOnly || timer->triggerAnyActor || camera == NULL ||
		 !camera->referenceTag || !camera->cameraTag || hall2b == NULL || !hall2b->walkwayRoffBreak ||
		 hall2b->scriptedRoffs.Num( ) != 1 || hall2b->scriptedRoffs[ 0 ].frameCount != 60 || pipeClip == NULL ||
		 pipeClip->toggleActorClipModel != 5 || pipeJet == NULL || pipeJet->fuelPulseDelay != 200 ||
		 pipeJet->fuelSmoke || trail == NULL || !trail->walkwayTrail || trail->walkwayTrailEffect == NULL ) {
		common->Warning( "jkxQ3Convert: first walkway is missing a touch, camera, joined breakage or timer contract" );
		return false;
	}
	return complete;
}

class sourceTargetIndex_t {
public:
	explicit sourceTargetIndex_t( const entityView_t &source )
		: entities( source ), targets( DEFAULT_HASH_SIZE, source.Count( ) ) {
	}

	bool Build( uint64_t &memory, uint64_t &work ) {
		const uint64_t capacity = sizeof( int ) * ( uint64_t( DEFAULT_HASH_SIZE ) + entities.Count( ) );
		if ( capacity > memory ) {
			return false;
		}
		for ( int index = 0; index < entities.Count( ); ++index ) {
			const uint64_t cost = uint64_t( entities.Entity( index )->pairCount ) + 1;
			if ( cost > work ) {
				return false;
			}
			work -= cost;
			const entityString_t *name = entities.Find( index, "targetname" );
			char				  alias[ 128 ];
			if ( name != NULL && name->length < sizeof( alias ) &&
				 entities.CopyString( *name, alias, sizeof( alias ) ) ) {
				targets.Add( targets.GenerateKey( alias, false ), index );
			}
		}
		memory -= targets.Allocated( );
		return true;
	}

	bool FindUnique( const char *alias, uint64_t &work, int &match ) const {
		match = -1;
		for ( int index = targets.First( targets.GenerateKey( alias, false ) ); index >= 0;
			  index		= targets.Next( index ) ) {
			const uint64_t cost = uint64_t( entities.Entity( index )->pairCount ) + 1;
			if ( cost > work ) {
				return false;
			}
			work -= cost;
			const entityString_t *name = entities.Find( index, "targetname" );
			if ( name != NULL && entities.Equal( *name, alias ) ) {
				if ( match >= 0 ) {
					return false;
				}
				match = index;
			}
		}
		return match >= 0;
	}

private:
	const entityView_t &entities;
	idHashIndex			targets;
};

static bool IsBrushlessForceField( const bspView_t &bsp, const bspModel_t &model ) {
	if ( model.brushCount != 0 || model.surfaceCount <= 0 || model.surfaceCount > 16 ) {
		return false;
	}
	for ( int i = 0; i < model.surfaceCount; ++i ) {
		bspSurface_t surface;
		bspShader_t	 shader;
		if ( !bsp.ReadSurface( model.firstSurface + i, surface ) || !bsp.ReadShader( surface.shader, shader ) ||
			 ( shader.surfaceFlags & raven::SURF_FORCEFIELD ) == 0 ) {
			return false;
		}
	}
	return true;
}

static bool ReadSourceEffectAim( const entityView_t &entities, const sourceTargetIndex_t &targets, int source,
								 uint64_t &work, const float origin[ 3 ], float targetOrigin[ 3 ], idVec3 &direction ) {
	char targetName[ 128 ];
	int	 target;
	bool found;
	if ( !RunnerText( entities, source, "target", targetName, sizeof( targetName ) ) || targetName[ 0 ] == '\0' ||
		 !targets.FindUnique( targetName, work, target ) || !entities.Vector( target, "origin", targetOrigin, found ) ||
		 !found ) {
		return false;
	}
	direction.Set( targetOrigin[ 0 ] - origin[ 0 ], targetOrigin[ 1 ] - origin[ 1 ], targetOrigin[ 2 ] - origin[ 2 ] );
	const float length = direction.Normalize( );
	return length > 0.0f && bspView_t::FloatIsFinite( length );
}

static bool ReadBaseMouseZapTargets( const entityView_t &entities, uint64_t &work,
									 idList<const char *> &absentTargets ) {
	int receivers = 0;
	for ( int i = 0; i < entities.Count( ); ++i ) {
		const uint64_t cost = uint64_t( entities.Entity( i )->pairCount ) * 2 + 1;
		if ( cost > work ) {
			return false;
		}
		work -= cost;
		const entityString_t *target = entities.Find( i, "targetname" );
		if ( target == NULL ) {
			continue;
		}
		if ( entities.Equal( *target, "mousebolton" ) || entities.Equal( *target, "mouseboltoff" ) ) {
			// The retail script issues these calls, but the original map supplies no receivers.
			return false;
		}
		if ( entities.Equal( *target, "mousebolt" ) ) {
			const entityString_t *classname = entities.Find( i, "classname" );
			if ( classname == NULL || !entities.Equal( *classname, "fx_runner" ) ) {
				return false;
			}
			++receivers;
		}
	}
	absentTargets.Append( "mousebolton" );
	absentTargets.Append( "mouseboltoff" );
	return receivers == 8;
}

static bool ReadSecurityAimPath( const entityView_t &entities, int source, uint64_t &work, mapScriptRunner_t &train ) {
	float flags	 = 0;
	float linear = 0;
	float speed	 = 100; // Raven SP_func_train default.
	bool  found;
	char  next[ 128 ];
	if ( !entities.Vector( source, "origin", train.origin, found ) || !found ||
		 !entities.Scalar( source, "spawnflags", flags, found ) || flags != 1 ||
		 !entities.Scalar( source, "linear", linear, found ) || linear != 1 ||
		 !entities.Scalar( source, "speed", speed, found ) || speed < 1 || speed > 4096 ||
		 !RunnerText( entities, source, "target", next, sizeof( next ) ) ) {
		return false;
	}
	train.sourceEntity	   = source;
	train.beamTrainStartOn = true;
	train.linearAimTrain   = true;
	int visited[ MAX_KEJIM_BEAM_TRAIN_CORNERS ];
	for ( int i = 0; i < MAX_KEJIM_BEAM_TRAIN_CORNERS; ++i ) {
		int	 corner;
		bool hasOutput;
		if ( next[ 0 ] == '\0' || !FindBeamTrainCorner( entities, next, work, corner, hasOutput ) || corner < 0 ||
			 hasOutput ) {
			return false;
		}
		for ( int j = 0; j < i; ++j ) {
			if ( corner == visited[ j ] ) {
				train.beamTrainLoop = j == 0 && i >= 2;
				return train.beamTrainLoop;
			}
		}
		visited[ i ]				= corner;
		mapBeamTrainCorner_t &point = train.beamTrainCorners[ i ];
		point.speed					= speed;
		if ( !entities.Vector( corner, "origin", point.origin, found ) || !found ||
			 !entities.Scalar( corner, "speed", point.speed, found ) || point.speed < 1 || point.speed > 4096 ||
			 !entities.Scalar( corner, "wait", point.wait, found ) ||
			 !entities.Scalar( corner, "spawnflags", point.flags, found ) ||
			 !RunnerText( entities, corner, "target", next, sizeof( next ) ) ) {
			return false;
		}
		++train.beamTrainCount;
	}
	return false;
}

static bool ReadSecurityCamera( const entityView_t &entities, const sourceTargetIndex_t &targets, int source, int flags,
								uint64_t &work, mapScriptRunner_t &camera, campaignRunners_t &runners ) {
	float wait = 0.5f;
	bool  found;
	char  aimAlias[ 128 ];
	char  cycleAlias[ 128 ];
	int	  aim;
	if ( ( flags & ~1 ) != 0 || entities.Find( source, "origin" ) == NULL ||
		 !entities.Scalar( source, "angle", camera.securityBaseYaw, found ) ||
		 !entities.Scalar( source, "wait", wait, found ) || wait < 0 || wait > 60 ||
		 !RunnerText( entities, source, "target", aimAlias, sizeof( aimAlias ) ) || aimAlias[ 0 ] == '\0' ||
		 !targets.FindUnique( aimAlias, work, aim ) ||
		 !RunnerText( entities, source, "target2", cycleAlias, sizeof( cycleAlias ) ) ) {
		return false;
	}
	camera.securityNextEntity = -1;
	if ( cycleAlias[ 0 ] != '\0' ) {
		if ( idStr::Icmpn( cycleAlias, "sec_cam", 7 ) != 0 ||
			 !targets.FindUnique( cycleAlias, work, camera.securityNextEntity ) ) {
			return false;
		}
		const entityString_t *type = entities.Find( camera.securityNextEntity, "classname" );
		if ( type == NULL || !entities.Equal( *type, "misc_camera" ) ) {
			return false;
		}
	}
	const char *const outputs[] = { "target3", "target4", "closetarget" };
	for ( int i = 0; i < 3; ++i ) {
		if ( !RunnerText( entities, source, outputs[ i ], camera.securityOutput[ i ],
						  sizeof( camera.securityOutput[ i ] ) ) ) {
			return false;
		}
	}
	const entityString_t *aimClass = entities.Find( aim, "classname" );
	float				  look[ 3 ];
	if ( aimClass == NULL || !entities.Vector( aim, "origin", look, found ) || !found ) {
		return false;
	}
	if ( entities.Equal( *aimClass, "func_train" ) ) {
		mapScriptRunner_t train = { };
		if ( !ReadSecurityAimPath( entities, aim, work, train ) ) {
			return false;
		}
		idStr::Copynz( train.targetName, aimAlias, sizeof( train.targetName ) );
		idStr::Copynz( camera.securityAim, aimAlias, sizeof( camera.securityAim ) );
		runners.entries.Append( train );
	} else if ( !entities.Equal( *aimClass, "info_null" ) ) {
		return false;
	}
	const idVec3 direction( look[ 0 ] - camera.origin[ 0 ], look[ 1 ] - camera.origin[ 1 ],
							look[ 2 ] - camera.origin[ 2 ] );
	if ( direction.LengthSqr( ) < 0.000001f ) {
		return false;
	}
	const idMat3 axis = direction.ToAngles( ).ToMat3( );
	for ( int i = 0; i < 9; ++i ) {
		camera.securityAxis[ i ] = axis[ i / 3 ][ i % 3 ];
	}
	camera.securityFlags  = flags;
	camera.securityWaitMs = int( wait * 1000.0f + 0.5f );
	camera.securityCamera = true;
	return true;
}

// Raven JK2 misc_model_breakable_init: only inert SOLID-bit placements
// use this path. Animated, targeted and damageable props remain separate.
static bool SimplePlacedModel( const entityView_t &entities, int index, bool academyRack = false ) {
	const char *const keys[] = { "classname",  "model",			 "origin",	   "angle", "angles",
								 "modelscale", "modelscale_vec", "spawnflags", "mins",	"maxs" };
	int				  fields = 0;
	for ( const char *key : keys ) {
		fields += entities.Find( index, key ) != NULL;
	}
	// Academy's editor writes autobound alongside the actual mins/maxs.
	// SP_misc_model_gun_rack selects the Kejim mesh regardless of editor model.
	if ( academyRack && entities.Find( index, "autobound" ) && entities.Find( index, "mins" ) &&
		 entities.Find( index, "maxs" ) ) {
		++fields;
	}
	return fields == entities.Entity( index )->pairCount;
}

static bool ReadPlacedModel( const entityView_t &entities, int index, bool scenery, int flags,
							 mapScriptRunner_t &runner, const char *preset = NULL, bool academyStatic = false,
							 bool multiplayer = false ) {
	char model[ 512 ];
	char normalized[ 512 ];
	bool found;
	if ( ( !preset && !RunnerText( entities, index, "model", model, sizeof( model ) ) ) ||
		 !archiveView_t::Normalize( preset ? preset : model, normalized ) ||
		 idStr::Cmpn( normalized, "models/", 7 ) != 0 || !idStr::CheckExtension( normalized, ".md3" ) ||
		 strlen( normalized ) >= sizeof( runner.placedSource ) ||
		 ( !academyStatic && !entities.Find( index, "origin" ) ) ||
		 !ReadPlacedTransform( entities, index, runner, academyStatic, multiplayer ) ) {
		return false;
	}
	runner.placedSolid = !scenery && ( flags & 1 ) != 0;
	for ( int end = 0; runner.placedSolid && end < 2; ++end ) {
		float *bounds = runner.placedBounds[ end ];
		if ( !entities.Vector( index, end == 0 ? "mins" : "maxs", bounds, found ) ) {
			return false;
		}
		if ( !found || ( bounds[ 0 ] == 0 && bounds[ 1 ] == 0 && bounds[ 2 ] == 0 ) ) {
			const float fallback = end == 0 ? -16.0f : 16.0f;
			bounds[ 0 ]			 = fallback;
			bounds[ 1 ]			 = fallback;
			bounds[ 2 ]			 = fallback;
		}
	}
	for ( int axis = 0; axis < 3; ++axis ) {
		if ( !( runner.placedScale[ axis ] > 0 && runner.placedScale[ axis ] <= 1024 ) ||
			 idMath::Fabs( runner.placedAngles[ axis ] ) > 36000 ||
			 ( runner.placedSolid &&
			   ( runner.placedBounds[ 0 ][ axis ] >= runner.placedBounds[ 1 ][ axis ] ||
				 runner.placedBounds[ 0 ][ axis ] < -8192 || runner.placedBounds[ 1 ][ axis ] > 8192 ) ) ) {
			return false;
		}
	}
	idStr::Copynz( runner.placedSource, normalized, sizeof( runner.placedSource ) );
	runner.placedScenery = scenery;
	return true;
}

static bool ReadThrownModel( const entityView_t &entities, int i, bool academy, mapScriptRunner_t &runner ) {
	// SP_misc_model_breakable replaces target4 with throwtarget only for gravity models.
	bool  found;
	float flags = 0;
	if ( !entities.Scalar( i, "gravity", runner.throwGravity, found ) ||
		 ( academy && !RunnerText( entities, i, runner.throwGravity ? "throwtarget" : "target4", runner.throwTarget,
								   sizeof( runner.throwTarget ) ) ) ||
		 !entities.Scalar( i, "spawnflags", flags, found ) || flags < 0 || flags > 65535 || flags != int( flags ) ||
		 !entities.Scalar( i, "mass", runner.throwMass, found ) ||
		 !entities.Scalar( i, "health", runner.throwHealth, found ) || idMath::Fabs( runner.throwHealth ) > 1000000 ||
		 !RunnerText( entities, i, "target", runner.relayTarget, sizeof( runner.relayTarget ) ) ||
		 !RunnerText( entities, i, "target3", runner.actorRemoveTarget, sizeof( runner.actorRemoveTarget ) ) ||
		 !RunnerText( entities, i, "usescript", runner.sourceScript, sizeof( runner.sourceScript ) ) ) {
		return false;
	}
	if ( !runner.throwTarget[ 0 ] && !runner.throwGravity ) {
		return true;
	}
	runner.throwFlags = int( flags );
	// Even a nonblocking thrown model needs its authored bounds for flight.
	if ( !ReadPlacedModel( entities, i, false, 1, runner ) ) {
		common->Warning( "jkxQ3Convert: unsupported thrown model on entity %d", i );
		return false;
	}
	runner.placedScenery  = true;
	const float oldBottom = runner.placedBounds[ 0 ][ 2 ];
	for ( int axis = 0; axis < 3; ++axis ) {
		runner.placedBounds[ 0 ][ axis ] *= runner.placedScale[ axis ];
		runner.placedBounds[ 1 ][ axis ] *= runner.placedScale[ axis ];
	}
	runner.origin[ 2 ] += oldBottom - runner.placedBounds[ 0 ][ 2 ];
	return true;
}

static bool PrepareRack( const entityView_t &entities, int index, bool gun, int flags, mapScriptRunner_t &runner ) {
	const int	skillMask = 256 | 512 | 1024;
	const int	supported = skillMask | ( gun ? 7 : 127 );
	const char *model = gun ? "models/map_objects/kejim/weaponsrack.md3" : "models/map_objects/kejim/weaponsrung.md3";
	if ( ( flags & ~supported ) != 0 || !SimplePlacedModel( entities, index, outputNamespace.academy ) ||
		 !ReadPlacedModel( entities, index, false, 1, runner, model, outputNamespace.academy ) ) {
		return false;
	}
	runner.rackKind		  = gun ? MAP_RACK_GUN : MAP_RACK_AMMO;
	runner.rackFlags	  = flags;
	runner.excludedSkills = ( flags & skillMask ) >> 8;
	const idAngles angles( runner.placedAngles[ 0 ], runner.placedAngles[ 1 ], runner.placedAngles[ 2 ] );
	const idMat3   axis = angles.ToMat3( );
	memcpy( runner.placedAxis, axis.ToFloatPtr( ), sizeof( runner.placedAxis ) );
	runner.placedScenery = outputNamespace.academy;
	return true;
}

static bool IsConsoleDigit( const char *target ) {
	return strlen( target ) == 8 && strchr( "rgb", target[ 0 ] ) != NULL && target[ 1 ] >= '1' && target[ 1 ] <= '3' &&
		   strcmp( target + 2, "_panel" ) == 0;
}

static bool IsConsoleSymbolOverlay( const char *target ) {
	const char *const colors[] = { "red", "green", "blue" };
	for ( const char *color : colors ) {
		const int length = strlen( color );
		if ( idStr::Cmpn( target, color, length ) == 0 ) {
			const char *suffix = target + length;
			return strcmp( suffix, "_codeset1" ) == 0 || strcmp( suffix, "_codeset2" ) == 0 ||
				   strcmp( suffix, "_codeset3" ) == 0;
		}
	}
	return false;
}

static bool ValidateBaseExaminerBindings( const campaignRunners_t &runners, uint64_t &work ) {
	int callbackCount		 = 0;
	int triggerCount		 = 0;
	int doorCount			 = 0;
	int doorBrushCount		 = 0;
	int hiddenDoorBrushCount = 0;
	int floorCount[ 4 ]		 = { };
	int examinerCount[ 4 ]	 = { };
	int tagCount[ 4 ]		 = { };
	for ( int i = 0; i < runners.entries.Num( ); ++i ) {
		if ( work == 0 ) {
			return false;
		}
		--work;
		const mapScriptRunner_t &entry = runners.entries[ i ];
		if ( strcmp( entry.targetName, "bed_raiser" ) == 0 &&
			 strcmp( entry.sourceScript, "scripts/kejim_base/bed_raise.ibi" ) == 0 ) {
			++callbackCount;
		}
		if ( entry.triggerModel > 0 && entry.triggerUse && entry.triggerFacing &&
			 strcmp( entry.relayTarget, "bed_raiser" ) == 0 ) {
			++triggerCount;
		}
		if ( strcmp( entry.targetName, "bed_door" ) == 0 && entry.usableModel > 0 ) {
			if ( entry.slidingDoor && entry.doorToggle ) {
				++doorCount;
			} else if ( entry.worldBrush && !entry.staticBrush ) {
				++doorBrushCount;
				hiddenDoorBrushCount += int( entry.inactive );
			}
		}
		for ( int bed = 0; bed < 4; ++bed ) {
			char alias[ 16 ];
			if ( entry.scriptedMover && entry.usableModel > 0 ) {
				idStr::snPrintf( alias, sizeof( alias ), "bed%d", bed + 1 );
				floorCount[ bed ] += int( strcmp( entry.scriptTargetName, alias ) == 0 );
				idStr::snPrintf( alias, sizeof( alias ), "bed%d_model", bed + 1 );
				examinerCount[ bed ] +=
					int( strcmp( entry.scriptTargetName, alias ) == 0 && entry.placedSource[ 0 ] != '\0' );
			}
			if ( entry.referenceTag ) {
				idStr::snPrintf( alias, sizeof( alias ), "bed%d_ref", bed + 1 );
				tagCount[ bed ] += int( strcmp( entry.targetName, alias ) == 0 );
			}
		}
	}
	for ( int bed = 0; bed < 4; ++bed ) {
		if ( floorCount[ bed ] != 1 || examinerCount[ bed ] != 1 || tagCount[ bed ] != 1 ) {
			common->Warning( "jkxQ3Convert: Base examiner station %d has an incomplete mover or ref-tag binding",
							 bed + 1 );
			return false;
		}
	}
	if ( callbackCount != 1 || triggerCount != 1 || doorCount != 4 || doorBrushCount != 2 ||
		 hiddenDoorBrushCount != 1 ) {
		common->Warning( "jkxQ3Convert: Base examiner sequence has an incomplete trigger, runner or door binding" );
		return false;
	}
	return true;
}

static bool ReadReferenceTag( const entityView_t &entities, int index, mapScriptRunner_t &runner, uint64_t &work ) {
	runner.referenceTag = true;
	if ( !RunnerText( entities, index, "ownername", runner.tagOwner, sizeof( runner.tagOwner ) ) ) {
		return false;
	}
	bool found;
	char focus[ 128 ];
	if ( !RunnerText( entities, index, "target", focus, sizeof( focus ) ) ) {
		return false;
	}
	for ( int i = 0; focus[ 0 ] != '\0' && i < entities.Count( ); ++i ) {
		const uint64_t charge = uint64_t( entities.Entity( i )->pairCount ) + 1;
		if ( charge > work ) {
			return false;
		}
		work -= charge;
		const entityString_t *name = entities.Find( i, "targetname" );
		if ( name == NULL || !entities.Equal( *name, focus ) ) {
			continue;
		}
		float position[ 3 ];
		if ( entities.Vector( i, "origin", position, found ) && found ) {
			const idVec3 direction( position[ 0 ] - runner.origin[ 0 ], position[ 1 ] - runner.origin[ 1 ],
									position[ 2 ] - runner.origin[ 2 ] );
			if ( direction.LengthSqr( ) > 0.0f ) {
				const idMat3 axis = direction.ToAngles( ).ToMat3( );
				memcpy( runner.cameraAxis, axis.ToFloatPtr( ), sizeof( runner.cameraAxis ) );
				runner.cameraTag = true;
			}
		}
		break;
	}
	if ( !runner.cameraTag ) {
		float angles[ 3 ];
		if ( !entities.Vector( index, "angles", angles, found ) ) {
			return false;
		}
		if ( !found ) {
			angles[ 0 ] = 0;
			angles[ 2 ] = 0;
			if ( !entities.Scalar( index, "angle", angles[ 1 ], found ) ) {
				return false;
			}
		}
		if ( found ) {
			const idMat3 axis = idAngles( angles[ 0 ], angles[ 1 ], angles[ 2 ] ).ToMat3( );
			memcpy( runner.cameraAxis, axis.ToFloatPtr( ), sizeof( runner.cameraAxis ) );
			runner.cameraTag = true;
		}
	}
	return true;
}

// Keep pure scenery on the static geometry path. A named or interactive
// brush needs a receiver even when it has no movement script.
static bool InteractiveStatic( const entityView_t &entities, int i ) {
	const entityString_t *type = entities.Find( i, "classname" );
	return type && entities.Equal( *type, "func_static" ) &&
		   ( entities.Find( i, "targetname" ) || entities.Find( i, "script_targetname" ) ||
			 entities.Find( i, "usescript" ) || entities.Find( i, "target" ) || entities.Find( i, "spawnflags" ) );
}

static bool ReadWall( float flags, mapScriptRunner_t &runner ) {
	if ( flags < 0 || flags > 65535 || flags != int( flags ) ) {
		return false;
	}
	// Capture the original collision mask at spawn before START_OFF hides
	// the mover. INACTIVE is a separate restriction on activation.
	runner.wallBrush	  = true;
	runner.worldBrush	  = true;
	runner.brushFlags	  = int( flags );
	runner.inactive		  = false;
	runner.playerUseBrush = ( runner.brushFlags & 64 ) != 0;
	return true;
}

static bool ReadBrushUse( const entityView_t &entities, int i, bool isStatic, float flags, mapScriptRunner_t &runner ) {
	float health = 0;
	float frame	 = 0;
	bool  found;
	if ( flags < 0 || flags > 65535 || flags != int( flags ) || !entities.Scalar( i, "health", health, found ) ||
		 health < 0 || health > 1000000 || health != int( health ) || !entities.Scalar( i, "endframe", frame, found ) ||
		 frame < 0 || frame > 65535 || frame != int( frame ) || !entities.Scalar( i, "wait", runner.wait, found ) ||
		 runner.wait < -1 || runner.wait > 3600 || !entities.Scalar( i, "delay", runner.delay, found ) ||
		 runner.delay < 0 || runner.delay > 3600 ||
		 !RunnerText( entities, i, "target", runner.relayTarget, sizeof( runner.relayTarget ) ) ||
		 !RunnerText( entities, i, "target2", runner.brushTarget2, sizeof( runner.brushTarget2 ) ) ||
		 !RunnerText( entities, i, "paintarget", runner.painTarget, sizeof( runner.painTarget ) ) ) {
		return false;
	}
	runner.worldBrush	  = true;
	runner.staticBrush	  = isStatic;
	runner.brushFlags	  = int( flags );
	runner.brushHealth	  = int( health );
	runner.shaderEndFrame = int( frame );
	runner.shaderFrames	  = frame > 0;
	runner.inactive		  = !isStatic && ( runner.brushFlags & 1 );
	return true;
}

static bool ReadMapMine( const entityView_t &entities, int i, mapScriptRunner_t &runner ) {
	bool  found = false;
	float flags = 0;
	if ( !entities.Vector( i, "origin", runner.origin, found ) || !found ||
		 !entities.Scalar( i, "spawnflags", flags, found ) || flags < 0 || flags > 65535 ||
		 !entities.Scalar( i, "delay", runner.delay, found ) ||
		 !RunnerText( entities, i, "targetname", runner.targetName, sizeof( runner.targetName ) ) ||
		 !RunnerText( entities, i, "target", runner.relayTarget, sizeof( runner.relayTarget ) ) ||
		 !entities.Vector( i, "angles", runner.placedAngles, found ) ) {
		return false;
	}
	if ( !found && !entities.Scalar( i, "angle", runner.placedAngles[ 1 ], found ) ) {
		return false;
	}
	runner.actorYaw		   = runner.placedAngles[ 1 ];
	runner.sourceEntity	   = i;
	runner.tripMine		   = true;
	runner.tripMineFlags   = int( flags );
	runner.tripMineStartOn = !runner.targetName[ 0 ] || ( int( flags ) & 1 );
	return true;
}

static bool ReadCampaignSecret( const entityView_t &entities, int i, campaignSoundContext_t &sounds,
								mapScriptRunner_t &secret ) {
	bool  found;
	float total = 0;
	float flags = 0;
	// SP_target_secret updates the mission total only for nonzero counts.
	// Several Academy targets reach use without a count key.
	if ( !entities.Vector( i, "origin", secret.origin, found ) || !entities.Scalar( i, "count", total, found ) ||
		 total < 0 || total >= 2147483648.0f || total != int( total ) ||
		 !entities.Scalar( i, "spawnflags", flags, found ) || flags < 0 || flags >= 2147483648.0f ||
		 flags != int( flags ) ||
		 !RunnerText( entities, i, "targetname", secret.targetName, sizeof( secret.targetName ) ) ||
		 !CollectCampaignSound( "sound/interface/secret_area", 0, ICARUS_SOUND_ATTENUATED, secret.triggerSound,
								&sounds ) ) {
		return false;
	}
	secret.sourceEntity	  = i;
	secret.count		  = int( total );
	secret.excludedSkills = ( int( flags ) >> 8 ) & 7;
	secret.secret		  = true;
	return true;
}

static bool ReadCampaignTank( const entityView_t &entities, int i, campaignSoundContext_t &sounds,
							  mapScriptRunner_t &tank, bool bomb ) {
	bool found = false;
	if ( !entities.Vector( i, "origin", tank.origin, found ) || !found ||
		 !entities.Scalar( i, "angle", tank.actorYaw, found ) ||
		 !RunnerText( entities, i, "targetname", tank.targetName, sizeof( tank.targetName ) ) ||
		 !RunnerText( entities, i, "target", tank.relayTarget, sizeof( tank.relayTarget ) ) ) {
		return false;
	}
	tank.sourceEntity  = i;
	tank.placedScenery = outputNamespace.academy;
	for ( int axis = 0; axis < 3; ++axis ) {
		tank.placedScale[ axis ] = 1;
	}
	if ( bomb ) {
		float visible = 0;
		if ( !entities.Scalar( i, "forcevisible", visible, found ) ||
			 !CollectCampaignAudio( sounds, "sound/interface/ammocon_run.wav", ICARUS_SOUND_ATTENUATED, false,
									tank.bombRunSound, true ) ||
			 !CollectCampaignSound( "sound/weapons/overchargeend.wav", 0, ICARUS_SOUND_ATTENUATED, tank.breakableSound,
									&sounds ) ) {
			return false;
		}
		tank.plantedBomb  = true;
		tank.forceVisible = visible != 0;
		tank.modelFrames  = 1;
		idStr::Copynz( tank.placedSource, "models/map_objects/factory/bomb_new_deact.md3",
					   sizeof( tank.placedSource ) );
		return true;
	}
	float health = 20;
	float radius = 48;
	float damage = 32;
	if ( ( entities.Find( i, "health" ) && !entities.Scalar( i, "health", health, found ) ) ||
		 ( entities.Find( i, "splashRadius" ) && !entities.Scalar( i, "splashRadius", radius, found ) ) ||
		 ( entities.Find( i, "splashDamage" ) && !entities.Scalar( i, "splashDamage", damage, found ) ) || health < 0 ||
		 health > 1000000 || radius < 0 || radius > 1000000 || damage < 0 || damage > 1000000 ||
		 !CollectCampaignSound( "sound/weapons/explosions/cargoexplode.wav", 0, ICARUS_SOUND_DEFAULT,
								tank.breakableSound, &sounds ) ) {
		return false;
	}
	tank.gasTank		 = true;
	tank.breakable		 = true;
	tank.breakableHealth = int( health );
	tank.gasRadius		 = int( radius );
	tank.gasDamage		 = int( damage );
	idStr::Copynz( tank.placedSource, "models/map_objects/imp_mine/tank.md3", sizeof( tank.placedSource ) );
	return true;
}

static bool ReadGlass( const bspView_t &bsp, const entityView_t &entities, int i, mapScriptRunner_t &runner,
					   campaignSoundContext_t &sounds ) {
	char	   name[ 32 ];
	bspModel_t model;
	float	   health = 0;
	bool	   found;
	if ( !RunnerText( entities, i, "model", name, sizeof( name ) ) || name[ 0 ] != '*' ||
		 !ModelIndex( name + 1, bsp.RecordCount( LUMP_MODELS ), runner.usableModel ) || runner.usableModel <= 0 ||
		 !bsp.ReadModel( runner.usableModel, model ) || model.brushCount < 1 || model.surfaceCount <= 0 ||
		 model.firstSurface < 0 || model.firstSurface > bsp.RecordCount( LUMP_SURFACES ) - model.surfaceCount ||
		 !RunnerText( entities, i, "target", runner.relayTarget, sizeof( runner.relayTarget ) ) ||
		 !entities.Scalar( i, "health", health, found ) || health < 0 || health > 1000000 || health != int( health ) ) {
		common->Warning( "jkxQ3Convert: invalid glass pane %d", i );
		return false;
	}
	if ( !CollectCampaignSound( "sound/effects/glassbreak1.wav", 0, ICARUS_SOUND_ATTENUATED, runner.breakableSound,
								&sounds ) ) {
		common->Warning( "jkxQ3Convert: missing glass break sound on %d", i );
	}
	// The same inline model can include colored displays and solid trim.
	runner.externalBrushClip = true;
	runner.breakable		 = true;
	runner.breakableGlass	 = true;
	runner.breakableHealth	 = int( health );
	return true;
}

static bool ReadCombatPoint( const entityView_t &entities, int index, int &count, bool academy,
							 campaignRunners_t &campaign ) {
	mapScriptRunner_t marker = { };
	bool			  found;
	float			  flags = 0.0f;
	// Academy SP_point_combat stores up to 512 points with role flags.
	// The existing Outcast import only admits its qualified DUCK cases.
	const int limit = academy ? 512 : COMBAT_POINT_LIMIT;
	if ( ++count > limit || !entities.Vector( index, "origin", marker.origin, found ) || !found ||
		 !entities.Scalar( index, "spawnflags", flags, found ) || !( flags >= 0.0f && flags < 2147483648.0f ) ||
		 flags != int( flags ) || ( !academy && flags > 1.0f ) ) {
		common->Warning( "jkxQ3Convert: invalid or excessive %s combat point %d", academy ? "JK3" : "JK2", index );
		return false;
	}
	for ( int axis = 0; axis < 3; ++axis ) {
		if ( !( marker.origin[ axis ] >= -1000000.0f && marker.origin[ axis ] <= 1000000.0f ) ) {
			common->Warning( "jkxQ3Convert: invalid %s combat point %d origin", academy ? "JK3" : "JK2", index );
			return false;
		}
	}
	marker.combatPoint		= true;
	marker.combatPointFlags = int( flags );
	marker.sourceEntity		= index;
	campaign.entries.Append( marker );
	return true;
}

static bool LinkWorldSpawnScript( const entityView_t &entities, assetSet_t &assets, uint64_t &work, const char *scene,
								  campaignRunners_t &campaign, bool arenaUse = false );

static bool ArenaBrushInt( const entityView_t &entities, int i, const char *key, int &value );

static bool BindMaglock( const entityView_t &entities, mapScriptRunner_t &lock, assetSet_t &assets, const char *stem,
						 campaignRunners_t &campaign, bool multiplayer, uint64_t &work ) {
	lock.maglock = true;
	for ( int axis = 0; axis < 3; ++axis ) {
		lock.placedScale[ axis ] = 1;
	}
	idStr::Copynz( lock.placedSource, "models/map_objects/imp_detention/door_lock.md3", sizeof( lock.placedSource ) );
	// codemp's maglock_die stops after unlocking and firing targets. Its
	// WP_Explode call was disabled even though the spawn code indexes the FX.
	if ( multiplayer ) {
		return true;
	}
	if ( !ArenaBrushInt( entities, lock.sourceEntity, "splashDamage", lock.breakableSplashDamage ) ||
		 !ArenaBrushInt( entities, lock.sourceEntity, "splashRadius", lock.breakableSplashRadius ) ) {
		return false;
	}
	// WP_Explode emits the authored effect. The Boom sound is a stage of
	// that graph, not an unconditional second sound on the lock itself.
	assetReference_t source;
	if ( !assets.Find( "effects/maglock/explosion.efx", source ) ) {
		common->Warning( "jkxQ3Convert: missing maglock explosion graph on entity %d", lock.sourceEntity );
		return true;
	}
	idList<byte> bytes;
	if ( !assets.Read( source, bytes, 64u * 1024u ) ||
		 assets.Diagnostic( ).references + uint64_t( bytes.Num( ) ) > work ) {
		return false;
	}
	work -= assets.Diagnostic( ).references + uint64_t( bytes.Num( ) );
	char hash[ 65 ];
	HashSourceBytes( bytes, hash );
	if ( idStr::Cmp( hash, "b0f5c861aaf4a8860a740ef4ee67cc7056994089a6047b08942c5d9c6efa268f" ) ) {
		common->Warning( "jkxQ3Convert: unsupported maglock explosion graph on entity %d", lock.sourceEntity );
		return true;
	}
	lock.maglockEffect = true;
	const char *sample = "sound/weapons/explosions/cargoexplode.wav";
	if ( !ResolveIcarusSound( assets, sample, source ) ) {
		common->Warning( "jkxQ3Convert: missing maglock sound '%s'", sample );
		return true;
	}
	campaignSoundContext_t sounds = { assets, stem, campaign.sounds };
	return CollectCampaignSound( sample, 0, ICARUS_SOUND_DEFAULT, lock.breakableSound, &sounds );
}

static void ReadCampaignLocation( const bspView_t &bsp, const entityView_t &entities, int index,
								  campaignRunners_t &campaign ) {
	mapScriptRunner_t marker = { };
	marker.sourceEntity		 = index;
	bool	   found;
	char	   modelName[ 32 ];
	bspModel_t model;
	if ( !RunnerText( entities, index, "message", marker.locationName, sizeof( marker.locationName ) ) ||
		 !marker.locationName[ 0 ] || !entities.Vector( index, "origin", marker.origin, found ) ||
		 !RunnerText( entities, index, "model", modelName, sizeof( modelName ) ) || modelName[ 0 ] != '*' ||
		 !ModelIndex( modelName + 1, bsp.RecordCount( LUMP_MODELS ), marker.locationModel ) ||
		 marker.locationModel == 0 || !bsp.ReadModel( marker.locationModel, model ) || model.brushCount < 1 ) {
		common->Warning( "jkxQ3Convert: deferred location %d (requires a name and a brush model)", index );
		return;
	}
	campaign.entries.Append( marker );
}

static bool LinkCampaignRunner( campaignRunContext_t &context, campaignRunners_t &campaign, const char *scene,
								const mapScriptRunner_t &runner, const char *role );

static bool OutcastCreatureMedia( const char *role, bool required );

static bool ReadCreatureFields( const entityView_t &entities, int index, mapScriptRunner_t &runner ) {
	bool  found	 = false;
	float health = 0;
	float count	 = 0;
	if ( !entities.Scalar( index, "health", health, found ) || !( health >= 0 && health <= 1000000 ) ||
		 health != int( health ) || !entities.Scalar( index, "count", count, found ) ||
		 !( count >= -1 && count <= 65536 ) || count != int( count ) ||
		 !entities.Scalar( index, "turfrange", runner.actorRadius, found ) ||
		 !RunnerText( entities, index, "parm1", runner.actorNavParameter, sizeof( runner.actorNavParameter ) ) ) {
		return false;
	}
	runner.actorCount  = int( count );
	runner.actorHealth = int( health );
	return true;
}

static idStr StaticModelPath( const char *member, const idVec3 &scale );

// The standalone definitions and shelves have different item rules but use
// the same unscaled retail geometry.
struct staticItem_t {
	const char *member;

	idStr Path( ) const {
		return StaticModelPath( member, idVec3( 1, 1, 1 ) );
	}

	bool Export( const char *base, idList<idStr> &owned ) const;
};

static const staticItem_t stationModels[] = { { "models/items/a_shield_converter.md3" },
											  { "models/items/a_pwr_converter.md3" } };
static const staticItem_t batteryModel	  = { "models/items/battery.md3" };
static const staticItem_t energyModel	  = { "models/items/energy_cell.md3" };
static const staticItem_t keyModel		  = { "models/items/key.md3" };

// The fixed beam can refer to an installed PK3 image or its standalone
// export. Check the stage the renderer will read before emitting the runner.
static bool FixedBeamReady( const char *path ) {
	idFileLocal file( fileSystem->OpenFileRead( path ) );
	if ( !static_cast<idFile *>( file ) || file->Length( ) <= 0 || file->Length( ) > 4096 ) {
		return false;
	}
	char	  text[ 4097 ];
	const int length = file->Length( );
	if ( file->Read( text, length ) != length ) {
		return false;
	}
	text[ length ] = 0;
	idLexer lexer( LEXFL_ALLOWPATHNAMES | LEXFL_NOFATALERRORS );
	idToken image;
	if ( !lexer.LoadMemory( text, length, path ) || !lexer.SkipUntilString( "map" ) || !lexer.ReadToken( &image ) ||
		 idStr::Icmpn( image, "textures/", 9 ) ) {
		return false;
	}
	idFileLocal input( fileSystem->OpenFileRead( image ) );
	return static_cast<idFile *>( input ) && input->Length( ) > 0;
}

// A misspelled selector must never broaden the set of affected entities.
static bool SceneFieldList( const mapRule_t &rule, const idDict &dict, const char *allowed ) {
	for ( int i = 0; i < dict.GetNumKeyVals( ); ++i ) {
		const idKeyValue *entry = dict.GetKeyVal( i );
		const idStr		 &name	= entry->GetKey( );
		const idStr		 &value = entry->GetValue( );
		const idStr		  key	= " " + name + " ";
		if ( name.Find( ' ' ) >= 0 || idStr::FindText( allowed, key, false ) < 0 || value.IsEmpty( ) ||
			 value.Find( ".." ) >= 0 || value[ 0 ] == '/' || strpbrk( value, "\\\"\r\n\t:" ) ) {
			return rule.Error( va( "invalid %s field '%s'", rule.kind.c_str( ), name.c_str( ) ) );
		}
		if ( idStr::FindText( " index flags mask length pairs captionBase fixture students jediVariants instructions ",
							  key, false ) >= 0 &&
			 ( value.Length( ) > 8 || strspn( value, "0123456789" ) != size_t( value.Length( ) ) ) ) {
			return rule.Error( va( "invalid number for %s", name.c_str( ) ) );
		}
		if ( idStr::FindText(
				 " externalSpawn link allowPlayer duel weatherEquipment sounds shared scepter supplemental required "
				 "absent vegetation waypoints sightGrid standaloneRunners fitLighting scriptOutput customCharacter "
				 "castAAS playerAAS events navWait aim tripMine ",
				 key, false ) >= 0 &&
			 value != "0" && value != "1" ) {
			return rule.Error( va( "expected 0 or 1 for %s", name.c_str( ) ) );
		}
		if ( idStr::FindText( " bsp sha256 playerBsp ", key, false ) >= 0 &&
			 ( value.Length( ) != 64 || strspn( value, "0123456789abcdef" ) != 64 ) ) {
			return rule.Error( va( "invalid SHA-256 for %s", name.c_str( ) ) );
		}
		if ( idStr::FindText( " scripts reason asset script movies studentRaces ", key, false ) < 0 &&
			 strspn( value, "0123456789abcdefghijklmnopqrstuvwxyzABCDEFGHIJKLMNOPQRSTUVWXYZ_" ) !=
				 size_t( value.Length( ) ) ) {
			return rule.Error( va( "invalid identifier for %s", name.c_str( ) ) );
		}
	}
	return true;
}

static bool ValidateSceneBinding( const mapRule_t &rule ) {
	struct binding_t {
		const char *kind;
		const char *selectors;
		const char *settings;
	};

	static const binding_t formats[] = {
		{ "scene", " name ",
		  " externalSpawn link captionBase allowPlayer playerBsp player duel weatherEquipment movies voicePrefix "
		  "vegetation waypoints sightGrid standaloneRunners fitLighting scriptOutput " },
		{ "cast", " classname flags mask index ", " def refreshFrom " },
		{ "score", " name ", " bank inherit " },
		{ "bindScript", " classname flags mask index ", " def pairs asset sounds spawnscript angerscript " },
		{ "source", " classname index profile ", NULL },
		{ "receiver", " alias index ", " script sha256 length required absent " },
		{ "model", " role ", " source scepter shared customCharacter attachment scepterEntity " },
		{ "skin", " npc ", " mesh " },
		{ "animation", " group ",
		  " scripts source prefix bank rolePrefix gait castAAS playerAAS students jediVariants studentPrefix "
		  "studentRaces events companionClip companionAsset " },
		{ "callback", " group script ", " stem navWait aim instructions tripMine " },
		{ "clip", " actor animation ", " stem " },
		{ "lighting", " bsp ", " supplemental " },
		{ "removeLight", " target bsp index ", " fixture reason " },
	};
	for ( const binding_t &format : formats ) {
		if ( rule.kind != format.kind ) {
			continue;
		}
		if ( rule.kind != "cast" && rule.kind != "bindScript" &&
			 ( rule.require.GetNumKeyVals( ) || rule.expect != 1 ) ) {
			return rule.Error( "only actor bindings accept source property guards or multiple matches" );
		}
		if ( !SceneFieldList( rule, rule.match, format.selectors ) ||
			 ( format.settings && !SceneFieldList( rule, rule.set, format.settings ) ) ) {
			return false;
		}
		if ( rule.kind == "receiver" ) {
			if ( !rule.match.FindKey( "alias" ) ||
				 ( !rule.set.GetBool( "absent" ) && !rule.match.FindKey( "index" ) ) ||
				 ( !rule.set.GetBool( "absent" ) && !rule.set.GetBool( "required" ) &&
				   !rule.set.FindKey( "script" ) ) ) {
				return rule.Error( "receiver requires an alias and a source identity or an explicit absence check" );
			}
		}
		return true;
	}
	return rule.Error( "unknown binding" );
}

// Resolve actors against the source before emitting runners. A changed class or
// flag must not silently transfer cinematic ownership to another actor.
static bool BindSceneActors( const mapRules_t &rules, const entityView_t &entities, const char *kind,
							 idList<const mapRule_t *> &bindings ) {
	bindings.SetNum( entities.Count( ) );
	for ( int i = 0; i < bindings.Num( ); ++i ) {
		bindings[ i ] = NULL;
	}
	for ( int r = 0; r < rules.entries.Num( ); ++r ) {
		const mapRule_t &rule = rules.entries[ r ];
		if ( rule.kind != kind ) {
			continue;
		}
		const char *type  = rule.match.GetString( "classname" );
		const char *def	  = rule.set.GetString( "def" );
		const int	mask  = rule.match.GetInt( "mask", rule.kind == "cast" ? "32" : "0" );
		const int	flags = rule.match.GetInt( "flags", rule.kind == "cast" ? "32" : "0" );
		const int	index = rule.match.GetInt( "index", "-1" );
		if ( !*type || !*def || !idGameDirPolicy::IsPortableSegment( def ) || mask < 0 || mask > 65535 ||
			 ( flags & mask ) != flags || ( rule.kind == "cast" && !( flags & 32 ) ) ) {
			return rule.Error( "invalid actor class, spawnflags or definition" );
		}
		int count = 0;
		for ( int i = 1; i < entities.Count( ); ++i ) {
			const entityString_t *source = entities.Find( i, "classname" );
			if ( ( index >= 0 && index != i ) || source == NULL || !entities.Equal( *source, type ) ) {
				continue;
			}
			float bits	= 0;
			bool  found = false;
			if ( !entities.Scalar( i, "spawnflags", bits, found ) || bits < 0 || bits > 65535 ||
				 bits != float( int( bits ) ) ) {
				return rule.Error( va( "invalid spawnflags on entity %d", i ) );
			}
			if ( ( int( bits ) & mask ) != flags ) {
				continue;
			}
			for ( int k = 0; k < rule.require.GetNumKeyVals( ); ++k ) {
				const idKeyValue	 *test	= rule.require.GetKeyVal( k );
				const entityString_t *field = entities.Find( i, test->GetKey( ) );
				if ( !field || !entities.Equal( *field, test->GetValue( ) ) ) {
					return rule.Error(
						va( "entity %d expected %s=%s", i, test->GetKey( ).c_str( ), test->GetValue( ).c_str( ) ) );
				}
			}
			if ( bindings[ i ] && !rule.replace ) {
				return rule.Error( va( "conflicting actor binding on entity %d", i ) );
			}
			bindings[ i ] = &rule;
			++count;
		}
		if ( count != rule.expect && !( !count && rule.optional ) ) {
			return rule.Error( va( "expected %d actors of class %s, found %d", rule.expect, type, count ) );
		}
	}
	return true;
}

static bool PrepareCampaignRunners( const bspView_t &bsp, assetSet_t &assets, uint64_t available, uint64_t &work,
									const char *sceneStem, const char *baseExitStem, campaignRunners_t &runners ) {
	entitySettings_t settings;
	settings.limits.memoryLimit		  = size_t( available );
	settings.limits.maximumReferences = work;
	entityView_t entities;
	if ( !entities.Open( bsp, settings ) ) {
		return false;
	}
	work -= entities.Diagnostic( ).references;
	sourceTargetIndex_t sourceTargets( entities );
	if ( !sourceTargets.Build( available, work ) ) {
		return false;
	}
	mapRules_t					   sceneRules;
	idList<const mapRule_t *>	   actorBindings;
	idList<firstWalkwayCallback_t> callbacks;
	idDict						   boundScripts;
	if ( !ReadMapRules( idStr( "jk2/" ) + outputNamespace.RuleStem( sceneStem ), sceneRules ) ||
		 !BindSceneActors( sceneRules, entities, "bindScript", actorBindings ) ) {
		return false;
	}
	campaignProfiles_t profiles;
	if ( !profiles.Read( sceneRules, entities ) ) {
		return false;
	}
	for ( int i = 0; i < sceneRules.entries.Num( ); ++i ) {
		const mapRule_t &rule = sceneRules.entries[ i ];
		if ( rule.kind != "receiver" || !rule.set.FindKey( "script" ) ) {
			continue;
		}
		firstWalkwayCallback_t &callback = callbacks.Alloc( );
		callback.sourceEntity			 = rule.match.GetInt( "index" );
		callback.alias					 = rule.match.GetString( "alias" );
		callback.path					 = rule.set.GetString( "script" );
		callback.length					 = rule.set.GetInt( "length" );
		callback.sha256					 = rule.set.GetString( "sha256" );
		if ( callback.sourceEntity <= 0 || !*callback.alias || callback.length <= 0 ||
			 strlen( callback.sha256 ) != 64 ||
			 FirstWalkwayCallback( callbacks, callback.sourceEntity ) != &callback ) {
			return rule.Error( "invalid or repeated script receiver" );
		}
	}
	const bool			  firstWalkwayPost = IsKejimPostExit( entities );
	const entityString_t *baseExitClass	   = entities.Find( 232, "classname" );
	const entityString_t *baseExitAlias	   = entities.Find( 232, "targetname" );
	const entityString_t *baseExitMap	   = entities.Find( 232, "mapname" );
	const bool			  kejimTurretMap =
		firstWalkwayPost || ( baseExitClass != NULL && entities.Equal( *baseExitClass, "target_level_change" ) &&
							  baseExitAlias != NULL && entities.Equal( *baseExitAlias, "endlevel" ) &&
							  baseExitMap != NULL && entities.Equal( *baseExitMap, "artus_mine" ) );
	idList<unsigned char> bytes;
	doorSoundLibrary_t	  doorSounds;
	bool				  checkedDoorSounds = false;
	idFile_Memory		  translated;
	int					  deferred	 = 0;
	int					  candidates = 0;
	int					  relayCount	 = 0;
	int					  triggerCount	 = 0;
	int					  deferredRelays = 0;
	int					  usableCount	 = 0;
	int					  dangerBlockCount		 = 0;
	int					  coolantDoorCount		 = 0;
	int					  podDoorCount			 = 0;
	bool				  boundDangerBlockScript = false;
	int					  mouseSpawnerCount		 = 0;
	int					  fixedBeamCount		 = 0;
	int					  tubeEffectCount				  = 0;
	int					  coolantSteamCount				  = 0;
	int					  hallSteamCount				  = 0;
	int					  beamTrainCount		 = 0;
	int					  movingBeamCount		 = 0;
	int					  janCount		 = 0;
	bool				  boundJanBusy					  = false;
	int					  cinematicActorCount	 = 0;
	int					  shuttleGuardCount		 = 0;
	int					  baseAmbushGuardCount	 = 0;
	int					  crystalGuardCount		 = 0;

	int					  turretRunnerCount			= 0;
	int					  sentryCount				= 0;
	int					  fieldRunnerCount		  = 0;
	int					  podGuardCount			  = 0;
	int					  elevatorGuardCount			  = 0;
	int					  coolantGuardCount				  = 0;
	int					  cutterGuardCount				  = 0;
	int					  baseSecurityCount		 = 0;
	int					  shieldPickupCount				  = 0;
	int					  bactaPickupCount				  = 0;
	int					  securityCount					  = 0;
	const bool haveSecurityBundle = fileSystem->ReadFile( "def/security_cameras.def", NULL ) > 0 &&
									fileSystem->ReadFile( "sound/security_cameras.sndshd", NULL ) > 0 &&
									fileSystem->ReadFile( "models/jk2/security_camera_head.lwo", NULL ) > 0 &&
									fileSystem->ReadFile( "models/jk2/security_camera_base.lwo", NULL ) > 0;
	int					  floorStationCount				  = 0;
	const bool			  haveCargoBundle =
		fileSystem->ReadFile( "def/cargo.def", NULL ) > 0 && fileSystem->ReadFile( "def/rack_items.def", NULL ) > 0 &&
		fileSystem->ReadFile( "def/bacta.def", NULL ) > 0 && fileSystem->ReadFile( "def/shield_pickups.def", NULL ) > 0;
	const bool			  haveFloorStations = fileSystem->ReadFile( "def/floor_stations.def", NULL ) > 0 &&
											  fileSystem->ReadFile( "sound/floor_stations.sndshd", NULL ) > 0 &&
											  fileSystem->ReadFile( stationModels[ 0 ].Path( ), NULL ) > 0 &&
											  fileSystem->ReadFile( stationModels[ 1 ].Path( ), NULL ) > 0;
	const bool			  haveBactaBundle	= fileSystem->ReadFile( "def/bacta.def", NULL ) > 0;
	const bool			  haveShieldBundle	= fileSystem->ReadFile( "def/shield_pickups.def", NULL ) > 0;
	const bool			  haveLooseBattery =
		fileSystem->ReadFile( "def/cargo.def", NULL ) > 0 && fileSystem->ReadFile( batteryModel.Path( ), NULL ) > 0;
	const bool haveLooseBlasterAmmo =
		fileSystem->ReadFile( "def/rack_items.def", NULL ) > 0 && fileSystem->ReadFile( energyModel.Path( ), NULL ) > 0;
	int		   loosePickupCount			   = 0;
	bool				  haveBaseTripMine		 = false;
	bool				  checkedGuardAssets	 = false;
	bool				  haveGuardAssets		 = false;
	int					  cockpitSpeakerCount	 = 0;
	int					  cinematicAudioCount	 = 0;
	bool				  checkedCinematicActors = false;
	bool				  haveCinematicActors	 = false;
	int					  navGoalCount	 = 0;
	int					  combatPointCount				  = 0;
	bool	  probePatrolBound	   = false;
	bool	  warehouseAngerBound = false;
	bool	  generatorAngerBound  = false;
	bool	  upperGuardBound	  = false;

	bool	  postCoreOfficerBound = false;
	bool	  postCoreTrooperBound = false;
	bool	  postAlarmPatrolBound	   = false;
	bool	  postAlarmConsoleBound	   = false;
	bool	  postAlarmGuardAngerBound = false;
	bool	  towerOfficerBound	   = false;
	bool	  towerTrooperBound	   = false;

	bool	  rescueAttackBound	  = false;
	bool	  rescueIgnoreBound	  = false;


	bool	  donorPatrolBound	   = false;
	bool	  donorNearestBound	   = false;
	bool	  donorInspectBound	   = false;
	bool	  donorAttackKyleBound = false;
	bool	  donorAttackJanBound  = false;
	for ( int index = 0; index < entities.Count( ); ++index ) {
		const uint64_t lookup = uint64_t( entities.Entity( index )->pairCount ) * 10 + 1;
		if ( lookup > work ) {
			return false;
		}
		work -= lookup;
		const entityString_t *classname = entities.Find( index, "classname" );
		// WriteWorldTargets owns scripted ships. Keep static displays in the scenery pass.
		if ( FlybyKind( entities, index, false ) != FLYBY_NONE ) {
			continue;
		}
		if ( classname != NULL && entities.Equal( *classname, "point_combat" ) ) {
			if ( !ReadCombatPoint( entities, index, combatPointCount, false, runners ) ) {
				return false;
			}
			continue;
		}
		const jk2ArsenalPickup_t *arsenalPickup = classname != NULL ? JK2ArsenalPickup( entities, *classname ) : NULL;
		if ( arsenalPickup != NULL ) {
			if ( ++candidates > RUNNER_LIMIT ) {
				common->Warning( "jkxQ3Convert: JK2 runner candidate limit %d exceeded at source entity %d",
								 RUNNER_LIMIT, index );
				return false;
			}
			mapScriptRunner_t pickup = { };
			pickup.sourceEntity		 = index;
			pickup.arsenalPickupSlot = arsenalPickup->slot;
			pickup.arsenalAmmoOnly	 = arsenalPickup->ammoOnly;
			float count				 = 0.0f;
			float flags				 = 0.0f;
			bool  found				 = false;
			if ( fileSystem->ReadFile( "def/arsenal_pickups.def", NULL ) <= 0 ||
				 !entities.Vector( index, "origin", pickup.origin, found ) || !found ||
				 !entities.Scalar( index, "angle", pickup.actorYaw, found ) ||
				 !entities.Scalar( index, "count", count, found ) || count < -1000000.0f || count > 1000000.0f ||
				 count != float( int( count ) ) || !entities.Scalar( index, "spawnflags", flags, found ) ||
				 flags < 0.0f || flags > 65535.0f || flags != float( int( flags ) ) ||
				 !RunnerText( entities, index, "targetname", pickup.targetName, sizeof( pickup.targetName ) ) ||
				 !RunnerText( entities, index, "script_targetname", pickup.scriptTargetName,
							  sizeof( pickup.scriptTargetName ) ) ||
				 !RunnerText( entities, index, "target", pickup.relayTarget, sizeof( pickup.relayTarget ) ) ||
				 entities.Find( index, "angles" ) != NULL || entities.Find( index, "spawnscript" ) != NULL ) {
				common->Warning( "jkxQ3Convert: unsupported historical JK2 arsenal pickup %d or missing native bundle",
								 index );
				return false;
			}
			pickup.arsenalPickupCount = int( count );
			pickup.arsenalPickupFlags = int( flags );
			runners.entries.Append( pickup );
			continue;
		}
		const bool battery	   = classname != NULL && entities.Equal( *classname, "item_battery" );
		const bool blasterAmmo = classname != NULL && entities.Equal( *classname, "ammo_blaster" );
		if ( battery || blasterAmmo ) {
			if ( ++candidates > RUNNER_LIMIT ) {
				common->Warning( "jkxQ3Convert: JK2 runner candidate limit %d exceeded at source entity %d",
								 RUNNER_LIMIT, index );
				return false;
			}
			mapScriptRunner_t pickup		 = { };
			const int		  skillFlagShift = 8;
			const int		  skillFlagMask	 = 7 << skillFlagShift;
			const int		  expectedFields = 2 + int( entities.Find( index, "targetname" ) != NULL ) +
											   int( entities.Find( index, "angle" ) != NULL ) +
											   int( entities.Find( index, "count" ) != NULL ) +
											   int( entities.Find( index, "spawnflags" ) != NULL );
			float			  count			 = 0.0f;
			float			  flags			 = 0.0f;
			bool			  found			 = false;
			if ( !( battery ? haveLooseBattery : haveLooseBlasterAmmo ) ||
				 entities.Entity( index )->pairCount != expectedFields ||
				 !entities.Vector( index, "origin", pickup.origin, found ) || !found ||
				 !entities.Scalar( index, "angle", pickup.actorYaw, found ) ||
				 !entities.Scalar( index, "count", count, found ) || count < 0.0f || count > 1000000.0f ||
				 count != float( int( count ) ) || !entities.Scalar( index, "spawnflags", flags, found ) ||
				 flags < 0.0f || flags > 65535.0f || flags != float( int( flags ) ) ||
				 ( int( flags ) & ~skillFlagMask ) != 0 ||
				 !RunnerText( entities, index, "targetname", pickup.targetName, sizeof( pickup.targetName ) ) ) {
				common->Warning( "jkxQ3Convert: deferred JK2 loose %s pickup %d (source fields or missing bundle)",
								 battery ? "battery" : "blaster ammo", index );
				++deferred;
				continue;
			}
			pickup.sourceEntity	  = index;
			pickup.pickupKind	  = battery ? MAP_PICKUP_BATTERY : MAP_PICKUP_BLASTER_AMMO;
			pickup.pickupCount	  = int( count );
			pickup.excludedSkills = int( flags ) >> skillFlagShift;
			runners.entries.Append( pickup );
			++loosePickupCount;
			continue;
		}
		if ( classname != NULL && entities.Equal( *classname, "target_secret" ) ) {
			mapScriptRunner_t	   secret = { };
			campaignSoundContext_t sounds = { assets, sceneStem, runners.sounds };
			if ( ++candidates > RUNNER_LIMIT || !ReadCampaignSecret( entities, index, sounds, secret ) ) {
				common->Warning( "jkxQ3Convert: cannot bind JK2 secret target %d", index );
				return false;
			}
			runners.entries.Append( secret );
			continue;
		}
		if ( classname != NULL && entities.Equal( *classname, "misc_maglock" ) ) {
			mapScriptRunner_t lock	= { };
			bool			  found = false;
			if ( ++candidates > RUNNER_LIMIT || !entities.Vector( index, "origin", lock.origin, found ) || !found ||
				 !entities.Scalar( index, "angle", lock.actorYaw, found ) ||
				 !RunnerText( entities, index, "target", lock.relayTarget, sizeof( lock.relayTarget ) ) ) {
				common->Warning( "jkxQ3Convert: invalid maglock entity %d", index );
				return false;
			}
			lock.sourceEntity = index;
			if ( !RunnerText( entities, index, "targetname", lock.targetName, sizeof( lock.targetName ) ) ||
				 !BindMaglock( entities, lock, assets, sceneStem, runners, false, work ) ) {
				return false;
			}
			runners.entries.Append( lock );
			continue;
		}
		if ( classname != NULL && entities.Equal( *classname, "misc_gas_tank" ) ) {
			mapScriptRunner_t	   tank	  = { };
			campaignSoundContext_t sounds = { assets, sceneStem, runners.sounds };
			if ( ++candidates > RUNNER_LIMIT || !ReadCampaignTank( entities, index, sounds, tank, false ) ) {
				common->Warning( "jkxQ3Convert: cannot bind JK2 gas tank %d", index );
				return false;
			}
			runners.entries.Append( tank );
			continue;
		}
		const bool			  activate	 = classname != NULL && entities.Equal( *classname, "target_activate" );
		const bool			  deactivate = classname != NULL && entities.Equal( *classname, "target_deactivate" );
		const bool			  counter	 = classname != NULL && entities.Equal( *classname, "target_counter" );
		const bool			  checkpoint  = classname != NULL && entities.Equal( *classname, "target_autosave" );
		const bool			  triggerOnce = classname != NULL && entities.Equal( *classname, "trigger_once" );
		const bool trigger = triggerOnce || ( classname != NULL && entities.Equal( *classname, "trigger_multiple" ) );
		const bool			  frameStatic = classname != NULL && entities.Equal( *classname, "func_static" ) &&
											entities.Find( index, "script_targetname" ) != NULL &&
											entities.Find( index, "endframe" ) != NULL &&
											entities.Find( index, "usescript" ) == NULL;
		const bool sourceExplodingCrate = classname != NULL && entities.Equal( *classname, "misc_exploding_crate" );
		const bool bridgeCrate			= index == 83 && sourceExplodingCrate;
		const bool fuelCrate = ( index == 171 || index == 1389 ) && sourceExplodingCrate && IsKejimPostExit( entities );
		const entityString_t *sourceModel = entities.Find( index, "model" );
		const bool generatorModel		  = classname != NULL && entities.Equal( *classname, "misc_model_breakable" ) &&
											sourceModel != NULL &&
											entities.Equal( *sourceModel, "models/map_objects/kejim/generator.md3" );
		const bool breakableGenerator = classname != NULL && entities.Equal( *classname, "misc_model_breakable" ) &&
										sourceModel != NULL &&
										entities.Equal( *sourceModel, "models/map_objects/kejim/generator_big.md3" );
		const bool			  staticUse	 = InteractiveStatic( entities, index );
		const bool usable = ( classname != NULL && entities.Equal( *classname, "func_usable" ) ) || frameStatic;
		const entityString_t *wallTarget = entities.Find( index, "targetname" );
		const bool			  coreField	 = wallTarget != NULL && entities.Equal( *wallTarget, "core_control_shield" );
		const bool generatorField		 = wallTarget != NULL && entities.Equal( *wallTarget, "generator_force_field" );
		const bool exitField			 = wallTarget != NULL && entities.Equal( *wallTarget, "exit_force_field" );
		const bool			  wall					= classname && entities.Equal( *classname, "func_wall" );
		const bool			  forceField	= wall && firstWalkwayPost && ( exitField || coreField || generatorField );
		const bool			  door	  = classname != NULL && entities.Equal( *classname, "func_door" );
		const bool			  breakable = classname != NULL && entities.Equal( *classname, "func_breakable" );
		const int			  doorCrusher = 4;
		const int			  doorToggle  = 8;
		const int			  doorStartOpen = 1;
		const int			  doorLocked  = 16;
		const bool			  worldTarget =
			WorldTargetClass( entities, index, false, false ) != NULL ||
			( classname &&
			  ( entities.Equal( *classname, "shooter_plasma" ) || entities.Equal( *classname, "emplaced_gun" ) ||
				entities.Equal( *classname, "target_push" ) || entities.Equal( *classname, "trigger_hurt" ) ||
				( ( entities.Equal( *classname, "target_speaker" ) || entities.Equal( *classname, "target_laser" ) ||
					entities.Equal( *classname, "light" ) || entities.Equal( *classname, "misc_dlight" ) ||
					entities.Equal( *classname, "target_play_music" ) ) &&
				  entities.Find( index, "usescript" ) ) ) );
		if ( worldTarget && !entities.Find( index, "usescript" ) ) {
			continue;
		}
		const bool			  relay = activate || deactivate || checkpoint || worldTarget;
		const bool smallShield			 = classname != NULL && entities.Equal( *classname, "item_shield_sm_instant" );
		const bool largeShield			 = classname != NULL && entities.Equal( *classname, "item_shield_lrg_instant" );
		const bool			  bacta		 = classname != NULL && entities.Equal( *classname, "item_bacta" );
		const bool			  goggles	 = classname != NULL && entities.Equal( *classname, "item_la_goggles" );
		const bool shieldStation		 = classname != NULL && entities.Equal( *classname, "misc_shield_floor_unit" );
		const bool ammoStation			 = classname != NULL && entities.Equal( *classname, "misc_ammo_floor_unit" );
		const bool floorStation			 = shieldStation || ammoStation;
		const bool			  gravityModel =
			classname && entities.Equal( *classname, "misc_model_breakable" ) && entities.Find( index, "gravity" );
		const bool			  placedScenery = classname != NULL && entities.Equal( *classname, "misc_model_static" );
		const bool			  placedModel = classname != NULL &&
											( placedScenery || entities.Equal( *classname, "misc_model_breakable" ) ) &&
											SimplePlacedModel( entities, index );
		const bool			  cargo	   = classname != NULL && entities.Equal( *classname, "misc_model_cargo_small" );
		const bool			  ammoRack = classname != NULL && entities.Equal( *classname, "misc_model_ammo_rack" );
		const bool			  gunRack  = classname != NULL && entities.Equal( *classname, "misc_model_gun_rack" );
		char				  securityAlias[ 128 ];
		const bool			  securityCamera =
			classname != NULL && entities.Equal( *classname, "misc_camera" ) &&
			RunnerText( entities, index, "targetname", securityAlias, sizeof( securityAlias ) ) &&
			idStr::Icmpn( securityAlias, "sec_cam", 7 ) == 0;
		const entityString_t *pointName = entities.Find( index, "targetname" );
		const bool			  sourceBeam = classname != NULL && entities.Equal( *classname, "fx_target_beam" );
		const bool			  electricalBeam =
			classname != NULL && pointName != NULL && entities.Equal( *classname, "fx_runner" ) &&
			( entities.Equal( *pointName, "generator_electricity" ) || entities.Equal( *pointName, "gen_fx" ) );
		const bool mouseBolt = classname != NULL && pointName != NULL && entities.Equal( *classname, "fx_runner" ) &&
							   entities.Equal( *pointName, "mousebolt" );
		const entityString_t *trailEffectSource = entities.Find( index, "fxFile" );
		const bool			  generatorTrail =
			trailEffectSource != NULL && entities.Equal( *trailEffectSource, "env/exp_fire_trail_lg" );
		const bool walkwayTrail = classname != NULL && pointName != NULL &&
								  entities.Equal( *classname, "fx_explosion_trail" ) && firstWalkwayPost &&
								  ( ( generatorTrail && entities.Equal( *pointName, "fireball" ) ) ||
									( trailEffectSource == NULL && entities.Equal( *pointName, "hall_trail" ) ) );
		const bool			  coreBeam	 = index == 76 && classname != NULL && pointName != NULL &&
										   entities.Equal( *classname, "fx_runner" ) &&
										   entities.Equal( *pointName, "info_beam_one" );
		const bool refTag = classname != NULL && entities.Equal( *classname, "ref_tag" );
		int					  tubeStage	 = 0;
		if ( classname != NULL && entities.Equal( *classname, "fx_runner" ) && pointName != NULL ) {
			for ( int stage = 1; stage <= 3; ++stage ) {
				if ( entities.Equal( *pointName, va( "tube_level%d", stage ) ) ) {
					tubeStage = stage;
					break;
				}
			}
		}
		const walkwayExplosionSource_t *walkwayExplosion = profiles.explosion.Find( index );
		if ( walkwayExplosion != NULL && !IsKejimPostExit( entities ) ) {
			walkwayExplosion = NULL;
		}
		const bool tubeBurst	= classname != NULL && entities.Equal( *classname, "fx_runner" ) && pointName != NULL &&
								  entities.Equal( *pointName, "tubes_explode" );
		const postFuelSmoke_t *fuelSmoke = IsKejimPostExit( entities ) ? profiles.smoke.Find( index ) : NULL;
		const postFuelPulse_t *fuelPulse =
			classname != NULL && pointName != NULL && entities.Equal( *classname, "fx_runner" )
				? profiles.pulse.Find( index )
				: NULL;
		if ( fuelPulse != NULL && !entities.Equal( *pointName, fuelPulse->alias ) ) {
			fuelPulse = NULL;
		}
		const postHallSteam_t *hallSteam =
			classname != NULL && pointName != NULL && entities.Equal( *classname, "fx_runner" )
				? profiles.steam.Find( index )
				: NULL;
		if ( hallSteam != NULL && !entities.Equal( *pointName, hallSteam->alias ) ) {
			hallSteam = NULL;
		}
		const bool coolantSteam = classname != NULL && entities.Equal( *classname, "fx_runner" ) && pointName != NULL &&
								  entities.Equal( *pointName, "coolant" );
		const bool cameraTrackCorner	 = classname != NULL && pointName != NULL &&
										   entities.Equal( *classname, "path_corner" ) &&
										   ( ( index == 1655 && entities.Equal( *pointName, "fyyar_pan_track1" ) ) ||
											 ( index == 1657 && entities.Equal( *pointName, "fyyar_pan_track2" ) ) );
		const bool			  cockpitSpeaker =
			classname != NULL && entities.Equal( *classname, "target_speaker" ) && pointName != NULL &&
			( entities.Equal( *pointName, "cin1_sound1" ) || entities.Equal( *pointName, "cin1_sound2" ) );
		const cinematicAudioSource_t *cinematicAudio = profiles.audio.Find( index );
		if ( cinematicAudio != NULL &&
			 ( classname == NULL || pointName == NULL || !entities.Equal( *classname, cinematicAudio->classname ) ||
			   !entities.Equal( *pointName, cinematicAudio->alias ) ) ) {
			cinematicAudio = NULL;
		}
		const bool			  lookPoint =
			classname != NULL && entities.Equal( *classname, "info_notnull" ) && pointName != NULL &&
			( entities.Equal( *pointName, "jan_focus1" ) || entities.Equal( *pointName, "jan_focus2" ) ||
			  entities.Equal( *pointName, "kyle_focus1" ) || entities.Equal( *pointName, "kyle_focus2" ) );
		const bool crystalPod	 = profiles.crystals.Find( index ) != NULL;
		const bool crystalCutter = index == 146 && classname != NULL && pointName != NULL &&
								   entities.Equal( *classname, "misc_model_breakable" ) &&
								   entities.Equal( *pointName, "crystal_cutter" );
		const bool crystalMover = ( index == 149 || index == 1713 || index == 1714 ) && classname != NULL &&
								  entities.Equal( *classname, "misc_model_breakable" );
		const entityString_t *sourceUse	  = entities.Find( index, "usescript" );
		const bool			  dangerBlock = classname != NULL && entities.Equal( *classname, "func_static" ) &&
											pointName != NULL && entities.Equal( *pointName, "dangerblocks" ) &&
											sourceUse != NULL && entities.Equal( *sourceUse, "kejim_base/block_move" );
		const int  crateOffset = index - 1604;
		const bool cratePart =
			usable && crateOffset >= 0 && crateOffset < 24 && ( crateOffset % 6 == 2 || crateOffset % 6 == 4 );
		const entityString_t *moverAlias = entities.Find( index, "script_targetname" );
		const bool			  examinerMover =
			kejimTurretMap && !firstWalkwayPost && classname != NULL && entities.Equal( *classname, "func_static" ) &&
			moverAlias != NULL &&
			( entities.Equal( *moverAlias, "bed1_model" ) || entities.Equal( *moverAlias, "bed2_model" ) ||
			  entities.Equal( *moverAlias, "bed3_model" ) || entities.Equal( *moverAlias, "bed4_model" ) );
		const bool radarDish	 = firstWalkwayPost && classname != NULL &&
								   entities.Equal( *classname, "misc_model_breakable" ) && moverAlias != NULL &&
								   entities.Equal( *moverAlias, "radar_dish" );
		const bool radarDishClip = firstWalkwayPost && classname != NULL &&
								   entities.Equal( *classname, "func_static" ) && moverAlias != NULL &&
								   entities.Equal( *moverAlias, "radar_dish1" );
		const bool scriptedMover =
			examinerMover ||
			( ( cratePart || ( classname != NULL && entities.Equal( *classname, "func_static" ) ) ) &&
			  moverAlias != NULL && entities.Find( index, "origin" ) != NULL &&
			  entities.Find( index, "model2" ) == NULL && entities.Find( index, "usescript" ) == NULL &&
			  entities.Find( index, "endframe" ) == NULL );
		const int navGoalSize = classname != NULL ? NavGoalSize( entities, *classname ) : 0;
		const mapRule_t *const *guardBinding	= profiles.guards.Find( index );
		const idDict		   *guard			= guardBinding ? &( *guardBinding )->set : NULL;
		const idStr				roleName		= guard ? guard->GetString( "role" ) : "";
		const bool				walkwayKyle		= roleName == "walkwayKyle";
		const bool				cinematic2Actor = roleName == "cinematic2";
		const bool				cinematic3Actor = roleName == "cinematic3";
		const char			   *creature		= classname ? LegacyCreature( entities, *classname ) : NULL;
		const bool			  probeDroid   = classname != NULL && entities.Equal( *classname, "NPC_Droid_Probe" );
		const bool jan		   = classname != NULL && entities.Equal( *classname, "NPC_Jan" );
		const bool			  kyle		  = classname != NULL && entities.Equal( *classname, "NPC_Kyle" );
		const entityString_t *npcTarget	  = ( jan || kyle ) ? entities.Find( index, "NPC_targetname" ) : NULL;
		const bool			  cockpitJan  = jan && npcTarget != NULL && entities.Equal( *npcTarget, "cinematic1_jan" );
		const bool			  stormtrooper = classname != NULL && entities.Equal( *classname, "NPC_Stormtrooper" );
		const bool crystalGuard = stormtrooper && pointName != NULL && entities.Equal( *pointName, "crystal_enemies" );
		const bool interrogator = classname != NULL && entities.Equal( *classname, "NPC_Droid_Interrogator" );
		const bool			  cutterGuard  = roleName == "cutter";
		const bool			  fieldRunner  = roleName == "field";
		const bool			  turretRunner = roleName == "turret";
		const bool			  sentry	   = roleName == "sentry";
		const bool			  podGuard	   = roleName == "pod";
		const bool			  podOfficer   = podGuard && entities.Equal( *classname, "NPC_Imperial" );
		const bool			  elevatorGuard	   = roleName == "elevator";
		const mapRule_t		 *actorBinding	   = actorBindings[ index ];
		const bool			  walkwayTrooper   = roleName == "bridge";
		const bool			  towerWave		   = roleName == "tower";
		const bool			  upperGuard	   = roleName == "upper";
		const entityString_t *npcDeathTarget   = entities.Find( index, "NPC_target" );
		const postDeathDonor_t *deathDonor	   = npcDeathTarget != NULL && entities.Equal( *npcDeathTarget, "st_death" )
													 ? profiles.donor.Find( index )
													 : NULL;
		const bool				warehouseGuard = roleName == "warehouse";
		const bool imperial	  = classname != NULL && entities.Equal( *classname, "NPC_Imperial" );
		const bool alarmExtra = firstWalkwayPost && pointName != NULL && entities.Equal( *pointName, "extra_guys1" ) &&
								( stormtrooper || imperial );
		const bool generatorGuard = firstWalkwayPost && pointName != NULL &&
									entities.Equal( *pointName, "spawn_squad18" ) && ( stormtrooper || imperial );
		const bool postSquad	  = firstWalkwayPost && pointName != NULL && ( stormtrooper || imperial ) &&
									!generatorGuard && !walkwayTrooper &&
									IsPostTriggeredHumanoid( entities, index, *pointName );
		const bool			   rescueGuard = roleName == "rescue";
		const postCoreTroop_t *coreTroop   = pointName != NULL && ( entities.Equal( *pointName, "spawn_core_troops" ) ||
																	entities.Equal( *pointName, "squad9" ) )
												 ? profiles.troop.Find( index )
												 : NULL;
		const bool			   monitorGuard		  = roleName == "monitor";
		const bool			   monitorOfficer	  = monitorGuard && imperial;
		const bool			   coolantGuard		  = roleName == "coolant";
		const bool			   catwalkGuard		  = roleName == "catwalk";
		const entityString_t  *guardTarget		  = stormtrooper ? entities.Find( index, "NPC_targetname" ) : NULL;
		const bool			  shuttleGuard = guardTarget != NULL && ( entities.Equal( *guardTarget, "st_guard1" ) ||
																	  entities.Equal( *guardTarget, "st_guard2" ) );
		const bool			   labMiner			  = roleName == "miner";
		const bool			  baseAmbushCrouched = guardTarget != NULL && entities.Equal( *guardTarget, "ambush_st2" );
		const bool			  baseAmbushGuard =
			guardTarget != NULL && ( baseAmbushCrouched || entities.Equal( *guardTarget, "ambush_st1" ) ||
									 entities.Equal( *guardTarget, "shoot_glass" ) );
		const bool cockpitKyle = kyle && npcTarget != NULL && entities.Equal( *npcTarget, "cinematic1_kyle" );
		const entityString_t *keyMessage   = entities.Find( index, "message" );
		const bool			  carriesKey1  = keyMessage != NULL && entities.Equal( *keyMessage, "key1" );
		const bool			  baseSecurityPanel =
			carriesKey1 && classname != NULL && entities.Equal( *classname, "misc_security_panel" );
		const entityString_t *officerAlias		  = carriesKey1 ? entities.Find( index, "NPC_targetname" ) : NULL;
		const bool			  baseSecurityOfficer = officerAlias != NULL && classname != NULL &&
													entities.Equal( *classname, "NPC_Imperial" ) &&
													entities.Equal( *officerAlias, "ambush_io" );
		int additionalKey = 0;
		if ( keyMessage != NULL ) {
			if ( ( index == 215 || index == 216 ) && entities.Equal( *keyMessage, "key2" ) ) {
				additionalKey = 2;
			}
			if ( ( index == 195 || index == 208 ) && entities.Equal( *keyMessage, "key3" ) ) {
				additionalKey = 3;
			}
			if ( ( index == 192 || index == 193 ) && entities.Equal( *keyMessage, "key4" ) ) {
				additionalKey = 4;
			}
		}
		const bool sourceGlass	= classname != NULL && entities.Equal( *classname, "func_glass" );
		const bool location		= classname != NULL && entities.Equal( *classname, "trigger_location" );
		const bool tripMine		= classname != NULL && entities.Equal( *classname, "misc_trip_mine" );
		const bool baseTripMine =
			tripMine && index == 211 && pointName != NULL && entities.Equal( *pointName, "trip1" );
		const bool postMouse = firstWalkwayPost && pointName != NULL && entities.Equal( *pointName, "spawn_squad18" ) &&
							   classname != NULL && entities.Equal( *classname, "NPC_Droid_Mouse" );
		const bool mouseSpawner =
			postMouse || ( index == 644 && classname != NULL && entities.Equal( *classname, "NPC_Droid_Mouse" ) );
		const bool gonk =
			classname != NULL && entities.Equal( *classname, "NPC_Droid_Gonk" ) && IsKejimPostExit( entities );
		const kejimBeamTrain_t *trainIdentity = profiles.beam.Find( index );
		const kejimBeamTrain_t *beamTrain	  = trainIdentity != NULL && classname != NULL && pointName != NULL &&
														entities.Equal( *classname, "func_train" ) &&
														entities.Equal( *pointName, trainIdentity->alias )
													? trainIdentity
													: NULL;
		const bool stormOfficerAlias		  = classname && entities.Equal( *classname, "NPC_StormtrooperOfficer" );
		const bool swampAlias				  = classname && entities.Equal( *classname, "NPC_SwampTrooper" );
		const char			   *duelist					   = NULL;
		bool	   plainInfantry			  = false;
		if ( !staticUse && !relay && !trigger && !usable && !door && !breakable && !sourceExplodingCrate &&
			 !generatorModel && !breakableGenerator && !jan && !cockpitKyle && !walkwayKyle && !cinematic2Actor &&
			 !cinematic3Actor && !shuttleGuard && additionalKey == 0 && !sourceGlass && !location && !tripMine &&
			 !baseAmbushGuard && !crystalGuard && !cutterGuard && !sentry && !interrogator && !fieldRunner &&
			 !turretRunner && !podGuard && !coolantGuard && !catwalkGuard && !elevatorGuard && deathDonor == NULL &&
			 !walkwayTrooper && !towerWave && !upperGuard && !warehouseGuard && !generatorGuard && !postSquad &&
			 !monitorGuard && coreTroop == NULL && !alarmExtra && !rescueGuard && !actorBinding && !labMiner &&
			 !baseSecurityPanel && !baseSecurityOfficer && !refTag && !cameraTrackCorner && !lookPoint &&
			 !cockpitSpeaker && cinematicAudio == NULL && !sourceBeam && !coreBeam && !mouseBolt && !electricalBeam &&
			 !walkwayTrail && !wall && !smallShield && !largeShield && !bacta && !goggles && !floorStation &&
			 !gravityModel && !placedModel && !radarDish && !cargo && !ammoRack && !gunRack && !securityCamera &&
			 !coolantSteam && hallSteam == NULL && fuelPulse == NULL && fuelSmoke == NULL && !tubeBurst &&
			 walkwayExplosion == NULL && tubeStage == 0 && beamTrain == NULL && !mouseSpawner && !gonk && !probeDroid &&
			 !creature && !scriptedMover && !dangerBlock && !crystalMover && !crystalCutter && !crystalPod &&
			 navGoalSize == 0 && ( classname == NULL || !entities.Equal( *classname, "target_scriptrunner" ) ) ) {
			plainInfantry = stormtrooper || stormOfficerAlias || swampAlias;
			if ( !plainInfantry && classname ) {
				duelist = DuelistSpawner( entities, index, *classname, false, false ).role;
			}
			if ( !plainInfantry && !duelist ) {
				continue;
			}
		}
		if ( ++candidates > RUNNER_LIMIT ) {
			common->Warning( "jkxQ3Convert: JK2 runner candidate limit %d exceeded at source entity %d", RUNNER_LIMIT,
							 index );
			return false;
		}
		if ( location ) {
			ReadCampaignLocation( bsp, entities, index, runners );
			continue;
		}
		mapScriptRunner_t runner = { };
		runner.sourceEntity		 = index;
		const bool npcSource =
			classname && classname->length >= 4 && !idStr::Icmpn( entities.StringData( *classname ), "NPC_", 4 );
		if ( npcSource &&
			 ( !RunnerText( entities, index, "opentarget", runner.actorOpenTarget, sizeof( runner.actorOpenTarget ) ) ||
			   !RunnerText( entities, index, "target3", runner.actorRemoveTarget,
							sizeof( runner.actorRemoveTarget ) ) ||
			   !RunnerText( entities, index, "awakescript", runner.actorAwakeScript,
							sizeof( runner.actorAwakeScript ) ) ||
			   !RunnerText( entities, index, "lostenemyscript", runner.actorLostEnemyScript,
							sizeof( runner.actorLostEnemyScript ) ) ) ) {
			return false;
		}
		float count				 = floorStation ? 0 : ( counter ? 2 : 1 );
		float flags				 = 0;
		bool  found;
		bool  hasRunnerOrigin;
		char  callback[ 512 ];
		if ( !RunnerText( entities, index, "targetname", runner.targetName, sizeof( runner.targetName ) ) ||
			 !RunnerText( entities, index, "script_targetname", runner.scriptTargetName,
						  sizeof( runner.scriptTargetName ) ) ||
			 !RunnerText( entities, index, "usescript", callback, sizeof( callback ) ) ||
			 !entities.Vector( index, "origin", runner.origin, hasRunnerOrigin ) ||
			 !entities.Scalar( index, "count", count, found ) ||
			 !entities.Scalar( index, "spawnflags", flags, found ) ||
			 !entities.Scalar( index, "delay", runner.delay, found ) ||
			 !entities.Scalar( index, "wait", runner.wait, found ) || count < ( floorStation ? 0 : -1 ) ||
			 count > ( floorStation ? 1000000 : 65536 ) || flags < 0 || flags > 65535 ||
			 count != float( int( count ) ) || flags != float( int( flags ) ) || runner.delay < 0 ||
			 runner.delay > ( electricalBeam ? 60000 : ( fuelPulse != NULL ? fuelPulse->delay : 600 ) ) ||
			 runner.wait < ( relay || trigger || door || npcSource ? -600 : 0 ) || runner.wait > 600 ) {
			common->Warning( "jkxQ3Convert: deferred %s entity %d with invalid source fields",
							 relay ? "relay" : "runner", index );
			if ( relay ) {
				++deferredRelays;
			} else {
				++deferred;
			}
			continue;
		}
		if ( npcSource ) {
			// The actor spawner owns these values. They are independent of
			// the NPC archetype and of any script-runner timing.
			runner.actorSpawnFlags = int( flags );
			runner.actorDelay	   = runner.delay;
			runner.actorWait	   = runner.wait;
			runner.wait			   = 0;
			runner.delay		   = 0;
			flags				   = float( runner.actorSpawnFlags & ~2048 );
		}
		if ( creature ) {
			if ( !hasRunnerOrigin || !ReadCreatureFields( entities, index, runner ) ||
				 !RunnerText( entities, index, "NPC_targetname", runner.scriptTargetName,
							  sizeof( runner.scriptTargetName ) ) ||
				 !RunnerText( entities, index, "NPC_target", runner.relayTarget, sizeof( runner.relayTarget ) ) ||
				 !entities.Scalar( index, "angle", runner.actorYaw, found ) ) {
				return false;
			}
			campaignRunContext_t context	= { assets, work };
			const char			*roles[]	= { "spawn", "death" };
			const char			*fields[]	= { "spawnscript", "deathscript" };
			char				*handlers[] = { runner.actorSpawnFunction, runner.actorDeathFunction };
			for ( int j = 0; j < 2; ++j ) {
				char program[ 512 ];
				if ( !RunnerText( entities, index, fields[ j ], program, sizeof( program ) ) ) {
					return false;
				}
				if ( !program[ 0 ] ) {
					continue;
				}
				mapScriptRunner_t link = { };
				link.sourceEntity	   = index;
				if ( !CanonicalIcarusPath( program, link.sourceScript ) ||
					 !LinkCampaignRunner( context, runners, sceneStem, link, roles[ j ] ) ) {
					return false;
				}
				if ( j == 0 ) {
					idStr::Copynz( runner.sourceScript, link.sourceScript, sizeof( runner.sourceScript ) );
				}
				idStr::snPrintf( handlers[ j ], 64, "icarus_%s_%d", roles[ j ], index );
			}
			idStr::Copynz( runner.actorSpawnDef, creature, sizeof( runner.actorSpawnDef ) );
			runner.actorSpawnCombat	 = true;
			runner.actorSpawnOnStart = !runner.targetName[ 0 ];
			runner.excludedSkills	 = ( runner.actorSpawnFlags >> 8 ) & 7;
			runners.entries.Append( runner );
			continue;
		}
		// Scripted encounters above keep their own admission and callback contracts.
		if ( plainInfantry || duelist ) {
			char authored[ 64 ];
			if ( stormOfficerAlias ) {
				runner.actorSpawnFlags |= 1;
			}
			if ( !hasRunnerOrigin || count != 1 || callback[ 0 ] || ( runner.actorSpawnFlags & 32 ) ||
				 entities.Find( index, "spawnscript" ) || entities.Find( index, "angerscript" ) ||
				 !RunnerText( entities, index, "NPC_type", authored, sizeof( authored ) ) ||
				 !RunnerText( entities, index, "NPC_targetname", runner.scriptTargetName,
							  sizeof( runner.scriptTargetName ) ) ||
				 !RunnerText( entities, index, "NPC_target", runner.relayTarget, sizeof( runner.relayTarget ) ) ||
				 !entities.Scalar( index, "angle", runner.actorYaw, found ) ) {
				common->Warning( "jkxQ3Convert: deferred Outcast actor %d with unsupported spawner fields", index );
				continue;
			}
			if ( duelist ) {
				const char *source = !idStr::Cmp( duelist, "shadow_pair" ) ? "shadowtrooper" : duelist;
				if ( fileSystem->ReadFile( va( "def/%s.def", source ), NULL ) <= 0 ) {
					common->Warning( "jkxQ3Convert: missing Outcast duelist %s at %d", source, index );
					continue;
				}
				idStr::Copynz( runner.actorSpawnDef, duelist, sizeof( runner.actorSpawnDef ) );
			} else {
				const char *profile = OutcastInfantryProfile( swampAlias, runner.actorSpawnFlags, authored );
				if ( !profile || fileSystem->ReadFile( "def/shuttle_guards.def", NULL ) <= 0 ||
					 fileSystem->ReadFile( "models/jk2/outcast_swamptrooper.md5mesh", NULL ) <= 0 ) {
					common->Warning( "jkxQ3Convert: missing Outcast infantry bundle or unknown profile '%s' at %d",
									 authored, index );
					continue;
				}
				idStr::snPrintf( runner.actorSpawnDef, sizeof( runner.actorSpawnDef ), "outcast_%s", profile );
			}
			runner.actorSpawnCombat	 = true;
			runner.actorSpawnOnStart = !runner.targetName[ 0 ];
			runner.excludedSkills	 = ( runner.actorSpawnFlags >> 8 ) & 7;
			runners.entries.Append( runner );
			continue;
		}
		if ( securityCamera ) {
			if ( !haveSecurityBundle ) {
				common->Warning( "jkxQ3Convert: deferred security camera %d (missing assets)", index );
				++deferred;
				continue;
			}
			const int before = runners.entries.Num( );
			if ( callback[ 0 ] != '\0' ||
				 !ReadSecurityCamera( entities, sourceTargets, index, int( flags ), work, runner, runners ) ) {
				common->Warning( "jkxQ3Convert: invalid security camera %d or source aim/cycle links", index );
				return false;
			}
			beamTrainCount += runners.entries.Num( ) - before;
			runners.entries.Append( runner );
			++securityCount;
			continue;
		}
		if ( cargo ) {
			const int sourceFlags = int( flags );
			const int skillMask	  = 256 | 512 | 1024;
			if ( !haveCargoBundle || ( sourceFlags & ~( 15 | skillMask ) ) != 0 ||
				 !SimplePlacedModel( entities, index ) || !ReadPlacedModel( entities, index, false, 1, runner ) ||
				 idStr::Icmp( runner.placedSource, "models/map_objects/kejim/cargo_small.md3" ) != 0 ) {
				common->Warning( "jkxQ3Convert: deferred JK2 cargo %d with missing assets or unsupported fields",
								 index );
				++deferred;
				continue;
			}
			runner.cargo		  = true;
			runner.cargoDrops	  = sourceFlags & 15;
			runner.excludedSkills = ( sourceFlags & skillMask ) >> 8;
			runners.entries.Append( runner );
			continue;
		}
		if ( ammoRack || gunRack ) {
			if ( !PrepareRack( entities, index, gunRack, int( flags ), runner ) ) {
				common->Warning( "jkxQ3Convert: deferred JK2 rack %d with unsupported model, fields or flags", index );
				++deferred;
				continue;
			}
			runners.entries.Append( runner );
			continue;
		}
		if ( gravityModel ) {
			if ( !ReadThrownModel( entities, index, false, runner ) ) {
				return false;
			}
			if ( runner.throwGravity ) {
				runners.entries.Append( runner );
				continue;
			}
		}
		if ( placedModel && flags <= ( placedScenery ? 0 : 1 ) ) {
			if ( !ReadPlacedModel( entities, index, placedScenery, int( flags ), runner ) ) {
				common->Warning( "jkxQ3Convert: deferred unsupported placed model %d", index );
				++deferred;
				continue;
			}
			runners.entries.Append( runner );
			continue;
		}
		if ( floorStation ) {
			if ( !haveFloorStations ) {
				common->Warning( "jkxQ3Convert: deferred JK2 floor station %d (missing asset bundle)", index );
				++deferred;
				continue;
			}
			const int expectedFields =
				2 + int( pointName != NULL ) + int( entities.Find( index, "script_targetname" ) != NULL ) +
				int( entities.Find( index, "spawnflags" ) != NULL ) + int( entities.Find( index, "count" ) != NULL ) +
				int( entities.Find( index, "angle" ) != NULL );
			const int sourceFlags	 = int( flags );
			if ( ( sourceFlags & ~( 8 | 256 | 512 | 1024 ) ) != 0 || entities.Find( index, "origin" ) == NULL ||
				 entities.Entity( index )->pairCount != expectedFields ||
				 !entities.Scalar( index, "angle", runner.actorYaw, found ) ) {
				common->Warning( "jkxQ3Convert: unsupported JK2 floor station fields on source entity %d", index );
				return false;
			}
			runner.floorStation		  = shieldStation ? MAP_FLOOR_STATION_SHIELD : MAP_FLOOR_STATION_AMMO;
			runner.floorStationCharge = int( count );
			runner.floorStationFlags  = sourceFlags;
			runners.entries.Append( runner );
			++floorStationCount;
			continue;
		}
		if ( goggles ) {
			constexpr int skillFlags = 256 | 512 | 1024;
			constexpr int suspended	 = 1;
			runner.pickupSuspended	 = ( int( flags ) & suspended ) != 0;
			if ( !hasRunnerOrigin || ( int( flags ) & ~( skillFlags | suspended ) ) != 0 ||
				 !entities.Scalar( index, "angle", runner.actorYaw, found ) ||
				 fileSystem->ReadFile( "def/light_amp_goggles.def", NULL ) <= 0 ) {
				common->Warning( "jkxQ3Convert: deferred JK2 light amp goggles %d (source fields or missing bundle)",
								 index );
				++deferred;
				continue;
			}
			runner.pickupKind	  = MAP_PICKUP_GOGGLES;
			runner.excludedSkills = ( int( flags ) & skillFlags ) >> 8;
			runners.entries.Append( runner );
			continue;
		}
		if ( smallShield || largeShield || bacta ) {
			const bool authoredFlags  = entities.Find( index, "spawnflags" ) != NULL;
			const int  expectedFields = 2 + ( pointName != NULL ? 1 : 0 ) +
										( entities.Find( index, "angle" ) != NULL ? 1 : 0 ) + ( authoredFlags ? 1 : 0 );
			if ( !( bacta ? haveBactaBundle : haveShieldBundle ) || entities.Find( index, "origin" ) == NULL ||
				 entities.Entity( index )->pairCount != expectedFields ||
				 ( flags != 0 && ( !bacta || flags != 1536 ) ) ||
				 !entities.Scalar( index, "angle", runner.actorYaw, found ) ) {
				common->Warning( "jkxQ3Convert: deferred %s pickup %d (source fields or missing bundle)",
								 bacta ? "bacta" : "shield", index );
				continue;
			}
			runner.pickupKind =
				bacta ? MAP_PICKUP_BACTA : ( smallShield ? MAP_PICKUP_SHIELD_SMALL : MAP_PICKUP_SHIELD_LARGE );
			runner.excludedSkills = int( flags ) >> 8;
			runners.entries.Append( runner );
			if ( bacta ) {
				++bactaPickupCount;
			} else {
				++shieldPickupCount;
			}
			continue;
		}
		if ( breakableGenerator ) {
			const char *model = "models/jk2/post_generator.lwo";
			float		health;
			if ( !hasRunnerOrigin || flags != 0 || !entities.Scalar( index, "health", health, found ) || !found ||
				 health <= 0 || health > 1000000 || !entities.Scalar( index, "angle", runner.actorYaw, found ) ||
				 !entities.Vector( index, "mins", runner.scriptedModelBounds[ 0 ], found ) || !found ||
				 !entities.Vector( index, "maxs", runner.scriptedModelBounds[ 1 ], found ) || !found ||
				 !RunnerText( entities, index, "target", runner.relayTarget, sizeof( runner.relayTarget ) ) ||
				 fileSystem->ReadFile( model, NULL ) <= 0 ) {
				common->Warning( "jkxQ3Convert: deferred breakable generator %d (source fields or missing model)",
								 index );
				++deferred;
				continue;
			}
			for ( int axis = 0; axis < 3; ++axis ) {
				if ( runner.scriptedModelBounds[ 0 ][ axis ] >= runner.scriptedModelBounds[ 1 ][ axis ] ) {
					return false;
				}
			}
			runner.breakable				   = true;
			runner.breakableUsesAuthoredBounds = true;
			// The retail shutdown switch also releases JKX's powered generator protection.
			idStr::Copynz( runner.targetName, "generator_off", sizeof( runner.targetName ) );
			runner.breakableHealth			   = int( health );
			const char *wreck				   = "models/jk2/post_generator_wreck.lwo";
			if ( fileSystem->ReadFile( wreck, NULL ) > 0 ) {
				runner.breakableWreck = wreck;
			}
			idStr::Copynz( runner.breakableModel, model, sizeof( runner.breakableModel ) );
			runners.entries.Append( runner );
			++usableCount;
			continue;
		}
		if ( generatorModel ) {
			const char *model	 = "models/jk2/base_generator.lwo";
			float		endFrame = 0;
			float		yaw		 = 0;
			if ( flags != 1 || runner.scriptTargetName[ 0 ] == '\0' || runner.targetName[ 0 ] != '\0' ||
				 callback[ 0 ] != '\0' || entities.Find( index, "health" ) != NULL ||
				 entities.Find( index, "target" ) != NULL || !entities.Scalar( index, "endframe", endFrame, found ) ||
				 !found || endFrame != 1 || !entities.Scalar( index, "angle", yaw, found ) ||
				 ( yaw != 0 && yaw != 90 ) ||
				 !entities.Vector( index, "mins", runner.scriptedModelBounds[ 0 ], found ) || !found ||
				 !entities.Vector( index, "maxs", runner.scriptedModelBounds[ 1 ], found ) || !found ||
				 fileSystem->ReadFile( model, NULL ) <= 0 ) {
				common->Warning( "jkxQ3Convert: deferred generator model %d (missing asset or unsupported fields)",
								 index );
				++deferred;
				continue;
			}
			for ( int axis = 0; axis < 3; ++axis ) {
				if ( runner.scriptedModelBounds[ 0 ][ axis ] >= runner.scriptedModelBounds[ 1 ][ axis ] ) {
					return false;
				}
			}
			// Raven's authored collision box is world-aligned. Native clip bounds are model-local.
			if ( yaw == 90 ) {
				const float minX					 = runner.scriptedModelBounds[ 0 ][ 0 ];
				const float maxX					 = runner.scriptedModelBounds[ 1 ][ 0 ];
				runner.scriptedModelBounds[ 0 ][ 0 ] = runner.scriptedModelBounds[ 0 ][ 1 ];
				runner.scriptedModelBounds[ 1 ][ 0 ] = runner.scriptedModelBounds[ 1 ][ 1 ];
				runner.scriptedModelBounds[ 0 ][ 1 ] = -maxX;
				runner.scriptedModelBounds[ 1 ][ 1 ] = -minX;
			}
			runner.staticFrameModel = true;
			runner.staticFrameYaw	= yaw;
			runner.shaderEndFrame	= int( endFrame );
			idStr::Copynz( runner.scriptedModel, model, sizeof( runner.scriptedModel ) );
			runners.entries.Append( runner );
			++usableCount;
			continue;
		}
		if ( sourceExplodingCrate ) {
			const char *model	  = "models/jk2/base_bridge_crate.lwo";
			const char *fuelAlias = index == 171 ? "fuel_tank1" : "fuel_tank2";
			float		health	  = 0.0f;
			bool		hasHealth;
			if ( !hasRunnerOrigin || flags != 0 || runner.delay != 0 || runner.wait != 0 || callback[ 0 ] != '\0' ||
				 runner.scriptTargetName[ 0 ] != '\0' ||
				 !RunnerText( entities, index, "target", runner.relayTarget, sizeof( runner.relayTarget ) ) ||
				 !entities.Scalar( index, "health", health, hasHealth ) || health < 0.0f || health > 1000000.0f ||
				 health != float( int( health ) ) || !entities.Scalar( index, "angle", runner.actorYaw, found ) ||
				 entities.Find( index, "angles" ) != NULL || entities.Find( index, "target2" ) != NULL ||
				 ( bridgeCrate && ( runner.targetName[ 0 ] != '\0' || idStr::Icmp( runner.relayTarget, "t360" ) != 0 ||
									hasHealth ) ) ||
				 ( fuelCrate && ( strcmp( runner.targetName, fuelAlias ) != 0 || runner.relayTarget[ 0 ] != '\0' ||
								  !hasHealth || health != 0.0f || entities.Entity( index )->pairCount != 4 ) ) ||
				 entities.Find( index, "model" ) != NULL || entities.Find( index, "splashDamage" ) != NULL ||
				 entities.Find( index, "splashRadius" ) != NULL || fileSystem->ReadFile( model, NULL ) <= 0 ) {
				common->Warning(
					"jkxQ3Convert: deferred Kejim exploding crate %d (missing asset or unsupported source fields)",
					index );
				if ( fuelCrate && baseExitStem != NULL ) {
					return false;
				}
				continue;
			}
			campaignSoundContext_t sounds = { assets, sceneStem, runners.sounds };
			if ( !CollectCampaignSound( "sound/weapons/explosions/cargoexplode.wav", 0, ICARUS_SOUND_DEFAULT,
										runner.breakableSound, &sounds ) ) {
				common->Warning( "jkxQ3Convert: deferred Kejim exploding crate %d sound", index );
				if ( fuelCrate && baseExitStem != NULL ) {
					return false;
				}
				continue;
			}
			runner.breakable	   = true;
			runner.breakableHealth = hasHealth ? int( health ) : 40;
			idStr::Copynz( runner.breakableModel, model, sizeof( runner.breakableModel ) );
			runners.entries.Append( runner );
			++usableCount;
			continue;
		}
		if ( additionalKey != 0 ) {
			static const char *const doorTargets[]	  = { "keydoor2", "keydoor3", "keydoor4" };
			static const char *const spawnTargets[]	  = { "corridor_enemies", "lab_enemies", "explosion_victims" };
			static const char *const spawnScripts[]	  = { "common/crouchshoot", "kejim_base/ignore_attack",
														  "common/dead9" };
			const int				 slot			  = additionalKey - 2;
			const bool				 panel			  = index == 215 || index == 195 || index == 193;
			const entityString_t	*expectedTarget	  = entities.Find( index, panel ? "target" : "targetname" );
			const entityString_t	*spawnScript	  = entities.Find( index, "spawnscript" );
			if ( classname == NULL || !entities.Equal( *classname, panel ? "misc_security_panel" : "NPC_Imperial" ) ||
				 !hasRunnerOrigin || expectedTarget == NULL ||
				 !entities.Equal( *expectedTarget, panel ? doorTargets[ slot ] : spawnTargets[ slot ] ) ||
				 ( !panel && ( spawnScript == NULL || !entities.Equal( *spawnScript, spawnScripts[ slot ] ) ) ) ||
				 flags != ( panel ? 0 : 1 ) || runner.wait != 0 || runner.delay != 0 || callback[ 0 ] != '\0' ||
				 entities.Find( index, "target2" ) != NULL ||
				 fileSystem->ReadFile( "def/base_security.def", NULL ) <= 0 ||
				 fileSystem->ReadFile( "models/jk2/base_security_officer_crouch_idle.md5anim", NULL ) <= 0 ||
				 ( !panel && additionalKey == 2 &&
				   fileSystem->ReadFile( "models/jk2/base_security_officer_crouch_walk.md5anim", NULL ) <= 0 ) ||
				 !entities.Scalar( index, "angle", runner.actorYaw, found ) ) {
				common->Warning(
					"jkxQ3Convert: deferred Base security key %d entity %d with unverified source fields or assets",
					additionalKey, index );
				continue;
			}
			runner.securityKey		 = additionalKey;
			runner.baseSecurityPanel = panel;
			if ( panel ) {
				idStr::Copynz( runner.relayTarget, doorTargets[ slot ], sizeof( runner.relayTarget ) );
			} else {
				runner.securityKeyRelease = additionalKey == 4;
				if ( runner.securityKeyRelease ) {
					idStr::Copynz( runner.sourceScript, spawnScripts[ slot ], sizeof( runner.sourceScript ) );
					common->Warning(
						"jkxQ3Convert: Base key %d acquisition gate retained; source actor script '%s' approximated",
						additionalKey, spawnScripts[ slot ] );
				} else {
					runner.actorKind		  = MAP_ACTOR_BASE_SECURITY_OFFICER;
					runner.actorInitialCrouch = additionalKey == 2;
					idStr::snPrintf( runner.sourceScript, sizeof( runner.sourceScript ), "scripts/%s.ibi",
									 spawnScripts[ slot ] );
				}
			}
			runners.entries.Append( runner );
			++baseSecurityCount;
			continue;
		}
		if ( tripMine ) {
			if ( !ReadMapMine( entities, index, runner ) ) {
				common->Warning( "jkxQ3Convert: cannot bind JK2 placed trip mine %d", index );
				return false;
			}
			haveBaseTripMine |= baseTripMine;
			runners.entries.Append( runner );
			continue;
		}
		if ( baseSecurityPanel || baseSecurityOfficer ) {
			const bool haveAssets = fileSystem->ReadFile( "def/base_security.def", NULL ) > 0;
			if ( !haveAssets || runner.wait != 0 || runner.delay != 0 || callback[ 0 ] != '\0' ||
				 runner.targetName[ 0 ] != '\0' || runner.scriptTargetName[ 0 ] != '\0' ||
				 entities.Find( index, "origin" ) == NULL ||
				 !entities.Scalar( index, "angle", runner.actorYaw, found ) ) {
				common->Warning(
					"jkxQ3Convert: deferred Base security entity %d (missing asset bundle or unsupported fields)",
					index );
				continue;
			}
			if ( baseSecurityPanel ) {
				if ( flags != 0 ||
					 !RunnerText( entities, index, "target", runner.relayTarget, sizeof( runner.relayTarget ) ) ||
					 idStr::Icmp( runner.relayTarget, "keydoor1" ) != 0 || entities.Find( index, "target2" ) != NULL ) {
					common->Warning( "jkxQ3Convert: deferred Base key panel %d (unsupported flags or target)", index );
					continue;
				}
				runner.baseSecurityPanel = true;
			} else {
				const entityString_t *spawnScript = entities.Find( index, "spawnscript" );
				if ( flags != 1 || spawnScript == NULL || !entities.Equal( *spawnScript, "kejim_base/ambush_stand" ) ||
					 !RunnerText( entities, index, "NPC_targetname", runner.scriptTargetName,
								  sizeof( runner.scriptTargetName ) ) ) {
					common->Warning( "jkxQ3Convert: deferred Base security officer %d (unsupported source fields)",
									 index );
					continue;
				}
				runner.actorKind = MAP_ACTOR_BASE_SECURITY_OFFICER;
				idStr::Copynz( runner.sourceScript, "scripts/kejim_base/ambush_stand.ibi",
							   sizeof( runner.sourceScript ) );
			}
			runners.entries.Append( runner );
			++baseSecurityCount;
			continue;
		}
		if ( postMouse ) {
			bool		bound = false;
			const char *path  = "scripts/kejim_post/move_mouse.ibi";
			const char *stem  = "post_mouse_move";
			if ( !hasRunnerOrigin || flags != 0 || count != 1 || runner.delay != 0 || runner.wait != 0 ||
				 !MatchPostDeathDonorField( entities, index, "spawnscript", "move_mouse", true ) ||
				 !RunnerText( entities, index, "NPC_targetname", runner.scriptTargetName,
							  sizeof( runner.scriptTargetName ) ) ||
				 runner.scriptTargetName[ 0 ] == '\0' || !entities.Scalar( index, "angle", runner.actorYaw, found ) ||
				 !BindEncounterActorScript( assets, path, stem, bound, bytes, translated, work, runners ) ) {
				common->Warning( "jkxQ3Convert: cannot export Post mouse %d for target %s", index, runner.targetName );
				return false;
			}
			idStr::Copynz( runner.sourceScript, path, sizeof( runner.sourceScript ) );
			idStr::snPrintf( runner.actorSpawnFunction, sizeof( runner.actorSpawnFunction ), "icarus_%s", stem );
			runner.mouseSpawner = true;
			runners.entries.Append( runner );
			++mouseSpawnerCount;
			continue;
		}
		if ( mouseSpawner ) {
			const entityString_t *spawn		  = entities.Find( index, "spawnscript" );
			const entityString_t *deathTarget = entities.Find( index, "NPC_target" );
			if ( count != -1 || flags != 0 || runner.delay != 0 || runner.wait != 0 || callback[ 0 ] != '\0' ||
				 strcmp( runner.targetName, "nextmouse" ) != 0 || runner.scriptTargetName[ 0 ] != '\0' ||
				 entities.Find( index, "origin" ) == NULL || spawn == NULL ||
				 !entities.Equal( *spawn, "kejim_base/mouse_spawn" ) || deathTarget == NULL ||
				 !entities.Equal( *deathTarget, runner.targetName ) ||
				 !RunnerText( entities, index, "NPC_targetname", runner.scriptTargetName,
							  sizeof( runner.scriptTargetName ) ) ||
				 strcmp( runner.scriptTargetName, "mouse" ) != 0 ||
				 !entities.Scalar( index, "angle", runner.actorYaw, found ) || !found ||
				 fileSystem->ReadFile( "def/base_mouse.def", NULL ) <= 0 ||
				 fileSystem->ReadFile( "models/jk2/base_mouse.lwo", NULL ) <= 0 ) {
				common->Warning( "jkxQ3Convert: deferred Base mouse spawner %d (source contract or asset bundle)",
								 index );
				continue;
			}
			idStr::Copynz( runner.sourceScript, "scripts/kejim_base/mouse_spawn.ibi", sizeof( runner.sourceScript ) );
			assetReference_t	reference;
			icarusView_t		view;
			icarusTranslation_t result = { };
			translated.Clear( false );
			if ( !assets.Find( runner.sourceScript, reference ) || !assets.Read( reference, bytes, 1024 ) ||
				 !view.Open( bytes.Ptr( ), bytes.Num( ) ) || view.Count( ) != 4 ||
				 !WriteIcarusScript( view, "base_mouse_spawn", &translated, result ) ) {
				common->Warning( "jkxQ3Convert: deferred Base mouse spawn script (opcode %u at byte %d)", result.opcode,
								 result.offset );
				continue;
			}
			const uint64_t scriptWork = uint64_t( bytes.Num( ) ) * 3;
			const int	   length	  = translated.Length( );
			if ( scriptWork > work || length > RUNNER_SCRIPT_LIMIT - runners.script.Length( ) ||
				 runners.script.Write( translated.GetDataPtr( ), length ) != length ) {
				return false;
			}
			work -= scriptWork;
			runner.mouseSpawner = true;
			runners.entries.Append( runner );
			++mouseSpawnerCount;
			continue;
		}
		if ( probeDroid ) {
			const bool	patrol = roleName == "patrol";
			const bool	squad  = roleName == "probeSquad";
			const bool	radar  = roleName == "radar";
			const char *alias  = guard ? guard->GetString( "target" ) : "";
			if ( !( patrol || squad || radar ) || !IsKejimPostExit( entities ) || flags != 0 ||
				 idStr::Icmp( runner.targetName, alias ) != 0 || entities.Find( index, "origin" ) == NULL ||
				 !entities.Scalar( index, "angle", runner.actorYaw, found ) || found != ( patrol || squad ) ||
				 entities.Entity( index )->pairCount != ( patrol ? 8 : ( squad ? 4 : 3 ) ) ) {
				common->Warning( "jkxQ3Convert: deferred unsupported JK2 probe %d", index );
				++deferred;
				continue;
			}
			if ( fileSystem->ReadFile( "def/probe_runtime.def", NULL ) <= 0 ||
				 fileSystem->ReadFile( "def/probe_model.def", NULL ) <= 0 ||
				 fileSystem->ReadFile( "def/e11_effects.def", NULL ) <= 0 ) {
				common->Warning( "jkxQ3Convert: deferred Post probe %d (missing runtime or media)", index );
				++deferred;
				continue;
			}
			if ( patrol ) {
				if ( !MatchPostDeathDonorField( entities, index, "spawnscript", "probe_go2", true ) ||
					 !MatchPostDeathDonorField( entities, index, "parm1", "probe_patrol1" ) ||
					 !MatchPostDeathDonorField( entities, index, "parm2", "probe_patrol2" ) ||
					 !MatchPostDeathDonorField( entities, index, "parm3", "0" ) ) {
					common->Warning( "jkxQ3Convert: cannot export Post probe %d (patrol contract)", index );
					return false;
				}
				const char *path = "scripts/kejim_post/probe_go2.ibi";
				const char *stem = "post_probe_patrol";
				if ( !BindEncounterActorScript( assets, path, stem, probePatrolBound, bytes, translated, work,
												runners ) ) {
					return false;
				}
				idStr::Copynz( runner.sourceScript, path, sizeof( runner.sourceScript ) );
				idStr::Copynz( runner.actorSpawnFunction, "icarus_post_probe_patrol",
							   sizeof( runner.actorSpawnFunction ) );
				idStr::Copynz( runner.actorNavParameter, "probe_patrol1", sizeof( runner.actorNavParameter ) );
				idStr::Copynz( runner.actorSecondNavParameter, "probe_patrol2",
							   sizeof( runner.actorSecondNavParameter ) );
				idStr::Copynz( runner.actorThirdNavParameter, "0", sizeof( runner.actorThirdNavParameter ) );
			}
			idStr::Copynz( runner.actorSpawnDef, "probe", sizeof( runner.actorSpawnDef ) );
			runner.actorSpawnCombat = true;
			runners.entries.Append( runner );
			continue;
		}
		if ( gonk ) {
			if ( fileSystem->ReadFile( "def/gonk_model.def", NULL ) <= 0 ||
				 fileSystem->ReadFile( "sound/gonk.sndshd", NULL ) <= 0 ) {
				common->Warning( "jkxQ3Convert: deferred Post Gonk %d (missing asset bundle)", index );
				continue;
			}
			float delayMilliseconds;
			if ( count != 1 || flags != 0 || runner.wait != 0 || runner.delay != 0 || callback[ 0 ] != '\0' ||
				 entities.Find( index, "origin" ) == NULL || entities.Entity( index )->pairCount != 8 ||
				 strcmp( runner.targetName, "spawn_squad8" ) != 0 ||
				 !MatchPostDeathDonorField( entities, index, "spawnscript", "3_point_patrol_loop", true ) ||
				 !MatchPostDeathDonorField( entities, index, "parm1", "gonk_patrol1" ) ||
				 !MatchPostDeathDonorField( entities, index, "parm2", "gonk_patrol2" ) ||
				 !MatchPostDeathDonorField( entities, index, "parm3", "gonk_patrol3" ) ||
				 !entities.Scalar( index, "parm4", delayMilliseconds, found ) || !found || delayMilliseconds <= 0 ||
				 delayMilliseconds > 60000 ) {
				common->Warning( "jkxQ3Convert: cannot export Post Gonk %d (source contract)", index );
				return false;
			}
			bool bound = false;
			idStr::Copynz( runner.sourceScript, "scripts/kejim_post/3_point_patrol_loop.ibi",
						   sizeof( runner.sourceScript ) );
			if ( !BindEncounterActorScript( assets, runner.sourceScript, "post_gonk_patrol", bound, bytes, translated,
											work, runners, NULL, true ) ) {
				return false;
			}
			idStr::Copynz( runner.actorSpawnFunction, "icarus_post_gonk_patrol", sizeof( runner.actorSpawnFunction ) );
			idStr::Copynz( runner.actorSpawnDef, "gonk", sizeof( runner.actorSpawnDef ) );
			idStr::Copynz( runner.actorNavParameter, "gonk_patrol1", sizeof( runner.actorNavParameter ) );
			idStr::Copynz( runner.actorSecondNavParameter, "gonk_patrol2", sizeof( runner.actorSecondNavParameter ) );
			idStr::Copynz( runner.actorThirdNavParameter, "gonk_patrol3", sizeof( runner.actorThirdNavParameter ) );
			runner.actorSpawnCombat	 = true;
			runner.actorSpawnPatrol	 = true;
			runner.numericParmCount	 = 4;
			runner.numericParms[ 3 ] = delayMilliseconds;
			runners.entries.Append( runner );
			continue;
		}
		if ( interrogator ) {
			actorScriptBinding_t *spawnBinding = guard ? profiles.Encounter( guard->GetString( "spawn" ) ) : NULL;

			const entityString_t *spawn = entities.Find( index, "spawnscript" );
			if ( !spawnBinding || roleName != "interrogator" || pointName == NULL ||
				 !entities.Equal( *pointName, "interrogators" ) || spawn == NULL ||
				 !entities.Equal( *spawn, spawnBinding->RetailScript( ) ) || entities.Entity( index )->pairCount != 5 ||
				 flags != 0 || entities.Find( index, "origin" ) == NULL ||
				 !entities.Scalar( index, "angle", runner.actorYaw, found ) || !found ) {
				common->Warning( "jkxQ3Convert: deferred unsupported JK2 interrogator %d", index );
				++deferred;
				continue;
			}
			if ( fileSystem->ReadFile( "def/interrogator_runtime.def", NULL ) <= 0 ||
				 fileSystem->ReadFile( "def/interrogator_model.def", NULL ) <= 0 ) {
				common->Warning( "jkxQ3Convert: deferred Base interrogator %d (missing runtime or media)", index );
				++deferred;
				continue;
			}
			if ( !BindEncounterActorScript( assets, spawnBinding->path, spawnBinding->stem, spawnBinding->bound, bytes,
											translated, work, runners ) ) {
				return false;
			}
			idStr::Copynz( runner.actorSpawnDef, "interrogator", sizeof( runner.actorSpawnDef ) );
			idStr::Copynz( runner.sourceScript, spawnBinding->path, sizeof( runner.sourceScript ) );
			idStr::snPrintf( runner.actorSpawnFunction, sizeof( runner.actorSpawnFunction ), "icarus_%s",
							 spawnBinding->stem );
			runner.actorSpawnCombat = true;
			runners.entries.Append( runner );
			continue;
		}
		if ( sentry ) {
			if ( fileSystem->ReadFile( "def/sentry_model.def", NULL ) <= 0 ||
				 fileSystem->ReadFile( "models/jk2/sentry.md5mesh", NULL ) <= 0 ||
				 fileSystem->ReadFile( "sound/jk2_sentry.sndshd", NULL ) <= 0 ) {
				common->Warning( "jkxQ3Convert: deferred Base sentry %d (missing model or sound bundle)", index );
				continue;
			}
			const int expectedFlags = guard->GetInt( "flags" );
			if ( count != 1 || flags != expectedFlags || runner.wait != 0 || runner.delay != 0 ||
				 callback[ 0 ] != '\0' || entities.Entity( index )->pairCount != ( expectedFlags != 0 ? 5 : 4 ) ||
				 entities.Find( index, "origin" ) == NULL ||
				 !entities.Scalar( index, "angle", runner.actorYaw, found ) || !found ) {
				common->Warning( "jkxQ3Convert: deferred Base sentry %d (unsupported source fields)", index );
				continue;
			}
			idStr::Copynz( runner.actorSpawnDef, "sentry", sizeof( runner.actorSpawnDef ) );
			runner.actorSpawnCombat = true;
			runner.excludedSkills	= expectedFlags >> 8;
			runners.entries.Append( runner );
			++sentryCount;
			continue;
		}
		if ( shuttleGuard || baseAmbushGuard || crystalGuard || cutterGuard || fieldRunner || turretRunner ||
			 podGuard || coolantGuard || catwalkGuard || elevatorGuard || deathDonor != NULL || walkwayTrooper ||
			 towerWave || upperGuard || warehouseGuard || generatorGuard || postSquad || monitorGuard || rescueGuard ||
			 actorBinding || labMiner || coreTroop != NULL || alarmExtra ) {
			if ( !checkedGuardAssets ) {
				haveGuardAssets	   = fileSystem->ReadFile( "def/shuttle_guards.def", NULL ) > 0 &&
									 fileSystem->ReadFile( "models/jk2/stormtrooper.md5mesh", NULL ) > 0;
				checkedGuardAssets = true;
			}
			if ( actorBinding ) {
				const idDict &data		  = actorBinding->set;
				const char	 *requiredDef = data.GetString( "asset" );
				if ( !haveGuardAssets || ( *requiredDef && fileSystem->ReadFile( requiredDef, NULL ) <= 0 ) ) {
					return actorBinding->Error( va( "missing actor assets on entity %d", index ) );
				}
				if ( count != 1 || runner.wait != 0 || runner.delay != 0 || callback[ 0 ] != '\0' ||
					 !entities.Find( index, "origin" ) ||
					 entities.Entity( index )->pairCount != data.GetInt( "pairs" ) ||
					 !RunnerText( entities, index, "NPC_targetname", runner.scriptTargetName,
								  sizeof( runner.scriptTargetName ) ) ||
					 !entities.Scalar( index, "angle", runner.actorYaw, found ) || !found ) {
					return actorBinding->Error( va( "invalid source actor %d", index ) );
				}
				campaignSoundContext_t sounds	  = { assets, sceneStem, runners.sounds };
				const char *const	   handlers[] = { "spawnscript", "angerscript" };
				for ( int h = 0; h < 2; ++h ) {
					const char *stem = data.GetString( handlers[ h ] );
					char		source[ MAX_OSPATH ];
					if ( !RunnerText( entities, index, handlers[ h ], source, sizeof( source ) ) || !*source ||
						 !*stem || !idGameDirPolicy::IsPortableSegment( stem ) ||
						 strlen( stem ) + 7 >= sizeof( runner.actorSpawnFunction ) ) {
						return actorBinding->Error( "invalid actor callback" );
					}
					const idStr path  = idStr( "scripts/" ) + source + ".ibi";
					bool		bound = boundScripts.FindKey( stem ) != NULL;
					if ( ( bound && path != boundScripts.GetString( stem ) ) ||
						 !BindEncounterActorScript( assets, path, stem, bound, bytes, translated, work, runners,
													!h && data.GetBool( "sounds" ) ? &sounds : NULL ) ) {
						return actorBinding->Error( va( "failed binding %s", stem ) );
					}
					boundScripts.Set( stem, path );
					if ( h == 0 ) {
						idStr::Copynz( runner.sourceScript, path, sizeof( runner.sourceScript ) );
						idStr::snPrintf( runner.actorSpawnFunction, sizeof( runner.actorSpawnFunction ), "icarus_%s",
										 stem );
					} else {
						idStr::snPrintf( runner.actorAngerFunction, sizeof( runner.actorAngerFunction ), "icarus_%s",
										 stem );
					}
				}
				idStr::Copynz( runner.actorSpawnDef, data.GetString( "def" ), sizeof( runner.actorSpawnDef ) );
				runner.actorSpawnCombat = true;
				runners.entries.Append( runner );
				continue;
			}
			if ( rescueGuard ) {
				if ( !haveGuardAssets ) {
					common->Warning( "jkxQ3Convert: deferred Post rescue guard %d (missing guard assets)", index );
					continue;
				}
				const bool			  ignored	  = guard->GetBool( "special" );
				const char			 *script	  = ignored ? "kejim_post/spawn_ignore_me" : "kejim_post/spawn_st_jan";
				const entityString_t *spawn		  = entities.Find( index, "spawnscript" );
				const entityString_t *deathTarget = entities.Find( index, "NPC_target" );
				if ( flags != 0 || runner.wait != 0 || runner.delay != 0 || count != 1 || callback[ 0 ] != '\0' ||
					 entities.Entity( index )->pairCount != 6 || spawn == NULL || !entities.Equal( *spawn, script ) ||
					 !hasRunnerOrigin || !entities.Scalar( index, "angle", runner.actorYaw, found ) || !found ||
					 runner.actorYaw != 225.0f ||
					 ( ignored ? guardTarget == NULL || !entities.Equal( *guardTarget, "troop_death1" ) ||
									 deathTarget != NULL
							   : guardTarget != NULL || deathTarget == NULL ||
									 !entities.Equal( *deathTarget, "jan_st_counter" ) ) ) {
					common->Warning( "jkxQ3Convert: cannot export Post rescue guard %d (source contract)", index );
					return false;
				}
				const char *path =
					ignored ? "scripts/kejim_post/spawn_ignore_me.ibi" : "scripts/kejim_post/spawn_st_jan.ibi";
				const char *stem  = ignored ? "post_rescue_ignore" : "post_rescue_attack";
				bool	   &bound = ignored ? rescueIgnoreBound : rescueAttackBound;
				if ( !BindEncounterActorScript( assets, path, stem, bound, bytes, translated, work, runners ) ) {
					return false;
				}
				if ( ignored ) {
					idStr::Copynz( runner.scriptTargetName, "troop_death1", sizeof( runner.scriptTargetName ) );
				}
				// jan_st_counter is absent in the installed retail Post entity lump.
				idStr::Copynz( runner.actorSpawnDef, "stormtrooper", sizeof( runner.actorSpawnDef ) );
				idStr::Copynz( runner.sourceScript, path, sizeof( runner.sourceScript ) );
				idStr::snPrintf( runner.actorSpawnFunction, sizeof( runner.actorSpawnFunction ), "icarus_%s", stem );
				runner.actorSpawnCombat = true;
				runners.entries.Append( runner );
				continue;
			}
			if ( monitorGuard ) {
				if ( !haveGuardAssets || fileSystem->ReadFile( "def/base_security.def", NULL ) <= 0 ||
					 fileSystem->ReadFile( "models/jk2/base_security_officer.md5mesh", NULL ) <= 0 ) {
					common->Warning( "jkxQ3Convert: deferred Post monitor guard %d (missing guard or officer assets)",
									 index );
					continue;
				}
				const int difficultyShift = 8;
				const int expectedExclusions = guard->GetInt( "flags" ) >> difficultyShift;
				// The officer's low bit selects the E-11 Imperial officer. The high bits exclude skills.
				const int expectedFlags = ( expectedExclusions << difficultyShift ) | ( monitorOfficer ? 1 : 0 );
				if ( flags != expectedFlags || runner.wait != 0 || runner.delay != 0 || count != 1 ||
					 callback[ 0 ] != '\0' || entities.Find( index, "origin" ) == NULL ||
					 entities.Entity( index )->pairCount != ( expectedFlags == 0 ? 4 : 5 ) ||
					 !entities.Scalar( index, "angle", runner.actorYaw, found ) || !found ) {
					common->Warning( "jkxQ3Convert: cannot export Post monitor guard %d (source contract)", index );
					return false;
				}
				idStr::Copynz( runner.actorSpawnDef, monitorOfficer ? "base_security_officer" : "stormtrooper",
							   sizeof( runner.actorSpawnDef ) );
				runner.actorSpawnCombat = true;
				runner.excludedSkills	= expectedExclusions;
				runners.entries.Append( runner );
				continue;
			}
			if ( deathDonor != NULL ) {
				if ( !haveGuardAssets || fileSystem->ReadFile( "def/default_imperial.def", NULL ) <= 0 ||
					 fileSystem->ReadFile( "models/jk2/cinematic2_imperial.md5mesh", NULL ) <= 0 ) {
					common->Warning(
						"jkxQ3Convert: deferred Post st_death donor %d (missing guard or default Imperial assets)",
						index );
					continue;
				}
				const postDeathDonor_t &source	 = *deathDonor;
				const bool				imperial = index == 350;
				const bool				patrol	 = source.firstGoal[ 0 ] != '\0';
				const int expectedPairCount		 = 5 + ( source.target[ 0 ] != '\0' ) + ( source.spawn[ 0 ] != '\0' ) +
												   ( source.anger[ 0 ] != '\0' ) + ( patrol ? 3 : 0 );
				float	  patrolDelay			 = 0.0f;
				if ( classname == NULL ||
					 !entities.Equal( *classname, imperial ? "NPC_Imperial" : "NPC_Stormtrooper" ) || flags != 0 ||
					 count != 1 || runner.wait != 0 || runner.delay != 0 || callback[ 0 ] != '\0' ||
					 runner.scriptTargetName[ 0 ] != '\0' || entities.Entity( index )->pairCount != expectedPairCount ||
					 strcmp( runner.targetName, source.target ) != 0 || !hasRunnerOrigin ||
					 !entities.Scalar( index, "angle", runner.actorYaw, found ) || !found ||
					 runner.actorYaw != source.yaw ||
					 !MatchPostDeathDonorField( entities, index, "NPC_targetname", source.alias ) ||
					 !MatchPostDeathDonorField( entities, index, "spawnscript", source.spawn, true ) ||
					 !MatchPostDeathDonorField( entities, index, "angerscript", source.anger, true ) ||
					 !MatchPostDeathDonorField( entities, index, "parm1", source.firstGoal ) ||
					 !MatchPostDeathDonorField( entities, index, "parm2", source.secondGoal ) ||
					 !entities.Scalar( index, "parm3", patrolDelay, found ) || found != patrol ||
					 ( patrol && patrolDelay != float( source.delayMilliseconds ) ) ) {
					common->Warning( "jkxQ3Convert: cannot export Post st_death donor %d (source contract)", index );
					return false;
				}
				if ( source.spawn[ 0 ] != '\0' ) {
					const char *stem  = patrol ? "post_death_patrol" : "post_death_nearest";
					bool	   &bound = patrol ? donorPatrolBound : donorNearestBound;
					idStr::snPrintf( runner.sourceScript, sizeof( runner.sourceScript ), "scripts/kejim_post/%s.ibi",
									 source.spawn );
					if ( !BindEncounterActorScript( assets, runner.sourceScript, stem, bound, bytes, translated, work,
													runners, NULL, patrol ) ) {
						return false;
					}
					idStr::snPrintf( runner.actorSpawnFunction, sizeof( runner.actorSpawnFunction ), "icarus_%s",
									 stem );
				}
				if ( source.anger[ 0 ] != '\0' ) {
					const char *stem = imperial ? "post_death_inspect"
												: ( index == 784 ? "post_death_attack_kyle" : "post_death_attack_jan" );
					bool	   &bound =
						imperial ? donorInspectBound : ( index == 784 ? donorAttackKyleBound : donorAttackJanBound );
					const idStr path = idStr( "scripts/kejim_post/" ) + source.anger + ".ibi";
					if ( !BindEncounterActorScript( assets, path.c_str( ), stem, bound, bytes, translated, work,
													runners ) ) {
						return false;
					}
					idStr::snPrintf( runner.actorAngerFunction, sizeof( runner.actorAngerFunction ), "icarus_%s",
									 stem );
				}
				if ( patrol ) {
					runner.actorSpawnPatrol = true;
					idStr::Copynz( runner.actorNavParameter, source.firstGoal, sizeof( runner.actorNavParameter ) );
					idStr::Copynz( runner.actorSecondNavParameter, source.secondGoal,
								   sizeof( runner.actorSecondNavParameter ) );
					runner.numericParmCount	 = 3;
					runner.numericParms[ 2 ] = source.delayMilliseconds;
				}
				idStr::Copynz( runner.scriptTargetName, source.alias, sizeof( runner.scriptTargetName ) );
				idStr::Copynz( runner.relayTarget, "st_death", sizeof( runner.relayTarget ) );
				idStr::Copynz( runner.actorSpawnDef, imperial ? "default_imperial" : "stormtrooper",
							   sizeof( runner.actorSpawnDef ) );
				runner.actorSpawnOnStart = source.target[ 0 ] == '\0';
				runner.actorSpawnCombat	 = true;
				runners.entries.Append( runner );
				continue;
			}
			if ( alarmExtra ) {
				const bool	officer = imperial;
				const char *source	= officer ? "console" : "2_point_patrol";
				const char *stem	= officer ? "post_alarm_extra_console" : "post_alarm_extra_patrol";
				bool	   &bound	= officer ? postAlarmConsoleBound : postAlarmPatrolBound;
				float		patrolDelay;
				if ( !haveGuardAssets || !hasRunnerOrigin || flags != ( officer ? 1 : 0 ) || count != 1 ||
					 runner.wait != 0 || runner.delay != 0 || callback[ 0 ] != '\0' ||
					 entities.Entity( index )->pairCount != ( officer ? 9 : 11 ) ||
					 !entities.Scalar( index, "angle", runner.actorYaw, found ) || !found ||
					 !MatchPostDeathDonorField( entities, index, "spawnscript", source, true ) ||
					 !MatchPostDeathDonorField( entities, index, "angerscript", "alert_security", true ) ||
					 !RunnerText( entities, index, "NPC_targetname", runner.scriptTargetName,
								  sizeof( runner.scriptTargetName ) ) ||
					 runner.scriptTargetName[ 0 ] == '\0' ||
					 !RunnerText( entities, index, "parm5", runner.actorFifthNavParameter,
								  sizeof( runner.actorFifthNavParameter ) ) ||
					 runner.actorFifthNavParameter[ 0 ] == '\0' ||
					 ( officer && fileSystem->ReadFile( "def/base_security.def", NULL ) <= 0 ) ||
					 ( !officer &&
					   ( !RunnerText( entities, index, "parm1", runner.actorNavParameter,
									  sizeof( runner.actorNavParameter ) ) ||
						 !RunnerText( entities, index, "parm2", runner.actorSecondNavParameter,
									  sizeof( runner.actorSecondNavParameter ) ) ||
						 runner.actorNavParameter[ 0 ] == '\0' || runner.actorSecondNavParameter[ 0 ] == '\0' ||
						 !entities.Scalar( index, "parm3", patrolDelay, found ) || !found || patrolDelay < 0 ||
						 patrolDelay > 600000 || patrolDelay != float( int( patrolDelay ) ) ) ) ) {
					common->Warning( "jkxQ3Convert: cannot export Post alternate alarm actor %d", index );
					return false;
				}
				idStr::snPrintf( runner.sourceScript, sizeof( runner.sourceScript ), "scripts/kejim_post/%s.ibi",
								 source );
				if ( !BindEncounterActorScript( assets, runner.sourceScript, stem, bound, bytes, translated, work,
												runners, NULL, !officer ) ||
					 !BindEncounterActorScript( assets, "scripts/kejim_post/alert_security.ibi",
												"post_alarm_extra_anger", postAlarmGuardAngerBound, bytes, translated,
												work, runners ) ) {
					return false;
				}
				idStr::snPrintf( runner.actorSpawnFunction, sizeof( runner.actorSpawnFunction ), "icarus_%s", stem );
				idStr::Copynz( runner.actorAngerFunction, "icarus_post_alarm_extra_anger",
							   sizeof( runner.actorAngerFunction ) );
				idStr::Copynz( runner.actorSpawnDef, officer ? "base_security_officer" : "stormtrooper",
							   sizeof( runner.actorSpawnDef ) );
				if ( !officer ) {
					runner.numericParmCount	 = 3;
					runner.numericParms[ 2 ] = int( patrolDelay );
				}
				runner.actorSpawnCombat		  = true;
				runner.actorSpawnPatrol		  = !officer;
				runner.actorSpawnRemovalAlias = true;
				runners.entries.Append( runner );
				continue;
			}
			if ( coreTroop != NULL ) {
				const postCoreTroop_t &source	   = *coreTroop;
				const bool			   officer	   = source.secondGoal != NULL;
				const char			  *spawnScript = officer ? "generic_go2" : "generic_go";
				const int			   pairCount   = officer ? 10 : ( source.flags != 0 ? 8 : 7 );
				const int			   delaySlot   = officer ? 2 : 1;
				float				   patrolDelay;
				if ( !haveGuardAssets || classname == NULL ||
					 !entities.Equal( *classname, officer ? "NPC_Imperial" : "NPC_Stormtrooper" ) ||
					 flags != source.flags || count != 1 || runner.wait != 0 || runner.delay != 0 ||
					 callback[ 0 ] != '\0' || runner.scriptTargetName[ 0 ] != '\0' ||
					 entities.Entity( index )->pairCount != pairCount || !hasRunnerOrigin ||
					 !entities.Scalar( index, "angle", runner.actorYaw, found ) || !found ||
					 !MatchPostDeathDonorField( entities, index, "spawnscript", spawnScript, true ) ||
					 !MatchPostDeathDonorField( entities, index, "message", officer ? "goodie" : "" ) ||
					 !MatchPostDeathDonorField( entities, index, "parm1", source.firstGoal ) ||
					 ( officer && !MatchPostDeathDonorField( entities, index, "parm2", source.secondGoal ) ) ||
					 !entities.Scalar( index, officer ? "parm3" : "parm2", patrolDelay, found ) || !found ||
					 patrolDelay != float( source.delayMilliseconds ) ) {
					common->Warning(
						"jkxQ3Convert: cannot export Post core reinforcement %d (source contract or assets)", index );
					return false;
				}
				if ( officer && ( fileSystem->ReadFile( "def/post_booth.def", NULL ) <= 0 ||
								  fileSystem->ReadFile( "def/base_security.def", NULL ) <= 0 ||
								  fileSystem->ReadFile( "models/jk2/base_security_officer.md5mesh", NULL ) <= 0 ) ) {
					common->Warning(
						"jkxQ3Convert: Post core officer 181 needs the E-11 officer and supply key bundle" );
					return false;
				}
				const char *stem  = officer ? "post_core_officer" : "post_core_trooper";
				bool	   &bound = officer ? postCoreOfficerBound : postCoreTrooperBound;
				idStr::snPrintf( runner.sourceScript, sizeof( runner.sourceScript ), "scripts/kejim_post/%s.ibi",
								 spawnScript );
				if ( !BindEncounterActorScript( assets, runner.sourceScript, stem, bound, bytes, translated, work,
												runners ) ) {
					return false;
				}
				idStr::snPrintf( runner.actorSpawnFunction, sizeof( runner.actorSpawnFunction ), "icarus_%s", stem );
				idStr::Copynz( runner.actorSpawnDef, officer ? "post_booth_officer" : "stormtrooper",
							   sizeof( runner.actorSpawnDef ) );
				idStr::Copynz( runner.actorNavParameter, source.firstGoal, sizeof( runner.actorNavParameter ) );
				if ( officer ) {
					idStr::Copynz( runner.actorSecondNavParameter, source.secondGoal,
								   sizeof( runner.actorSecondNavParameter ) );
				}
				runner.numericParmCount			 = delaySlot + 1;
				runner.numericParms[ delaySlot ] = source.delayMilliseconds;
				runner.excludedSkills			 = source.flags >> 8;
				runner.actorSpawnCombat			 = true;
				runners.entries.Append( runner );
				continue;
			}
			if ( walkwayTrooper ) {
				const bool	fuelTrooper = guard->GetBool( "special" );
				const char *alias		= fuelTrooper ? "fuel_dead" : "ww1_troop1";
				const char *scriptName	= fuelTrooper ? "stand_shoot_silent" : "stand_shoot_burst_silent";
				const char *stem		= fuelTrooper ? "post_walkway_fuel_trooper" : "post_walkway_trooper";
				float		aim			= 0.0f;
				if ( !haveGuardAssets || flags != 0 || count != 1 || runner.wait != 0 || runner.delay != 0 ||
					 callback[ 0 ] != '\0' || runner.scriptTargetName[ 0 ] != '\0' ||
					 entities.Entity( index )->pairCount != ( fuelTrooper ? 6 : 7 ) || !hasRunnerOrigin ||
					 !entities.Scalar( index, "angle", runner.actorYaw, found ) || !found ||
					 runner.actorYaw != ( fuelTrooper ? 360 : 315 ) || !entities.Scalar( index, "parm1", aim, found ) ||
					 found == fuelTrooper || aim != ( fuelTrooper ? 0 : 5 ) ||
					 !MatchPostDeathDonorField( entities, index, "NPC_targetname", alias ) ||
					 !MatchPostDeathDonorField( entities, index, "spawnscript", scriptName, true ) ) {
					common->Warning( "jkxQ3Convert: cannot export Post walkway trooper %d (source contract or assets)",
									 index );
					return false;
				}
				bool bound = false;
				idStr::snPrintf( runner.sourceScript, sizeof( runner.sourceScript ), "scripts/kejim_post/%s.ibi",
								 scriptName );
				if ( !BindEncounterActorScript( assets, runner.sourceScript, stem, bound, bytes, translated, work,
												runners ) ) {
					return false;
				}
				idStr::snPrintf( runner.actorSpawnFunction, sizeof( runner.actorSpawnFunction ), "icarus_%s", stem );
				idStr::Copynz( runner.actorSpawnDef, "stormtrooper", sizeof( runner.actorSpawnDef ) );
				idStr::Copynz( runner.scriptTargetName, alias, sizeof( runner.scriptTargetName ) );
				if ( !fuelTrooper ) {
					runner.numericParmCount	 = 1;
					runner.numericParms[ 0 ] = int( aim );
				}
				runner.actorSpawnCombat		  = true;
				runner.actorSpawnRemovalAlias = true;
				runners.entries.Append( runner );
				continue;
			}
			if ( towerWave ) {
				const bool	officer			 = imperial;
				const float expectedYaw		 = officer ? 200.0f : 90.0f;
				const char *spawnScript		 = officer ? "stand_shoot_silent" : "generic_go2_silent";
				const char *secondGoal		 = guard->GetString( "goal" );
				const int	waitMilliseconds = guard->GetInt( "wait" );
				float		wait			 = 0.0f;
				if ( !haveGuardAssets || classname == NULL ||
					 !entities.Equal( *classname, officer ? "NPC_Imperial" : "NPC_Stormtrooper" ) ||
					 flags != ( officer ? 1 : 0 ) || count != 1 || runner.wait != 0 || runner.delay != 0 ||
					 callback[ 0 ] != '\0' || runner.scriptTargetName[ 0 ] != '\0' ||
					 entities.Entity( index )->pairCount != ( officer ? 7 : 8 ) || !hasRunnerOrigin ||
					 !entities.Scalar( index, "angle", runner.actorYaw, found ) || !found ||
					 runner.actorYaw != expectedYaw ||
					 !MatchPostDeathDonorField( entities, index, "spawnscript", spawnScript, true ) ||
					 !MatchPostDeathDonorField( entities, index, "message", officer ? "goodie" : "" ) ||
					 !MatchPostDeathDonorField( entities, index, "parm1", officer ? "" : "st_patrol12" ) ||
					 !MatchPostDeathDonorField( entities, index, "parm2", officer ? "" : secondGoal ) ||
					 !entities.Scalar( index, "parm3", wait, found ) || found == officer ||
					 ( !officer && wait != float( waitMilliseconds ) ) ) {
					common->Warning(
						"jkxQ3Convert: cannot export Post tower reinforcement %d (source contract or guard assets)",
						index );
					return false;
				}
				if ( officer && ( fileSystem->ReadFile( "def/post_booth.def", NULL ) <= 0 ||
								  fileSystem->ReadFile( "def/base_security.def", NULL ) <= 0 ||
								  fileSystem->ReadFile( "models/jk2/base_security_officer.md5mesh", NULL ) <= 0 ) ) {
					common->Warning(
						"jkxQ3Convert: Post tower reinforcement 137 needs the E-11 officer and supply key bundle" );
					return false;
				}
				const char *stem  = officer ? "post_tower_wave_officer" : "post_tower_wave_trooper";
				bool	   &bound = officer ? towerOfficerBound : towerTrooperBound;
				idStr::snPrintf( runner.sourceScript, sizeof( runner.sourceScript ), "scripts/kejim_post/%s.ibi",
								 spawnScript );
				if ( !BindEncounterActorScript( assets, runner.sourceScript, stem, bound, bytes, translated, work,
												runners ) ) {
					return false;
				}
				idStr::snPrintf( runner.actorSpawnFunction, sizeof( runner.actorSpawnFunction ), "icarus_%s", stem );
				// The same retail officer archetype already drops the supply key in the booth encounter.
				idStr::Copynz( runner.actorSpawnDef, officer ? "post_booth_officer" : "stormtrooper",
							   sizeof( runner.actorSpawnDef ) );
				if ( !officer ) {
					idStr::Copynz( runner.actorNavParameter, "st_patrol12", sizeof( runner.actorNavParameter ) );
					idStr::Copynz( runner.actorSecondNavParameter, secondGoal,
								   sizeof( runner.actorSecondNavParameter ) );
					runner.numericParmCount	 = 3;
					runner.numericParms[ 2 ] = waitMilliseconds;
				}
				runner.actorSpawnCombat = true;
				runners.entries.Append( runner );
				continue;
			}
			if ( upperGuard ) {
				if ( !haveGuardAssets ) {
					common->Warning( "jkxQ3Convert: deferred Post upper guard %d (missing guard assets)", index );
					continue;
				}
				const int			  expectedFlags	   = guard->GetInt( "flags" );
				const char			 *goal			   = guard->GetString( "goal" );
				const int			  waitMilliseconds = guard->GetInt( "wait" );
				const entityString_t *spawn			   = entities.Find( index, "spawnscript" );
				const entityString_t *parm1			   = entities.Find( index, "parm1" );
				float				  wait			   = 0.0f;
				if ( flags != expectedFlags || runner.wait != 0 || runner.delay != 0 || count != 1 ||
					 callback[ 0 ] != '\0' || runner.scriptTargetName[ 0 ] != '\0' || guardTarget != NULL ||
					 entities.Entity( index )->pairCount != ( expectedFlags != 0 ? 7 : 6 ) || !hasRunnerOrigin ||
					 entities.Find( index, "angle" ) != NULL || entities.Find( index, "angles" ) != NULL ||
					 spawn == NULL || !entities.Equal( *spawn, "kejim_post/generic_go_silent_nearest" ) ||
					 parm1 == NULL || !entities.Equal( *parm1, goal ) ||
					 !entities.Scalar( index, "parm2", wait, found ) || !found || wait != float( waitMilliseconds ) ) {
					common->Warning( "jkxQ3Convert: cannot export Post upper guard %d (source contract)", index );
					return false;
				}
				const char *path = "scripts/kejim_post/generic_go_silent_nearest.ibi";
				if ( !BindEncounterActorScript( assets, path, "post_upper_guard", upperGuardBound, bytes, translated,
												work, runners ) ) {
					return false;
				}
				idStr::Copynz( runner.actorSpawnDef, "stormtrooper", sizeof( runner.actorSpawnDef ) );
				idStr::Copynz( runner.sourceScript, path, sizeof( runner.sourceScript ) );
				idStr::Copynz( runner.actorSpawnFunction, "icarus_post_upper_guard",
							   sizeof( runner.actorSpawnFunction ) );
				idStr::Copynz( runner.actorNavParameter, goal, sizeof( runner.actorNavParameter ) );
				runner.numericParmCount	 = 2;
				runner.numericParms[ 1 ] = waitMilliseconds;
				runner.excludedSkills	 = expectedFlags >> 8;
				runner.actorYaw			 = 0.0f;
				runner.actorSpawnCombat	 = true;
				runners.entries.Append( runner );
				continue;
			}
			if ( generatorGuard ) {
				const entityString_t *alias	   = entities.Find( index, "NPC_targetname" );
				const bool			  scripted = alias != NULL;
				// Raven's first NPC_Imperial flag selects the E-11 variant.
				constexpr int imperialBlaster = 1;
				if ( !haveGuardAssets || flags != ( imperial ? imperialBlaster : 0 ) || count != 1 ||
					 runner.wait != 0 || runner.delay != 0 || callback[ 0 ] != '\0' ||
					 runner.scriptTargetName[ 0 ] != '\0' || !hasRunnerOrigin ||
					 !entities.Scalar( index, "angle", runner.actorYaw, found ) ||
					 ( imperial && ( !scripted || !entities.Equal( *alias, "gen_imp" ) ||
									 !MatchPostDeathDonorField( entities, index, "message", "goodie" ) ||
									 fileSystem->ReadFile( "def/post_booth.def", NULL ) <= 0 ) ) ||
					 ( scripted && !imperial && !entities.Equal( *alias, "gen1" ) &&
					   !entities.Equal( *alias, "gen2" ) ) ) {
					common->Warning( "jkxQ3Convert: deferred Post generator guard %d (source contract or assets)",
									 index );
					continue;
				}
				if ( scripted ) {
					const char *path = "scripts/kejim_post/anger_generator.ibi";
					const char *stem = "post_generator_anger";
					if ( !MatchPostDeathDonorField( entities, index, "angerscript", "kejim_post/anger_generator" ) ||
						 !MatchPostDeathDonorField( entities, index, "deathscript", "kejim_post/anger_generator" ) ||
						 !entities.CopyString( *alias, runner.scriptTargetName, sizeof( runner.scriptTargetName ) ) ||
						 !BindEncounterActorScript( assets, path, stem, generatorAngerBound, bytes, translated, work,
													runners ) ) {
						common->Warning( "jkxQ3Convert: cannot bind Post generator guard %d callbacks", index );
						return false;
					}
					idStr::snPrintf( runner.actorAngerFunction, sizeof( runner.actorAngerFunction ), "icarus_%s",
									 stem );
					idStr::Copynz( runner.actorDeathFunction, runner.actorAngerFunction,
								   sizeof( runner.actorDeathFunction ) );
				}
				idStr::Copynz( runner.actorSpawnDef, imperial ? "post_booth_officer" : "stormtrooper",
							   sizeof( runner.actorSpawnDef ) );
				runner.actorSpawnCombat = true;
				runner.actorSpawnRemovalAlias = scripted;
				runners.entries.Append( runner );
				continue;
			}
			if ( warehouseGuard ) {
				const entityString_t *anger	   = entities.Find( index, "angerscript" );
				const bool			  scripted = guard->GetBool( "special" );
				if ( !haveGuardAssets || flags != 0 || runner.wait != 0 || runner.delay != 0 || count != 1 ||
					 callback[ 0 ] != '\0' || entities.Find( index, "origin" ) == NULL ||
					 entities.Entity( index )->pairCount != 5 ||
					 ( scripted ? anger == NULL || !entities.Equal( *anger, "kejim_post/run_anger_warehouse" )
								: anger != NULL ) ||
					 !entities.Scalar( index, "angle", runner.actorYaw, found ) || !found ) {
					common->Warning( "jkxQ3Convert: deferred Post warehouse guard %d (source contract or assets)",
									 index );
					continue;
				}
				if ( scripted ) {
					if ( !BindEncounterActorScript( assets, "scripts/kejim_post/run_anger_warehouse.ibi",
													"post_warehouse_anger", warehouseAngerBound, bytes, translated,
													work, runners ) ) {
						return false;
					}
					idStr::Copynz( runner.actorAngerFunction, "icarus_post_warehouse_anger",
								   sizeof( runner.actorAngerFunction ) );
				}
				idStr::Copynz( runner.actorSpawnDef, "stormtrooper", sizeof( runner.actorSpawnDef ) );
				runner.actorSpawnCombat = true;
				runners.entries.Append( runner );
				continue;
			}
			if ( fieldRunner || turretRunner || catwalkGuard ) {
				actorScriptBinding_t *spawnBinding = profiles.Encounter( guard->GetString( "spawn" ) );
				actorScriptBinding_t *useBinding   = profiles.Encounter( guard->GetString( "use" ) );
				if ( !spawnBinding || !useBinding ) {
					return ( *guardBinding )->Error( "missing encounter callback" );
				}
				const idStr			  spawnPath		= spawnBinding->RetailScript( );
				const idStr			  usePath		= useBinding->RetailScript( );
				const char			 *goal			= guard->GetString( "goal" );
				const char			 *alias			= guard->GetString( "alias" );
				const entityString_t *pain			= entities.Find( index, "painscript" );
				const entityString_t *authoredSpawn = entities.Find( index, "spawnscript" );
				const entityString_t *authoredGoal	= entities.Find( index, "parm1" );
				if ( !haveGuardAssets || flags != 0 || runner.wait != 0 || runner.delay != 0 || count != 1 ||
					 entities.Entity( index )->pairCount != ( catwalkGuard ? 7 : ( turretRunner ? 9 : 8 ) ) ||
					 authoredSpawn == NULL || !entities.Equal( *authoredSpawn, spawnPath ) ||
					 ( catwalkGuard ? authoredGoal != NULL
									: authoredGoal == NULL || !entities.Equal( *authoredGoal, goal ) ) ||
					 strcmp( callback, usePath ) != 0 ||
					 ( turretRunner && ( pain == NULL || !entities.Equal( *pain, usePath ) ) ) ||
					 !RunnerText( entities, index, "NPC_targetname", runner.scriptTargetName,
								  sizeof( runner.scriptTargetName ) ) ||
					 strcmp( runner.scriptTargetName, alias ) != 0 ||
					 !entities.Scalar( index, "angle", runner.actorYaw, found ) || !found ) {
					common->Warning(
						"jkxQ3Convert: cannot export Base scripted encounter guard %d (source contract or assets)",
						index );
					return false;
				}
				if ( !BindEncounterActorScript( assets, spawnBinding->path, spawnBinding->stem, spawnBinding->bound,
												bytes, translated, work, runners ) ||
					 !BindEncounterActorScript( assets, useBinding->path, useBinding->stem, useBinding->bound, bytes,
												translated, work, runners ) ) {
					return false;
				}
				idStr::Copynz( runner.actorSpawnDef, "stormtrooper", sizeof( runner.actorSpawnDef ) );
				idStr::Copynz( runner.sourceScript, spawnBinding->path, sizeof( runner.sourceScript ) );
				idStr::snPrintf( runner.actorSpawnFunction, sizeof( runner.actorSpawnFunction ), "icarus_%s",
								 spawnBinding->stem );
				idStr::snPrintf( runner.actorUseFunction, sizeof( runner.actorUseFunction ), "icarus_%s",
								 useBinding->stem );
				runner.actorUseOnPain = turretRunner;
				idStr::Copynz( runner.actorNavParameter, goal, sizeof( runner.actorNavParameter ) );
				runner.actorSpawnCombat = true;
				runners.entries.Append( runner );
				if ( turretRunner ) {
					++turretRunnerCount;
				} else if ( catwalkGuard ) {
					++coolantGuardCount;
				} else {
					++fieldRunnerCount;
				}
				continue;
			}
			if ( elevatorGuard ) {
				actorScriptBinding_t *spawnBinding = profiles.Encounter( guard->GetString( "spawn" ) );

				const int			  expectedFlags = guard->GetInt( "flags" );
				const entityString_t *sourceSpawn	= entities.Find( index, "spawnscript" );
				if ( !spawnBinding || !haveGuardAssets || flags != expectedFlags || count != 1 || runner.wait != 0 ||
					 runner.delay != 0 || callback[ 0 ] != '\0' || entities.Find( index, "origin" ) == NULL ||
					 entities.Entity( index )->pairCount != ( expectedFlags != 0 ? 6 : 5 ) || sourceSpawn == NULL ||
					 !entities.Equal( *sourceSpawn, spawnBinding->RetailScript( ) ) ||
					 !entities.Scalar( index, "angle", runner.actorYaw, found ) || !found ) {
					common->Warning( "jkxQ3Convert: cannot export Base elevator guard %d (source contract or assets)",
									 index );
					return false;
				}
				const char *spawnPath = spawnBinding->path;
				const char *spawnStem = spawnBinding->stem;
				if ( !BindEncounterActorScript( assets, spawnPath, spawnStem, spawnBinding->bound, bytes, translated,
												work, runners ) ) {
					return false;
				}
				idStr::Copynz( runner.actorSpawnDef, "stormtrooper", sizeof( runner.actorSpawnDef ) );
				idStr::Copynz( runner.sourceScript, spawnPath, sizeof( runner.sourceScript ) );
				idStr::snPrintf( runner.actorSpawnFunction, sizeof( runner.actorSpawnFunction ), "icarus_%s",
								 spawnStem );
				runner.actorSpawnCombat = true;
				runner.excludedSkills	= expectedFlags >> 8;
				runners.entries.Append( runner );
				++elevatorGuardCount;
				continue;
			}
			if ( cutterGuard ) {
				actorScriptBinding_t *spawnBinding = profiles.Encounter( guard->GetString( "spawn" ) );

				const int			  sourceFlags = guard->GetInt( "flags" );
				const entityString_t *spawn		  = entities.Find( index, "spawnscript" );
				if ( !spawnBinding || !haveGuardAssets || flags != sourceFlags || count != 1 || runner.wait != 0 ||
					 runner.delay != 0 || entities.Entity( index )->pairCount != ( sourceFlags == 0 ? 4 : 5 ) ||
					 spawn == NULL || !entities.Equal( *spawn, spawnBinding->RetailScript( ) ) ||
					 entities.Find( index, "origin" ) == NULL ) {
					common->Warning( "jkxQ3Convert: cannot export Base cutter guard %d", index );
					return false;
				}
				if ( !BindEncounterActorScript( assets, spawnBinding->path, spawnBinding->stem, spawnBinding->bound,
												bytes, translated, work, runners ) ) {
					return false;
				}
				idStr::Copynz( runner.actorSpawnDef, "stormtrooper", sizeof( runner.actorSpawnDef ) );
				idStr::Copynz( runner.sourceScript, spawnBinding->path, sizeof( runner.sourceScript ) );
				idStr::snPrintf( runner.actorSpawnFunction, sizeof( runner.actorSpawnFunction ), "icarus_%s",
								 spawnBinding->stem );
				runner.actorSpawnCombat = true;
				runner.excludedSkills	= sourceFlags >> 8;
				runners.entries.Append( runner );
				++cutterGuardCount;
				continue;
			}
			if ( crystalGuard || podGuard || coolantGuard ) {
				// Raven reserves bits 8 through 10 for the three difficulty exclusions.
				const int difficultyShift = 8;
				const int difficultyMask  = 7 << difficultyShift;
				const int sourceFlags	  = static_cast<int>( flags );
				if ( !haveGuardAssets || ( sourceFlags & ~difficultyMask ) != 0 ||
					 ( podOfficer && fileSystem->ReadFile( "def/base_security.def", NULL ) <= 0 ) ||
					 entities.Entity( index )->pairCount != ( entities.Find( index, "spawnflags" ) != NULL ? 5 : 4 ) ||
					 !entities.Scalar( index, "angle", runner.actorYaw, found ) || !found ) {
					common->Warning(
						"jkxQ3Convert: cannot export Base encounter guard %d (missing assets or unsupported fields)",
						index );
					return false;
				}
				idStr::Copynz( runner.actorSpawnDef, podOfficer ? "base_security_officer" : "stormtrooper",
							   sizeof( runner.actorSpawnDef ) );
				runner.actorSpawnCombat			= true;
				runner.excludedSkills			= sourceFlags >> difficultyShift;
				runners.entries.Append( runner );
				if ( podGuard ) {
					++podGuardCount;
				} else if ( coolantGuard ) {
					++coolantGuardCount;
				} else {
					++crystalGuardCount;
				}
				continue;
			}
			if ( labMiner ) {
				const char *spawnPath =
					guard->GetBool( "special" ) ? "kejim_base/ambush_crouch" : "kejim_base/ambush_stand";
				const entityString_t *authoredSpawn = entities.Find( index, "spawnscript" );
				if ( !haveGuardAssets || fileSystem->ReadFile( "def/base_lab_miners.def", NULL ) <= 0 ||
					 fileSystem->ReadFile( "models/jk2/base_miner_grip.md5anim", NULL ) <= 0 || flags != 32 ||
					 runner.delay != 0 || runner.wait != 0 || callback[ 0 ] != '\0' || authoredSpawn == NULL ||
					 !entities.Equal( *authoredSpawn, spawnPath ) || !hasRunnerOrigin ||
					 !entities.Scalar( index, "angle", runner.actorYaw, found ) || !found ||
					 runner.actorYaw != guard->GetInt( "yaw" ) ||
					 !RunnerText( entities, index, "NPC_targetname", runner.scriptTargetName,
								  sizeof( runner.scriptTargetName ) ) ) {
					common->Warning(
						"jkxQ3Convert: cannot export Base lab miner %d (missing assets or unsupported fields)", index );
					return false;
				}
				runner.actorSpawnCombat = true;
				idStr::Copynz( runner.actorSpawnDef, "base_lab_miner", sizeof( runner.actorSpawnDef ) );
				idStr::snPrintf( runner.sourceScript, sizeof( runner.sourceScript ), "scripts/%s.ibi", spawnPath );
				runners.entries.Append( runner );
				continue;
			}
			if ( baseAmbushGuard ) {
				const char *spawnScript = baseAmbushCrouched ? "kejim_base/ambush_crouch2" : "kejim_base/ambush_stand";
				const entityString_t *authoredSpawn = entities.Find( index, "spawnscript" );
				float				  parm1			= 0.0f;
				if ( !haveGuardAssets || flags != 0 || runner.targetName[ 0 ] != '\0' ||
					 runner.scriptTargetName[ 0 ] != '\0' || callback[ 0 ] != '\0' || runner.wait != 0 ||
					 runner.delay != 0 || entities.Find( index, "origin" ) == NULL || authoredSpawn == NULL ||
					 !entities.Equal( *authoredSpawn, spawnScript ) ||
					 !RunnerText( entities, index, "NPC_targetname", runner.scriptTargetName,
								  sizeof( runner.scriptTargetName ) ) ||
					 !entities.Scalar( index, "angle", runner.actorYaw, found ) ||
					 !entities.Scalar( index, "parm1", parm1, found ) || ( found && parm1 != 7000.0f ) ||
					 ( baseAmbushCrouched &&
					   ( fileSystem->ReadFile( "models/jk2/stormtrooper_crouch_idle.md5anim", NULL ) <= 0 ||
						 fileSystem->ReadFile( "models/jk2/stormtrooper_crouch_walk.md5anim", NULL ) <= 0 ) ) ) {
					common->Warning(
						"jkxQ3Convert: deferred Base ambush guard %d (missing assets or unsupported fields)", index );
					continue;
				}
				runner.actorKind		  = MAP_ACTOR_BASE_AMBUSH_GUARD;
				runner.actorInitialCrouch = baseAmbushCrouched;
				runner.actorSpawnParm1	  = int( parm1 );
				idStr::snPrintf( runner.sourceScript, sizeof( runner.sourceScript ), "scripts/%s.ibi", spawnScript );
				runners.entries.Append( runner );
				++baseAmbushGuardCount;
				continue;
			}
			if ( postSquad ) {
				constexpr int difficultyMask = 256 | 512 | 1024;
				char		  spawnScript[ 128 ];
				if ( !haveGuardAssets || !hasRunnerOrigin || ( int( flags ) & ~difficultyMask ) != 0 || count != 1 ||
					 runner.delay != 0 || runner.wait != 0 || callback[ 0 ] != '\0' ||
					 entities.Find( index, "angerscript" ) != NULL || entities.Find( index, "deathscript" ) != NULL ||
					 !entities.Scalar( index, "angle", runner.actorYaw, found ) ||
					 !RunnerText( entities, index, "NPC_targetname", runner.scriptTargetName,
								  sizeof( runner.scriptTargetName ) ) ||
					 !RunnerText( entities, index, "spawnscript", spawnScript, sizeof( spawnScript ) ) ) {
					common->Warning( "jkxQ3Convert: unsupported Post humanoid %d for target %s", index,
									 runner.targetName );
					continue;
				}
				if ( spawnScript[ 0 ] != '\0' ) {
					int binding = 0;
					while ( binding < profiles.squad.Num( ) &&
							idStr::Icmp( spawnScript, profiles.squad[ binding ].path ) ) {
						++binding;
					}
					if ( binding == profiles.squad.Num( ) ) {
						common->Warning( "jkxQ3Convert: unsupported Post squad script '%s' on entity %d for target %s",
										 spawnScript, index, runner.targetName );
						continue;
					}
					actorScriptBinding_t &script = profiles.squad[ binding ];
					idStr::snPrintf( runner.sourceScript, sizeof( runner.sourceScript ), "scripts/%s.ibi",
									 script.path );
					campaignSoundContext_t sounds = { assets, sceneStem, runners.sounds };
					if ( !BindEncounterActorScript( assets, runner.sourceScript, script.stem, script.bound, bytes,
													translated, work, runners, &sounds ) ) {
						return false;
					}
					idStr::snPrintf( runner.actorSpawnFunction, sizeof( runner.actorSpawnFunction ), "icarus_%s",
									 script.stem );
					if ( script.navWait && ( !RunnerText( entities, index, "parm1", runner.actorNavParameter,
														  sizeof( runner.actorNavParameter ) ) ||
											 runner.actorNavParameter[ 0 ] == '\0' ) ) {
						return false;
					}
					if ( script.navWait || script.aim ) {
						const int slot = script.navWait ? 1 : 0;
						float	  value;
						if ( !entities.Scalar( index, script.navWait ? "parm2" : "parm1", value, found ) || !found ||
							 value < 0.0f || value > 600000.0f || value != float( int( value ) ) ) {
							return false;
						}
						runner.numericParmCount		= slot + 1;
						runner.numericParms[ slot ] = int( value );
					}
				}
				idStr::Copynz( runner.actorSpawnDef, imperial ? "default_imperial" : "stormtrooper",
							   sizeof( runner.actorSpawnDef ) );
				runner.actorSpawnCombat		  = true;
				runner.actorSpawnRemovalAlias = runner.scriptTargetName[ 0 ] != '\0';
				runner.excludedSkills		  = ( int( flags ) & difficultyMask ) >> 8;
				runners.entries.Append( runner );
				continue;
			}

			const entityString_t *angerScript = entities.Find( index, "angerscript" );
			const entityString_t *deathScript = entities.Find( index, "deathscript" );
			if ( !haveGuardAssets || flags != 0 || runner.targetName[ 0 ] != '\0' ||
				 runner.scriptTargetName[ 0 ] != '\0' || callback[ 0 ] != '\0' || runner.wait != 0 ||
				 runner.delay != 0 || entities.Find( index, "origin" ) == NULL ||
				 entities.Find( index, "spawnscript" ) != NULL || angerScript == NULL ||
				 !entities.Equal( *angerScript, "kejim_post/attack_kyle2" ) || deathScript == NULL ||
				 !entities.Equal( *deathScript, "kejim_post/attack_kyle2" ) ||
				 !RunnerText( entities, index, "NPC_targetname", runner.scriptTargetName,
							  sizeof( runner.scriptTargetName ) ) ||
				 !entities.Scalar( index, "angle", runner.actorYaw, found ) ) {
				common->Warning(
					"jkxQ3Convert: deferred shuttle guard %d (missing skeletal assets or unsupported fields)", index );
				continue;
			}
			runner.actorKind = MAP_ACTOR_STORMTROOPER;
			runners.entries.Append( runner );
			++shuttleGuardCount;
			continue;
		}
		if ( walkwayKyle ) {
			const char *alias = "ww_fake_kyle";
			const char *path  = "scripts/kejim_post/invincible.ibi";
			if ( flags != 96 || count != 1 || runner.delay != 0 || runner.wait != 0 || callback[ 0 ] != '\0' ||
				 runner.scriptTargetName[ 0 ] != '\0' || entities.Entity( index )->pairCount != 7 || !hasRunnerOrigin ||
				 !MatchPostDeathDonorField( entities, index, "spawnscript", "invincible", true ) ||
				 !RunnerText( entities, index, "NPC_targetname", runner.scriptTargetName,
							  sizeof( runner.scriptTargetName ) ) ||
				 strcmp( runner.scriptTargetName, alias ) != 0 ||
				 !entities.Scalar( index, "angle", runner.actorYaw, found ) || !found || runner.actorYaw != 360 ) {
				common->Warning( "jkxQ3Convert: invalid Post walkway cinematic Kyle %d", index );
				return false;
			}
			if ( fileSystem->ReadFile( "def/cinematic2_actors.def", NULL ) <= 0 ||
				 fileSystem->ReadFile( "models/jk2/cinematic2_kyle.md5mesh", NULL ) <= 0 ) {
				common->Warning( "jkxQ3Convert: deferred Post walkway Kyle (export jk2-cinematic2-actors first)" );
				continue;
			}
			assetReference_t	reference;
			icarusView_t		view;
			icarusInstruction_t instruction;
			icarusMember_t		field;
			icarusMember_t		value;
			icarusTranslation_t result = { };
			translated.Clear( false );
			if ( !assets.Find( path, reference ) || !assets.Read( reference, bytes, 128u ) ||
				 !view.Open( bytes.Ptr( ), bytes.Num( ) ) || view.Count( ) != 1 ||
				 !view.ReadInstruction( icarusView_t::FIRST_INSTRUCTION, instruction ) ||
				 instruction.opcode != ravenIcarus::ID_SET || instruction.flags != 0 || instruction.memberCount != 2 ||
				 !view.ReadMember( instruction, 0, field ) || field.Text( ) == NULL ||
				 strcmp( field.Text( ), "SET_INVINCIBLE" ) != 0 || !view.ReadMember( instruction, 1, value ) ||
				 value.Text( ) == NULL || strcmp( value.Text( ), "true" ) != 0 ||
				 !WriteIcarusScript( view, "post_walkway_fake_kyle", &translated, result ) ) {
				common->Warning( "jkxQ3Convert: invalid Post walkway Kyle callback '%s'", path );
				return false;
			}
			const uint64_t scriptWork = uint64_t( bytes.Num( ) ) * 3;
			const int	   length	  = translated.Length( );
			if ( scriptWork > work || length > RUNNER_SCRIPT_LIMIT - runners.script.Length( ) ||
				 runners.script.Write( translated.GetDataPtr( ), length ) != length ) {
				return false;
			}
			work -= scriptWork;
			idStr::Copynz( runner.sourceScript, path, sizeof( runner.sourceScript ) );
			idStr::Copynz( runner.actorSpawnDef, "cinematic2_kyle", sizeof( runner.actorSpawnDef ) );
			idStr::Copynz( runner.actorSpawnFunction, "icarus_post_walkway_fake_kyle",
						   sizeof( runner.actorSpawnFunction ) );
			runners.entries.Append( runner );
			++cinematicActorCount;
			continue;
		}
		if ( cinematic2Actor ) {
			const bool			  kyleActor	 = kyle;
			const bool			  galakActor = entities.Equal( *classname, "NPC_Galak" );
			const char			 *alias		 = guard->GetString( "alias" );
			const char			 *definition = kyleActor	? "cinematic2_kyle"
											   : galakActor ? "cinematic2_galak"
															: "cinematic2_imperial";
			const entityString_t *spawn		 = entities.Find( index, "spawnscript" );
			if ( flags != ( galakActor ? 224 : 96 ) || count != 1 || runner.delay != 0 || runner.wait != 0 ||
				 strcmp( runner.targetName, alias ) != 0 || callback[ 0 ] != '\0' ||
				 runner.scriptTargetName[ 0 ] != '\0' || entities.Find( index, "origin" ) == NULL ||
				 !RunnerText( entities, index, "NPC_targetname", runner.scriptTargetName,
							  sizeof( runner.scriptTargetName ) ) ||
				 strcmp( runner.scriptTargetName, alias ) != 0 ||
				 !entities.Scalar( index, "angle", runner.actorYaw, found ) || !found ||
				 ( kyleActor ? spawn == NULL || !entities.Equal( *spawn, "cinematics/cinematic2_start" )
							 : spawn != NULL ) ||
				 fileSystem->ReadFile( "def/cinematic2_actors.def", NULL ) <= 0 ||
				 fileSystem->ReadFile( va( "models/jk2/%s.md5mesh", definition ), NULL ) <= 0 ) {
				common->Warning( "jkxQ3Convert: deferred cinematic2 actor %d (%s): source contract or asset bundle",
								 index, alias );
				continue;
			}
			if ( kyleActor ) {
				idStr::Copynz( runner.sourceScript, "scripts/cinematics/cinematic2_start.ibi",
							   sizeof( runner.sourceScript ) );
				assetReference_t	reference;
				icarusView_t		view;
				icarusTranslation_t result = { };
				icarusInstruction_t instruction;
				icarusMember_t		target;
				translated.Clear( false );
				if ( !assets.Find( runner.sourceScript, reference ) || !assets.Read( reference, bytes, 1024 ) ||
					 !view.Open( bytes.Ptr( ), bytes.Num( ) ) || view.Count( ) != 1 ||
					 !view.ReadInstruction( icarusView_t::FIRST_INSTRUCTION, instruction ) ||
					 instruction.opcode != ravenIcarus::ID_USE || instruction.flags != 0 ||
					 instruction.memberCount != 1 || !view.ReadMember( instruction, 0, target ) ||
					 target.Text( ) == NULL || strcmp( target.Text( ), "cinematic2_script" ) != 0 ||
					 !WriteIcarusScript( view, "base_cinematic2_start", &translated, result ) ) {
					common->Warning( "jkxQ3Convert: deferred cinematic2 Kyle spawn callback" );
					continue;
				}
				const uint64_t scriptWork = uint64_t( bytes.Num( ) ) * 3;
				const int	   length	  = translated.Length( );
				if ( scriptWork > work || length > RUNNER_SCRIPT_LIMIT - runners.script.Length( ) ||
					 runners.script.Write( translated.GetDataPtr( ), length ) != length ) {
					return false;
				}
				work -= scriptWork;
			}
			const char *spawnDefinition = kyleActor && HaveCinematicHandProp( CINEMATIC_COMLINK_MODEL )
											  ? "cinematic2_kyle_with_props"
											  : definition;
			idStr::Copynz( runner.actorSpawnDef, spawnDefinition, sizeof( runner.actorSpawnDef ) );
			runners.entries.Append( runner );
			++cinematicActorCount;
			continue;
		}
		if ( index == 40 && strcmp( runner.targetName, "cinematic2_spawner" ) == 0 &&
			 strcmp( callback, "kejim_base/spawn_cin2_kyle" ) == 0 ) {
			bool hasOfficer6 = false;
			for ( int candidate = 0; candidate < entities.Count( ); ++candidate ) {
				const uint64_t searchWork = uint64_t( entities.Entity( candidate )->pairCount ) + 1;
				if ( searchWork > work ) {
					return false;
				}
				work -= searchWork;
				const entityString_t *target = entities.Find( candidate, "targetname" );
				if ( target != NULL && entities.Equal( *target, "cinematic_officer6" ) ) {
					hasOfficer6 = true;
					break;
				}
			}
			if ( !hasOfficer6 ) {
				common->Warning( "jkxQ3Convert: retail cinematic2 spawner calls absent target cinematic_officer6" );
			}
		}
		if ( cinematic3Actor ) {
			const bool	kyleActor	= kyle;
			const bool	janActor	= jan;
			const char *alias		= guard->GetString( "alias" );
			const int	sourceFlags = 32 | 64 | 128; // CINEMATIC, NOTSOLID, STARTINSOLID.
			if ( flags != sourceFlags || count != 1 || runner.delay != 0 || runner.wait != 0 ||
				 runner.targetName[ 0 ] != '\0' || runner.scriptTargetName[ 0 ] != '\0' || callback[ 0 ] != '\0' ||
				 entities.Find( index, "origin" ) == NULL || entities.Find( index, "spawnscript" ) != NULL ||
				 entities.Find( index, "NPC_target" ) != NULL ||
				 !RunnerText( entities, index, "NPC_targetname", runner.scriptTargetName,
							  sizeof( runner.scriptTargetName ) ) ||
				 strcmp( runner.scriptTargetName, alias ) != 0 ||
				 !entities.Scalar( index, "angle", runner.actorYaw, found ) || !found || !HaveCinematic3Actors( ) ) {
				common->Warning( "jkxQ3Convert: deferred cinematic3 actor %d (%s): source contract or asset bundle",
								 index, alias );
				continue;
			}
			runner.actorKind	  = kyleActor ? MAP_ACTOR_CINEMATIC3_KYLE
											  : ( janActor ? MAP_ACTOR_CINEMATIC3_JAN : MAP_ACTOR_CINEMATIC3_MOTHMA );
			runner.actorCinematic = true;
			runner.actorHandProps = !janActor && HaveCinematicHandProp( CINEMATIC_CRYSTAL_MODEL );
			runners.entries.Append( runner );
			++cinematicActorCount;
			continue;
		}
		if ( jan || cockpitKyle ) {
			const int  cinematic	= 32;
			const int  notSolid		= 64;
			const int  startInSolid = 128;
			const bool cockpitActor = cockpitJan || cockpitKyle;
			const bool validFlags =
				cockpitActor ? flags == cinematic + notSolid + startInSolid : ( flags == 0 || flags == cinematic );
			bool haveAssets = true;
			if ( cockpitActor ) {
				if ( !checkedCinematicActors ) {
					const char *const required[] = { "models/jk2/cinematic_jan.md5mesh",
													 "models/jk2/cinematic_kyle.md5mesh", "def/cinematic_actors.def" };
					haveCinematicActors			 = true;
					for ( int i = 0; i < int( sizeof( required ) / sizeof( required[ 0 ] ) ); ++i ) {
						haveCinematicActors &= fileSystem->ReadFile( required[ i ], NULL ) > 0;
					}
					checkedCinematicActors = true;
				}
				haveAssets = haveCinematicActors;
			} else {
				const char *const required[] = { "models/jk2/jan.md5mesh", "models/jk2/jan_idle.md5anim",
												 "models/jk2/jan_walk.md5anim", "models/jk2/jan_run.md5anim" };
				for ( int i = 0; i < int( sizeof( required ) / sizeof( required[ 0 ] ) ); ++i ) {
					haveAssets &= fileSystem->ReadFile( required[ i ], NULL ) > 0;
				}
			}
			if ( !haveAssets || !validFlags || runner.targetName[ 0 ] != '\0' || callback[ 0 ] != '\0' ||
				 runner.delay != 0 ||
				 !RunnerText( entities, index, "NPC_targetname", runner.scriptTargetName,
							  sizeof( runner.scriptTargetName ) ) ||
				 runner.scriptTargetName[ 0 ] == '\0' ||
				 !RunnerText( entities, index, "NPC_target", runner.relayTarget, sizeof( runner.relayTarget ) ) ||
				 !entities.Scalar( index, "angle", runner.actorYaw, found ) ) {
				common->Warning(
					"jkxQ3Convert: deferred %s entity %d (missing skeletal assets or unsupported spawn fields)",
					cockpitActor ? "cockpit actor" : "Jan", index );
				continue;
			}
			runner.actorCinematic = cockpitActor || flags == cinematic;
			if ( cockpitActor ) {
				runner.actorKind = cockpitJan ? MAP_ACTOR_CINEMATIC_JAN : MAP_ACTOR_CINEMATIC_KYLE;
				++cinematicActorCount;
			} else {
				const bool crouchReady =
					fileSystem->ReadFile( "def/jan_crouch.def", NULL ) > 0 &&
					fileSystem->ReadFile( "models/jk2/jan_crouch_idle.md5anim", NULL ) > 0 &&
					fileSystem->ReadFile( "models/jk2/jan_crouch_walk.md5anim", NULL ) > 0 &&
					fileSystem->ReadFile( "models/jk2/jan_crouch_walk_backwards.md5anim", NULL ) > 0;
				const bool liftReady = crouchReady && fileSystem->ReadFile( "def/jan_lift.def", NULL ) > 0 &&
									   fileSystem->ReadFile( "models/jk2/jan_both_headnod.md5anim", NULL ) > 0;
				runner.actorKind = crouchReady ? MAP_ACTOR_JAN_CROUCH_READY : MAP_ACTOR_JAN;
				if ( liftReady ) {
					runner.actorKind =
						fileSystem->ReadFile( "def/jan_armed.def", NULL ) > 0 &&
								fileSystem->ReadFile( "def/shuttle_guards.def", NULL ) > 0 &&
								fileSystem->ReadFile( "models/jk2/stormtrooper_ranged_attack.md5anim", NULL ) > 0
							? MAP_ACTOR_JAN_ARMED_READY
							: MAP_ACTOR_JAN_LIFT_READY;
				}
				runner.actorJanBoothReady = runner.actorKind == MAP_ACTOR_JAN_ARMED_READY &&
											idStr::Icmp( runner.scriptTargetName, "jan" ) == 0 &&
											HaveJanBoothClips( sceneRules );
				++janCount;
			}
			runners.entries.Append( runner );
			continue;
		}
		if ( cinematicAudio != NULL ) {
			const entityString_t *sample = entities.Find( index, cinematicAudio->sourceKey );
			const int			  expectedFields =
				4 + int( !cinematicAudio->music && entities.Find( index, "spawnflags" ) != NULL );
			if ( entities.Entity( index )->pairCount != expectedFields || flags != cinematicAudio->flags ||
				 !hasRunnerOrigin || sample == NULL || !entities.Equal( *sample, cinematicAudio->sourceValue ) ) {
				common->Warning( "jkxQ3Convert: deferred Kejim audio '%s' (unsupported source fields)",
								 cinematicAudio->alias );
				++deferred;
				continue;
			}
			campaignSoundContext_t soundContext = { assets, sceneStem, runners.sounds };
			const bool				globalOneShot = !cinematicAudio->music && cinematicAudio->flags == 4;
			const icarusSoundMode_t mode		  = globalOneShot ? ICARUS_SOUND_GLOBAL : ICARUS_SOUND_DEFAULT;
			if ( !CollectCampaignAudio( soundContext, cinematicAudio->sample, mode, cinematicAudio->music,
										runner.cockpitSound ) ) {
				common->Warning( "jkxQ3Convert: deferred Kejim audio '%s' (missing '%s' or sound budget exhausted)",
								 cinematicAudio->alias, cinematicAudio->sample );
				++deferred;
				continue;
			}
			const bool startsLooping  = cinematicAudio->flags == 1;
			// Raven flags 1 and 2 control looping. Flag 8 only selects the emitter.
			runner.sourceOneShotSpeaker = !cinematicAudio->music && ( cinematicAudio->flags & 3 ) == 0;
			runner.sourceSpeakerGlobal	= globalOneShot;
			runner.cinematicAudio		= !startsLooping && !runner.sourceOneShotSpeaker;
			runner.cinematicMusic	  = cinematicAudio->music;
			runner.stageLoopSpeaker	  = startsLooping || cinematicAudio->flags == 2;
			runner.speakerOnActivator = ( cinematicAudio->flags & 8 ) != 0;
			runners.entries.Append( runner );
			++cinematicAudioCount;
			if ( index == 1 ) {
				common->Printf( "jkxQ3Convert: cinematic2 restart_music02 restores the Kejim Base explore loop\n" );
			}
			continue;
		}
		if ( cockpitSpeaker ) {
			const int	loopOn	  = 1;
			const int	broadcast = 4;
			const bool	first	  = entities.Equal( *pointName, "cin1_sound1" );
			const char *expectedSound =
				first ? "sound/ambience/cockpit_screen1_lp.wav" : "sound/ambience/cockpit_screen2_lp.wav";
			const entityString_t *sample	  = entities.Find( index, "noise" );
			const entityString_t *spawnScript = entities.Find( index, "spawnscript" );
			if ( flags != loopOn + broadcast || runner.wait != 0 || runner.delay != 0 || callback[ 0 ] != '\0' ||
				 runner.scriptTargetName[ 0 ] != '\0' || entities.Find( index, "origin" ) == NULL ||
				 entities.Find( index, "target" ) != NULL || entities.Find( index, "soundSet" ) != NULL ||
				 entities.Find( index, "random" ) != NULL || sample == NULL ||
				 !entities.Equal( *sample, expectedSound ) ||
				 ( spawnScript != NULL &&
				   ( !first || !entities.Equal( *spawnScript, "cinematics/cinematic1_sounds" ) ) ) ) {
				common->Warning( "jkxQ3Convert: deferred cockpit speaker %d (unsupported source fields)", index );
				continue;
			}
			campaignSoundContext_t soundContext = { assets, sceneStem, runners.sounds };
			if ( !CollectCampaignSound( expectedSound, 0, ICARUS_SOUND_DEFAULT, runner.cockpitSound, &soundContext ) ) {
				common->Warning( "jkxQ3Convert: deferred cockpit speaker %d (missing '%s' or sound budget exhausted)",
								 index, expectedSound );
				continue;
			}
			if ( spawnScript != NULL ) {
				common->Warning( "jkxQ3Convert: cockpit speaker %d loop exported; randomized spawn callback deferred",
								 index );
			}
			runners.entries.Append( runner );
			++cockpitSpeakerCount;
			continue;
		}
		if ( lookPoint ) {
			if ( flags != 0 || runner.delay != 0 || runner.wait != 0 || callback[ 0 ] != '\0' ||
				 runner.scriptTargetName[ 0 ] != '\0' || entities.Find( index, "origin" ) == NULL ||
				 entities.Find( index, "target" ) != NULL || entities.Find( index, "model" ) != NULL ) {
				common->Warning( "jkxQ3Convert: deferred cinematic look point %d (unsupported source fields)", index );
				continue;
			}
			runner.lookPoint = true;
			runners.entries.Append( runner );
			continue;
		}
		if ( radarDish ) {
			const entityString_t *model	 = entities.Find( index, "model" );
			const char			 *native = "models/jk2/post_radar_dish.lwo";
			if ( model == NULL || !entities.Equal( *model, "models/map_objects/kejim/dish.md3" ) || !hasRunnerOrigin ||
				 fileSystem->ReadFile( native, NULL ) <= 0 ||
				 !entities.Vector( index, "mins", runner.scriptedModelBounds[ 0 ], found ) || !found ||
				 !entities.Vector( index, "maxs", runner.scriptedModelBounds[ 1 ], found ) || !found ) {
				common->Warning( "jkxQ3Convert: missing Kejim radar dish model or authored bounds" );
				return false;
			}
			runner.scriptedMover = true;
			runner.visualMover	 = true;
			idStr::Copynz( runner.scriptedModel, native, sizeof( runner.scriptedModel ) );
			runners.entries.Append( runner );
			continue;
		}
		if ( index == 1714 && crystalMover ) {
			const entityString_t *model		  = entities.Find( index, "model" );
			const entityString_t *angle		  = entities.Find( index, "angle" );
			const char			 *nativeModel = "models/jk2/base_desk_crystal.lwo";
			if ( model == NULL || !entities.Equal( *model, "models/map_objects/cinematics/crystal3.md3" ) ||
				 angle == NULL || !entities.Equal( *angle, "225" ) || !hasRunnerOrigin || flags != 0 ||
				 entities.Entity( index )->pairCount != 8 ||
				 strcmp( runner.scriptTargetName, "cin3_deskcrystal" ) != 0 ||
				 strcmp( runner.targetName, "cin3_deskcrystal" ) != 0 ||
				 fileSystem->ReadFile( nativeModel, NULL ) <= 0 ||
				 !entities.Vector( index, "mins", runner.scriptedModelBounds[ 0 ], found ) || !found ||
				 !entities.Vector( index, "maxs", runner.scriptedModelBounds[ 1 ], found ) || !found ) {
				common->Warning(
					"jkxQ3Convert: deferred cinematic desk crystal %d (missing asset or unexpected fields)", index );
				continue;
			}
			runner.scriptedMover	   = true;
			runner.cinematicCrystal	   = true;
			runner.cinematicCrystalYaw = 225.0f;
			idStr::Copynz( runner.scriptedModel, nativeModel, sizeof( runner.scriptedModel ) );
			runners.entries.Append( runner );
			continue;
		}
		if ( crystalCutter ) {
			const int			  useModel		 = 32;
			const int			  useNotBreak	 = 64;
			const entityString_t *model			 = entities.Find( index, "model" );
			const char			 *baseModel		 = "models/jk2/base_cutter_machine.lwo";
			const char			 *alternateModel = "models/jk2/base_cutter_machine_used.lwo";
			if ( entities.Entity( index )->pairCount != 7 || flags != ( useModel | useNotBreak ) || model == NULL ||
				 !entities.Equal( *model, "models/map_objects/kejim/cutter.md3" ) || !hasRunnerOrigin ||
				 fileSystem->ReadFile( baseModel, NULL ) <= 0 || fileSystem->ReadFile( alternateModel, NULL ) <= 0 ) {
				common->Warning( "jkxQ3Convert: deferred Base crystal cutter %d (unsupported fields or missing assets)",
								 index );
				continue;
			}
			idStr::Copynz( runner.scriptedModel, baseModel, sizeof( runner.scriptedModel ) );
			idStr::Copynz( runner.alternateModel, alternateModel, sizeof( runner.alternateModel ) );
			runners.entries.Append( runner );
			++usableCount;
			continue;
		}
		if ( index == 1713 && classname != NULL && entities.Equal( *classname, "misc_model_breakable" ) &&
			 idStr::Icmp( runner.scriptTargetName, "cinematic3_crystal" ) == 0 ) {
			const entityString_t *model		  = entities.Find( index, "model" );
			const entityString_t *angle		  = entities.Find( index, "angle" );
			const char			 *nativeModel = "models/jk2/base_cinematic_crystal.lwo";
			if ( model == NULL || !entities.Equal( *model, "models/map_objects/cinematics/crystal2.md3" ) ||
				 angle == NULL || !entities.Equal( *angle, "170" ) || !hasRunnerOrigin || flags != 0 ||
				 entities.Entity( index )->pairCount != 7 || fileSystem->ReadFile( nativeModel, NULL ) <= 0 ||
				 !entities.Vector( index, "mins", runner.scriptedModelBounds[ 0 ], found ) || !found ||
				 !entities.Vector( index, "maxs", runner.scriptedModelBounds[ 1 ], found ) || !found ) {
				common->Warning( "jkxQ3Convert: deferred cinematic crystal %d (missing asset or unexpected fields)",
								 index );
				continue;
			}
			const char *const	 paths[]	   = { "scripts/roff/cinematic3_crystal_rotate.rof",
												   "scripts/roff/cinematic3_crystal_lower.rof" };
			const int			 frameCounts[] = { 60, 40 };
			campaignRunContext_t context	   = { assets, work };
			for ( int clipIndex = 0; clipIndex < 2; ++clipIndex ) {
				roffClip_t clip;
				if ( !LoadCampaignIcarusRun( paths[ clipIndex ], bytes, 20 + ROFF_FRAME_LIMIT * 32 + ROFF_NOTE_BYTES,
											 &context ) ||
					 !ReadRoffClip( bytes.Ptr( ), bytes.Num( ), clip ) || clip.frameCount != frameCounts[ clipIndex ] ||
					 clip.milliseconds != 50 ) {
					common->Warning( "jkxQ3Convert: deferred cinematic crystal ROFF '%s'", paths[ clipIndex ] );
					break;
				}
				runner.scriptedRoffs.Append( clip );
			}
			if ( runner.scriptedRoffs.Num( ) != 2 ) {
				continue;
			}
			runner.scriptedMover	   = true;
			runner.cinematicCrystal	   = true;
			runner.cinematicCrystalYaw = 170.0f;
			idStr::Copynz( runner.scriptedModel, nativeModel, sizeof( runner.scriptedModel ) );
			runners.entries.Append( runner );
			continue;
		}
		if ( crystalPod ) {
			const entityString_t *model		  = entities.Find( index, "model" );
			const entityString_t *minimum	  = entities.Find( index, "mins" );
			const entityString_t *maximum	  = entities.Find( index, "maxs" );
			const char			 *nativeModel = "models/jk2/base_cutter_crystal.lwo";
			float				  speed		  = 0.0f;
			float				  health	  = 0.0f;
			float				  splash	  = 0.0f;
			float				  radius	  = 0.0f;
			float				  material	  = 0.0f;
			if ( model == NULL || !entities.Equal( *model, "models/map_objects/kejim/inc_mod.md3" ) ||
				 entities.Find( index, "origin" ) == NULL || minimum == NULL ||
				 !entities.Equal( *minimum, "-12 -13 1" ) || maximum == NULL ||
				 !entities.Equal( *maximum, "12 12 258" ) || flags != 73 || runner.delay != 0 || runner.wait != 0 ||
				 callback[ 0 ] != '\0' || runner.targetName[ 0 ] != '\0' || entities.Find( index, "target" ) != NULL ||
				 entities.Find( index, "angle" ) != NULL || entities.Find( index, "angles" ) != NULL ||
				 !entities.Vector( index, "mins", runner.scriptedModelBounds[ 0 ], found ) || !found ||
				 !entities.Vector( index, "maxs", runner.scriptedModelBounds[ 1 ], found ) || !found ||
				 !entities.Scalar( index, "speed", speed, found ) || !found || speed != 15.0f ||
				 !entities.Scalar( index, "health", health, found ) || !found || health != 20.0f ||
				 !entities.Scalar( index, "splashDamage", splash, found ) || !found || splash != 50.0f ||
				 !entities.Scalar( index, "splashRadius", radius, found ) || !found || radius != 75.0f ||
				 !entities.Scalar( index, "material", material, found ) || !found || material != 6.0f ||
				 fileSystem->ReadFile( nativeModel, NULL ) <= 0 ) {
				common->Warning( "jkxQ3Convert: deferred Base crystal pod %d (source fields or crystal model)", index );
				continue;
			}
			runner.scriptedMover = true;
			runner.crystalPod	 = true;
			idStr::Copynz( runner.scriptedModel, nativeModel, sizeof( runner.scriptedModel ) );
			runners.entries.Append( runner );
			++usableCount;
			continue;
		}
		if ( crystalMover && index == 149 ) {
			const entityString_t *model		  = entities.Find( index, "model" );
			const entityString_t *minimum	  = entities.Find( index, "mins" );
			const entityString_t *maximum	  = entities.Find( index, "maxs" );
			const entityString_t *inTag		  = entities.Find( 151, "targetname" );
			const entityString_t *outTag	  = entities.Find( 150, "targetname" );
			const entityString_t *inClass	  = entities.Find( 151, "classname" );
			const entityString_t *outClass	  = entities.Find( 150, "classname" );
			const char			 *nativeModel = "models/jk2/base_cutter_crystal.lwo";
			if ( model == NULL || !entities.Equal( *model, "models/map_objects/kejim/inc_mod.md3" ) ||
				 !hasRunnerOrigin || minimum == NULL || !entities.Equal( *minimum, "-12 -13 1" ) || maximum == NULL ||
				 !entities.Equal( *maximum, "12 12 258" ) || inTag == NULL || !entities.Equal( *inTag, "crystal_in" ) ||
				 outTag == NULL || !entities.Equal( *outTag, "crystal_out" ) || inClass == NULL ||
				 !entities.Equal( *inClass, "ref_tag" ) || outClass == NULL ||
				 !entities.Equal( *outClass, "ref_tag" ) ||
				 idStr::Icmp( runner.scriptTargetName, "cutter_crystal" ) != 0 || runner.targetName[ 0 ] != '\0' ||
				 flags != 1 || runner.wait != 0 || runner.delay != 0 || callback[ 0 ] != '\0' ||
				 entities.Find( index, "target" ) != NULL || entities.Find( index, "health" ) != NULL ||
				 entities.Find( index, "angle" ) != NULL || entities.Find( index, "angles" ) != NULL ||
				 !RunnerText( entities, index, "parm1", runner.scriptedModelParms[ 0 ],
							  sizeof( runner.scriptedModelParms[ 0 ] ) ) ||
				 !RunnerText( entities, index, "parm2", runner.scriptedModelParms[ 1 ],
							  sizeof( runner.scriptedModelParms[ 1 ] ) ) ||
				 idStr::Icmp( runner.scriptedModelParms[ 0 ], "crystal_in" ) != 0 ||
				 idStr::Icmp( runner.scriptedModelParms[ 1 ], "crystal_out" ) != 0 ||
				 !entities.Vector( index, "mins", runner.scriptedModelBounds[ 0 ], found ) || !found ||
				 !entities.Vector( index, "maxs", runner.scriptedModelBounds[ 1 ], found ) || !found ||
				 fileSystem->ReadFile( nativeModel, NULL ) <= 0 ) {
				common->Warning(
					"jkxQ3Convert: deferred Base cutter crystal %d (missing asset or unverified authored fields)",
					index );
				continue;
			}
			runner.scriptedMover = true;
			idStr::Copynz( runner.scriptedModel, nativeModel, sizeof( runner.scriptedModel ) );
			runners.entries.Append( runner );
			++usableCount;
			continue;
		}
		if ( beamTrain != NULL ) {
			if ( callback[ 0 ] != '\0' || runner.delay != 0 || runner.wait != 0 ||
				 runner.scriptTargetName[ 0 ] != '\0' ||
				 !ReadKejimBeamTrain( bsp, entities, *beamTrain, flags, runner, work ) ) {
				common->Warning( "jkxQ3Convert: unsupported Kejim moving beam train %d", index );
				return false;
			}
			runners.entries.Append( runner );
			++beamTrainCount;
			continue;
		}
		if ( tubeStage != 0 ) {
			const entityString_t *effect = entities.Find( index, "fxFile" );
			if ( effect == NULL || !entities.Equal( *effect, va( "kejim/tube%d", tubeStage ) ) || flags != 1 ||
				 entities.Entity( index )->pairCount != 5 || entities.Find( index, "origin" ) == NULL ||
				 fileSystem->ReadFile( va( "effects/jk2/base_tube%d.fx", tubeStage ), NULL ) <= 0 ) {
				common->Warning( "jkxQ3Convert: deferred tube effect %d (unsupported settings or missing tube bundle)",
								 index );
				continue;
			}
			runner.tubeEffectStage = tubeStage;
			runners.entries.Append( runner );
			++tubeEffectCount;
			continue;
		}
		if ( fuelSmoke != NULL ) {
			const postFuelSmoke_t &source = *fuelSmoke;
			float				   aim[ 3 ];
			if ( flags != 1 || entities.Entity( index )->pairCount != 6 ||
				 !MatchPostDeathDonorField( entities, index, "classname", "fx_runner" ) ||
				 !MatchPostDeathDonorField( entities, index, "targetname", "fuel_smoke" ) ||
				 !MatchPostDeathDonorField( entities, index, "fxFile", "black_smoke2" ) || !hasRunnerOrigin ||
				 !MatchPostDeathDonorField( entities, index, "target", source.aimAlias ) ||
				 !MatchPostDeathDonorField( entities, source.aimEntity, "targetname", source.aimAlias ) ||
				 !MatchPostDeathDonorField( entities, source.aimEntity, "classname", "target_position" ) ||
				 !entities.Vector( source.aimEntity, "origin", aim, found ) || !found ) {
				common->Warning( "jkxQ3Convert: invalid Post fuel smoke %d", index );
				return false;
			}
			const char *effect = "effects/jk2/post_fuel_smoke";
			if ( fileSystem->ReadFile( va( "%s.fx", effect ), NULL ) <= 0 ||
				 declManager->FindType( DECL_EFFECT, effect, false ) == NULL ) {
				common->Warning( "jkxQ3Convert: deferred Post fuel smoke %d (run jk2-post-fuel-smoke)", index );
				if ( baseExitStem != NULL ) {
					return false;
				}
				continue;
			}
			const idVec3 direction( aim[ 0 ] - runner.origin[ 0 ], aim[ 1 ] - runner.origin[ 1 ],
									aim[ 2 ] - runner.origin[ 2 ] );
			const idMat3 axis = direction.ToAngles( ).ToMat3( );
			memcpy( runner.aimedEffectAxis, axis.ToFloatPtr( ), sizeof( runner.aimedEffectAxis ) );
			runner.fuelPulseDelay = 200;
			runner.fuelSmoke	  = true;
			runners.entries.Append( runner );
			++tubeEffectCount;
			continue;
		}
		if ( fuelPulse != NULL ) {
			const postFuelPulse_t &source	   = *fuelPulse;
			const bool			   hasSoundSet = source.jitter == 0;
			float				   aim[ 3 ];
			if ( flags != 5 || entities.Entity( index )->pairCount != ( hasSoundSet ? 7 : 8 ) || !hasRunnerOrigin ||
				 !MatchPostDeathDonorField( entities, index, "fxFile",
											source.large ? "env/mini_flamejet" : "env/mini_flamejet2" ) ||
				 !MatchPostDeathDonorField( entities, index, "delay", hasSoundSet ? "" : va( "%d", source.delay ) ) ||
				 !MatchPostDeathDonorField( entities, index, "random", hasSoundSet ? "" : va( "%d", source.jitter ) ) ||
				 !MatchPostDeathDonorField( entities, index, "soundSet", hasSoundSet ? "flamejet_lp" : "" ) ||
				 !MatchPostDeathDonorField( entities, index, "target", source.aimAlias ) ||
				 !MatchPostDeathDonorField( entities, source.aimEntity, "targetname", source.aimAlias ) ||
				 !MatchPostDeathDonorField( entities, source.aimEntity, "classname", "target_position" ) ||
				 !entities.Vector( source.aimEntity, "origin", aim, found ) || !found ) {
				common->Warning( "jkxQ3Convert: invalid Post walkway fuel jet %d", index );
				return false;
			}
			const char *effect = source.large ? "effects/jk2/post_fuel_jet_large" : "effects/jk2/post_fuel_jet";
			if ( fileSystem->ReadFile( va( "%s.fx", effect ), NULL ) <= 0 ||
				 declManager->FindType( DECL_EFFECT, effect, false ) == NULL ) {
				common->Warning( "jkxQ3Convert: deferred Post fuel jet %d (run jk2-post-fuel-jets)", index );
				continue;
			}
			if ( hasSoundSet ) {
				campaignSoundContext_t audio = { assets, sceneStem, runners.sounds };
				if ( !CollectCampaignAudio( audio, "sound/effects/flamejet_lp.wav", ICARUS_SOUND_DEFAULT, false,
											runner.fuelPulseLoop, true ) ) {
					common->Warning( "jkxQ3Convert: cannot export Post fuel jet %d loop", index );
					return false;
				}
			}
			const idVec3 direction( aim[ 0 ] - runner.origin[ 0 ], aim[ 1 ] - runner.origin[ 1 ],
									aim[ 2 ] - runner.origin[ 2 ] );
			const idMat3 axis = direction.ToAngles( ).ToMat3( );
			memcpy( runner.aimedEffectAxis, axis.ToFloatPtr( ), sizeof( runner.aimedEffectAxis ) );
			runner.fuelPulseDelay  = source.delay;
			runner.fuelPulseJitter = source.jitter;
			runner.fuelPulseLarge  = source.large;
			runners.entries.Append( runner );
			++tubeEffectCount;
			continue;
		}
		if ( hallSteam != NULL ) {
			const int targetIndex = hallSteam->targetEntity;
			float	  aim[ 3 ];
			if ( flags != 1 || entities.Entity( index )->pairCount != 6 ||
				 !MatchPostDeathDonorField( entities, index, "fxFile", "large_steam" ) || !hasRunnerOrigin ||
				 !MatchPostDeathDonorField( entities, index, "target", hallSteam->target ) ||
				 !MatchPostDeathDonorField( entities, targetIndex, "targetname", hallSteam->target ) ||
				 !MatchPostDeathDonorField( entities, targetIndex, "classname",
											targetIndex == 604 ? "waypoint" : "info_notnull" ) ||
				 !entities.Vector( targetIndex, "origin", aim, found ) || !found ) {
				common->Warning( "jkxQ3Convert: invalid Post hall steam source %d", index );
				return false;
			}
			if ( fileSystem->ReadFile( "effects/jk2/post_hall_steam.fx", NULL ) <= 0 ||
				 declManager->FindType( DECL_EFFECT, "effects/jk2/post_hall_steam", false ) == NULL ) {
				common->Warning( "jkxQ3Convert: deferred Post hall steam %d (run jk2-post-hall-steam)", index );
				continue;
			}
			const idVec3 direction( aim[ 0 ] - runner.origin[ 0 ], aim[ 1 ] - runner.origin[ 1 ],
									aim[ 2 ] - runner.origin[ 2 ] );
			const idMat3 axis = direction.ToAngles( ).ToMat3( );
			memcpy( runner.aimedEffectAxis, axis.ToFloatPtr( ), sizeof( runner.aimedEffectAxis ) );
			runner.hallSteam = true;
			runners.entries.Append( runner );
			++hallSteamCount;
			continue;
		}
		if ( walkwayExplosion != NULL ) {
			const char *effectFile = walkwayExplosion->nativeEffect == 3
										 ? "effects/jk2/thermal_explosion.fx"
										 : POST_HALL_EXPLOSIONS[ walkwayExplosion->nativeEffect ];
			idStr		effectDecl = effectFile;
			effectDecl.StripFileExtension( );
			if ( classname == NULL || !entities.Equal( *classname, "fx_runner" ) ||
				 flags != ( idStr::Icmpn( runner.targetName, "generator_explosion", 19 ) == 0 ? 3 : 2 ) || count != 1 ||
				 runner.wait != 0 || runner.delay != 0 || callback[ 0 ] != '\0' ||
				 runner.scriptTargetName[ 0 ] != '\0' || entities.Entity( index )->pairCount != 5 ||
				 strcmp( runner.targetName, walkwayExplosion->alias ) != 0 ||
				 !MatchPostDeathDonorField( entities, index, "fxFile", walkwayExplosion->sourceEffect ) ||
				 !hasRunnerOrigin ) {
				common->Warning( "jkxQ3Convert: invalid Post hall explosion %d", index );
				return false;
			}
			// A setup worker can generate the effect after the initial declaration scan.
			if ( fileSystem->ReadFile( effectFile, NULL ) <= 0 ||
				 ( !declManager->FindType( DECL_EFFECT, effectDecl.c_str( ), false ) &&
				   ( !DeclManager_RegisterFile( effectFile, DECL_EFFECT ) ||
					 !declManager->FindType( DECL_EFFECT, effectDecl.c_str( ), false ) ) ) ) {
				common->Warning( "jkxQ3Convert: missing Post hall explosion %d (run jk2-post-hall-explosions)", index );
				if ( baseExitStem != NULL ) {
					return false;
				}
				continue;
			}
			idStr::Copynz( runner.walkwayExplosion, effectDecl.c_str( ), sizeof( runner.walkwayExplosion ) );
			runners.entries.Append( runner );
			++usableCount;
			continue;
		}
		if ( coolantSteam || tubeBurst ) {
			const entityString_t *effect = entities.Find( index, "fxFile" );
			const bool			  jet	 = effect != NULL && entities.Equal( *effect, "pressurized_steam" );
			char				  target[ 64 ];
			const bool	validEffect = effect != NULL && ( tubeBurst ? entities.Equal( *effect, "blueSparks" )
																	: jet || entities.Equal( *effect, "env/coolant" ) );
			const char			 *bundle =
				tubeBurst ? "effects/jk2/base_tube_burst.fx"
						  : ( jet ? "effects/jk2/base_pressurized_steam.fx" : "effects/jk2/base_coolant.fx" );
			if ( !validEffect || flags != ( tubeBurst ? 2 : ( jet ? 0 : 1 ) ) ||
				 entities.Entity( index )->pairCount != ( jet ? 5 : 6 ) ||
				 !RunnerText( entities, index, "target", target, sizeof( target ) ) || target[ 0 ] == '\0' ||
				 ( tubeBurst && entities.Find( index, "origin" ) == NULL ) ||
				 fileSystem->ReadFile( bundle, NULL ) <= 0 ||
				 ( tubeBurst && declManager->FindType( DECL_EFFECT, "effects/jk2/base_tube_burst", false ) == NULL ) ) {
				common->Warning( "jkxQ3Convert: deferred aimed effect %d (unsupported settings or missing bundle)",
								 index );
				continue;
			}
			int targetIndex = -1;
			for ( int i = 0; i < entities.Count( ); ++i ) {
				const uint64_t charge = uint64_t( entities.Entity( i )->pairCount ) + 1;
				if ( charge > work ) {
					return false;
				}
				work -= charge;
				const entityString_t *name = entities.Find( i, "targetname" );
				if ( name != NULL && entities.Equal( *name, target ) ) {
					if ( targetIndex >= 0 ) {
						targetIndex = -1;
						break;
					}
					targetIndex = i;
				}
			}
			float				  aim[ 3 ];
			const entityString_t *targetClass = entities.Find( targetIndex, "classname" );
			if ( targetClass == NULL ||
				 !entities.Equal( *targetClass, tubeBurst ? "target_position" : "info_notnull" ) ||
				 !entities.Vector( targetIndex, "origin", aim, found ) || !found ) {
				common->Warning( "jkxQ3Convert: invalid aimed effect %d target '%s'", index, target );
				return false;
			}
			idVec3 direction( aim[ 0 ] - runner.origin[ 0 ], aim[ 1 ] - runner.origin[ 1 ],
							  aim[ 2 ] - runner.origin[ 2 ] );
			if ( direction.Normalize( ) == 0.0f ) {
				common->Warning( "jkxQ3Convert: aimed effect %d has a zero aim vector", index );
				return false;
			}
			const idMat3 axis = direction.ToAngles( ).ToMat3( );
			memcpy( runner.aimedEffectAxis, axis.ToFloatPtr( ), sizeof( runner.aimedEffectAxis ) );
			runner.tubeBurst = tubeBurst;
			if ( tubeBurst ) {
				++tubeEffectCount;
			} else {
				runner.coolantSteam		   = jet ? 2 : 1;
				runner.coolantSteamStartOn = flags == 0;
				++coolantSteamCount;
			}
			runners.entries.Append( runner );
			continue;
		}
		if ( walkwayTrail ) {
			idVec3 direction;
			if ( flags != 0 || entities.Entity( index )->pairCount != ( generatorTrail ? 5 : 4 ) || count != 1 ||
				 runner.wait != 0 || runner.delay != 0 || callback[ 0 ] != '\0' ||
				 runner.scriptTargetName[ 0 ] != '\0' || !hasRunnerOrigin ||
				 !ReadSourceEffectAim( entities, sourceTargets, index, work, runner.origin, runner.walkwayTrailAim,
									   direction ) ) {
				common->Warning( "jkxQ3Convert: invalid Post hall trail source or aim point" );
				return false;
			}
			const char *trailEffect =
				generatorTrail ? "effects/jk2/post_generator_trail" : "effects/jk2/post_hall_trail";
			const idDecl *trailDecl	  = declManager->FindType( DECL_EFFECT, trailEffect, false );
			if ( fileSystem->ReadFile( va( "%s.fx", trailEffect ), NULL ) > 0 && trailDecl != NULL &&
				 trailDecl->GetState( ) != DS_DEFAULTED ) {
				runner.walkwayTrailEffect = trailEffect;
			} else {
				common->Warning( "jkxQ3Convert: Post hall trail visuals require jk2-post-hall-trail" );
				if ( baseExitStem != NULL ) {
					return false;
				}
			}
			runner.walkwayTrail = true;
			runners.entries.Append( runner );
			++usableCount;
			common->Printf( "jkxQ3Convert: bound Post hall trail with visual=%d\n",
							int( runner.walkwayTrailEffect != NULL ) );
			continue;
		}
		if ( coreBeam ) {
			const entityString_t *effect = entities.Find( index, "fxFile" );
			float				  aim[ 3 ];
			idVec3				  direction;
			if ( flags != 1 || entities.Entity( index )->pairCount != 6 || !hasRunnerOrigin || effect == NULL ||
				 !entities.Equal( *effect, "env/beam" ) ||
				 !ReadSourceEffectAim( entities, sourceTargets, index, work, runner.origin, aim, direction ) ) {
				common->Warning( "jkxQ3Convert: invalid Post chamber core effect %d", index );
				return false;
			}
			if ( !FixedBeamReady( "materials/jk2/core_beam.mtr" ) ) {
				common->Warning( "jkxQ3Convert: deferred Post chamber core effect (run jk2-post-core-beam)" );
				continue;
			}
			// Raven FX_ORG2_FROM_TRACE traces along the authored direction for WORLD_SIZE.
			const float FX_MAX_TRACE_DIST	= 131072.0f;
			runner.coreBeam					= true;
			runner.fixedBeam				= true;
			runner.fixedBeamWait			= 200;
			for ( int axis = 0; axis < 3; ++axis ) {
				runner.fixedBeamEndpoint[ axis ] = runner.origin[ axis ] + direction[ axis ] * FX_MAX_TRACE_DIST;
			}
			runners.entries.Append( runner );
			++fixedBeamCount;
			continue;
		}
		if ( mouseBolt ) {
			const entityString_t *effect   = entities.Find( index, "fxFile" );
			constexpr int		  startOff = 1;
			idVec3				  direction;
			if ( flags != startOff || entities.Entity( index )->pairCount != 6 || !hasRunnerOrigin || effect == NULL ||
				 !entities.Equal( *effect, "env/kejim_bolts" ) ||
				 !ReadSourceEffectAim( entities, sourceTargets, index, work, runner.origin, runner.fixedBeamEndpoint,
									   direction ) ||
				 fileSystem->ReadFile( "materials/jk2/core_beam.mtr", NULL ) <= 0 ) {
				common->Warning( "jkxQ3Convert: invalid Base mouse bolt entity %d or missing core beam asset", index );
				return false;
			}
			campaignSoundContext_t sounds = { assets, sceneStem, runners.sounds };
			for ( int i = 0; i < 3; ++i ) {
				const char *sample = va( "sound/effects/green_lightning%d.mp3", i + 1 );
				if ( !CollectCampaignAudio( sounds, sample, ICARUS_SOUND_ATTENUATED, false,
											runner.mouseBoltSounds[ i ] ) ) {
					common->Warning( "jkxQ3Convert: missing Base mouse bolt cue '%s'", sample );
					return false;
				}
			}
			runner.fixedBeam	 = true;
			runner.mouseBolt	 = true;
			runner.fixedBeamWait = 200; // Raven SP_fx_runner default.
			runners.entries.Append( runner );
			++fixedBeamCount;
			continue;
		}
		if ( electricalBeam ) {
			const entityString_t *effect = entities.Find( index, "fxFile" );
			const bool			  wide	 = effect != NULL && entities.Equal( *effect, "env/huge_lightning" );
			float				  random = 0.0f;
			idVec3				  direction;
			if ( !hasRunnerOrigin || ( flags != 0 && flags != 1 ) || effect == NULL ||
				 ( !wide && !entities.Equal( *effect, "env/electricity" ) ) ||
				 !entities.Scalar( index, "random", random, found ) || random < 0 || random > 10000 ||
				 !ReadSourceEffectAim( entities, sourceTargets, index, work, runner.origin, runner.fixedBeamEndpoint,
									   direction ) ) {
				common->Warning( "jkxQ3Convert: invalid generator electrical effect %d", index );
				return false;
			}
			runner.fixedBeam		  = true;
			runner.electricalBeam	  = true;
			runner.electricalBeamWide = wide;
			runner.inactive			  = flags == 1;
			runner.fixedBeamWait	  = runner.delay > 0 ? int( runner.delay ) : 200;
			runner.fixedBeamRandom	  = int( random );
			runners.entries.Append( runner );
			++fixedBeamCount;
			continue;
		}
		if ( sourceBeam ) {
			char  endpoint[ 128 ];
			float damage   = 0;
			float random   = 0;
			float duration = 0;
			if ( flags != 1 || runner.targetName[ 0 ] == '\0' || runner.delay != 0 || runner.wait < 0 ||
				 entities.Find( index, "origin" ) == NULL || entities.Find( index, "fxFile" ) != NULL ||
				 entities.Find( index, "fxFile2" ) != NULL || !entities.Scalar( index, "damage", damage, found ) ||
				 damage < 0 || damage > 10000 || damage != float( int( damage ) ) ||
				 !entities.Scalar( index, "random", random, found ) || random < 0 || random > runner.wait ||
				 !entities.Scalar( index, "duration", duration, found ) || duration < -1 || duration > 600 ||
				 !RunnerText( entities, index, "target", endpoint, sizeof( endpoint ) ) || endpoint[ 0 ] == '\0' ||
				 fileSystem->ReadFile( "materials/jk2/target_beam.mtr", NULL ) <= 0 ) {
				common->Warning( "jkxQ3Convert: deferred source beam %d (unsupported settings or missing beam asset)",
								 index );
				continue;
			}
			int targetIndex = -1;
			for ( int i = 0; i < entities.Count( ); ++i ) {
				const uint64_t charge = uint64_t( entities.Entity( i )->pairCount ) + 1;
				if ( charge > work ) {
					return false;
				}
				work -= charge;
				const entityString_t *name = entities.Find( i, "targetname" );
				if ( name != NULL && entities.Equal( *name, endpoint ) ) {
					if ( targetIndex >= 0 ) {
						targetIndex = -1;
						break;
					}
					targetIndex = i;
				}
			}
			const entityString_t *targetClass = entities.Find( targetIndex, "classname" );
			const kejimBeamTrain_t *movingTarget = profiles.beam.Find( targetIndex );
			if ( movingTarget != NULL && targetClass != NULL && entities.Equal( *targetClass, "func_train" ) &&
				 strcmp( endpoint, movingTarget->alias ) == 0 ) {
				idStr::Copynz( runner.movingBeamTarget, endpoint, sizeof( runner.movingBeamTarget ) );
			} else if ( targetClass == NULL || !entities.Equal( *targetClass, "info_null" ) ||
						!entities.Vector( targetIndex, "origin", runner.fixedBeamEndpoint, found ) || !found ) {
				common->Warning( "jkxQ3Convert: deferred source beam %d endpoint '%s' (unsupported target)", index,
								 endpoint );
				continue;
			}
			runner.fixedBeam	   = true;
			runner.fixedBeamDamage = int( damage );
			runner.fixedBeamWait   = int( runner.wait * 1000.0f + 0.5f );
			runner.fixedBeamRandom = int( random * 1000.0f + 0.5f );
			runners.entries.Append( runner );
			if ( runner.movingBeamTarget[ 0 ] == '\0' ) {
				++fixedBeamCount;
			} else {
				++movingBeamCount;
			}
			continue;
		}
		if ( cameraTrackCorner ) {
			const bool	first = index == 1655;
			const char *next  = first ? "fyyar_pan_track2" : "";
			if ( flags != 0 || callback[ 0 ] != '\0' || runner.delay != 0.0f || runner.wait != 0.0f ||
				 entities.Entity( index )->pairCount != ( first ? 4 : 3 ) ||
				 !RunnerText( entities, index, "target", runner.relayTarget, sizeof( runner.relayTarget ) ) ||
				 strcmp( runner.relayTarget, next ) != 0 || !hasRunnerOrigin ) {
				common->Warning( "jkxQ3Convert: deferred Base camera track corner %d (unexpected source fields)",
								 index );
				continue;
			}
			runner.cameraTrackCorner = true;
			runners.entries.Append( runner );
			continue;
		}
		if ( refTag ) {
			if ( runner.targetName[ 0 ] == '\0' || flags != 0 || callback[ 0 ] != '\0' ) {
				common->Warning( "jkxQ3Convert: deferred ref_tag entity %d (unsupported name or flags)", index );
				continue;
			}
			if ( !ReadReferenceTag( entities, index, runner, work ) ) {
				return false;
			}
			runners.entries.Append( runner );
			continue;
		}
		if ( navGoalSize != 0 ) {
			if ( runner.targetName[ 0 ] == '\0' || flags > 1 || callback[ 0 ] != '\0' ||
				 !entities.Scalar( index, "radius", runner.navGoalRadius, found ) || runner.navGoalRadius < 0 ||
				 runner.navGoalRadius > 4096 || ( navGoalSize != 16 && runner.navGoalRadius != 0 ) ) {
				common->Warning( "jkxQ3Convert: deferred navgoal entity %d (invalid name, radius or flags)", index );
				continue;
			}
			runner.navGoalSize	  = navGoalSize;
			runner.navGoalSolidOK = int( flags ) == 1;
			runners.entries.Append( runner );
			++navGoalCount;
			continue;
		}
		runner.inactive = !counter && ( int( flags ) & 128 ) != 0;
		if ( sourceGlass ) {
			campaignSoundContext_t sounds = { assets, sceneStem, runners.sounds };
			if ( !ReadGlass( bsp, entities, index, runner, sounds ) ) {
				return false;
			}
			if ( !callback[ 0 ] ) {
				runners.entries.Append( runner );
				++usableCount;
				continue;
			}
			runner.usableCallback = true;
		}
		if ( dangerBlock ) {
			char	   modelName[ 32 ];
			bspModel_t model;
			char	  *end;
			if ( flags != 0 || count != 1 || runner.wait != 0 || runner.delay != 0 ||
				 idStr::Icmpn( runner.scriptTargetName, "block", 5 ) != 0 || entities.Find( index, "origin" ) == NULL ||
				 entities.Find( index, "angles" ) != NULL || entities.Find( index, "angle" ) != NULL ||
				 entities.Find( index, "speed" ) != NULL || entities.Find( index, "model2" ) != NULL ||
				 entities.Find( index, "target" ) != NULL ||
				 !RunnerText( entities, index, "model", modelName, sizeof( modelName ) ) || modelName[ 0 ] != '*' ) {
				common->Warning( "jkxQ3Convert: invalid Base danger block %d", index );
				return false;
			}
			const long modelIndex = strtol( modelName + 1, &end, 10 );
			if ( *end != '\0' || modelIndex <= 0 || modelIndex >= bsp.RecordCount( LUMP_MODELS ) ||
				 !bsp.ReadModel( int( modelIndex ), model ) || model.brushCount <= 0 || model.surfaceCount <= 0 ) {
				common->Warning( "jkxQ3Convert: invalid Base danger block %d brush model", index );
				return false;
			}
			for ( int slot = 0; slot < 3; ++slot ) {
				float value = 0.0f;
				if ( !entities.Scalar( index, va( "parm%d", slot + 1 ), value, found ) || !found ||
					 !( value >= -32.0f && value <= 192.0f ) || value != float( int( value ) ) ) {
					common->Warning( "jkxQ3Convert: invalid Base danger block %d parameter %d", index, slot + 1 );
					return false;
				}
				runner.numericParms[ slot ] = int( value );
			}
			if ( !boundDangerBlockScript ) {
				const char *const	path = "scripts/kejim_base/block_move.ibi";
				assetReference_t	reference;
				icarusView_t		script;
				icarusTranslation_t result = { };
				translated.Clear( false );
				if ( !assets.Find( path, reference ) || !assets.Read( reference, bytes, 4096 ) ||
					 !script.Open( bytes.Ptr( ), bytes.Num( ) ) || script.Count( ) > 64 ||
					 !WriteIcarusScript( script, "danger_block_move", &translated, result ) ) {
					common->Warning( "jkxQ3Convert: failed Base danger block callback at opcode %u, byte %d",
									 result.opcode, result.offset );
					return false;
				}
				const uint64_t scriptWork = uint64_t( bytes.Num( ) ) * 3 + assets.Diagnostic( ).references;
				const int	   length	  = translated.Length( );
				if ( scriptWork > work || length > RUNNER_SCRIPT_LIMIT - runners.script.Length( ) ||
					 runners.script.Write( translated.GetDataPtr( ), length ) != length ) {
					return false;
				}
				work -= scriptWork;
				boundDangerBlockScript = true;
			}
			runner.scriptedMover	= true;
			runner.moverUseCallback = true;
			runner.usableModel		= int( modelIndex );
			runner.numericParmCount = 3;
			idStr::Copynz( runner.sourceScript, "scripts/kejim_base/block_move.ibi", sizeof( runner.sourceScript ) );
			runners.entries.Append( runner );
			++usableCount;
			++dangerBlockCount;
			continue;
		}
		if ( usable && index == 189 && sourceModel != NULL && entities.Equal( *sourceModel, "*73" ) ) {
			const entityString_t *target = entities.Find( index, "target" );
			float				  health;
			if ( target == NULL || !entities.Equal( *target, "trig_field2" ) ||
				 entities.Entity( index )->pairCount != 4 || !entities.Scalar( index, "health", health, found ) ||
				 !found || health != 1 || !ReadShotSwitch( bsp, 73, runner ) ) {
				common->Warning( "jkxQ3Convert: invalid Base shot-only field switch" );
				return false;
			}
			runner.shotSwitch = true;
			idStr::Copynz( runner.relayTarget, "trig_field2", sizeof( runner.relayTarget ) );
			runners.entries.Append( runner );
			++usableCount;
			continue;
		}
		if ( usable && strcmp( runner.targetName, "block_jan" ) == 0 ) {
			char		modelName[ 32 ];
			int			modelIndex;
			bspModel_t	model;
			bspBrush_t	brush;
			bspShader_t shader;
			if ( flags != 1 || entities.Entity( index )->pairCount != 4 ||
				 !RunnerText( entities, index, "model", modelName, sizeof( modelName ) ) || modelName[ 0 ] != '*' ||
				 !ModelIndex( modelName + 1, bsp.RecordCount( LUMP_MODELS ), modelIndex ) || modelIndex == 0 ||
				 !bsp.ReadModel( modelIndex, model ) || model.surfaceCount != 0 || model.brushCount != 1 ||
				 !bsp.ReadBrush( model.firstBrush, brush ) || brush.sideCount != 6 ||
				 !bsp.ReadShader( brush.shader, shader ) ||
				 strcmp( shader.name, "textures/system/do_not_enter" ) != 0 ||
				 shader.contents !=
					 ( raven::CONTENTS_BOTCLIP | raven::CONTENTS_DETAIL | raven::CONTENTS_TRANSLUCENT ) ) {
				common->Warning( "jkxQ3Convert: cannot export Jan navigation obstacle %d (source contract)", index );
				return false;
			}
			for ( int i = 0; i < brush.sideCount; ++i ) {
				bspBrushSide_t side;
				if ( !bsp.ReadBrushSide( brush.firstSide + i, side ) || side.shader != brush.shader ) {
					common->Warning( "jkxQ3Convert: Jan navigation obstacle %d has unexpected brush sides", index );
					return false;
				}
			}
			runner.navigationObstacleModel = modelIndex;
			runners.entries.Append( runner );
			continue;
		}
		if ( breakable && index == 138 && strcmp( runner.targetName, "aim_at_door" ) == 0 ) {
			char		modelName[ 32 ];
			float		health;
			bspModel_t	model;
			bspBrush_t	brush;
			bspShader_t shader;
			if ( flags != 1 || entities.Entity( index )->pairCount != 6 || runner.scriptTargetName[ 0 ] != '\0' ||
				 callback[ 0 ] != '\0' || !hasRunnerOrigin || !entities.Scalar( index, "health", health, found ) ||
				 !found || health != 75 || !RunnerText( entities, index, "model", modelName, sizeof( modelName ) ) ||
				 strcmp( modelName, "*52" ) != 0 || !bsp.ReadModel( 52, model ) || model.surfaceCount != 0 ||
				 model.brushCount != 1 || !bsp.ReadBrush( model.firstBrush, brush ) || brush.sideCount != 6 ||
				 !bsp.ReadShader( brush.shader, shader ) || idStr::Icmp( shader.name, "textures/system/nodraw" ) != 0 ||
				 shader.contents != raven::CONTENTS_TRANSLUCENT ||
				 shader.surfaceFlags != ( raven::SURF_NODRAW | raven::SURF_NOMARKS ) ) {
				common->Warning( "jkxQ3Convert: invalid Post door aim prop %d (source contract)", index );
				return false;
			}
			const float bounds[ 2 ][ 3 ] = { { -8, -8, -4 }, { 8, 8, 12 } };
			for ( int i = 0; i < 6; ++i ) {
				const int	   axis		= i / 2;
				const bool	   positive = ( i & 1 ) != 0;
				bspBrushSide_t side;
				bspPlane_t	   plane;
				if ( model.minimum[ axis ] != bounds[ 0 ][ axis ] || model.maximum[ axis ] != bounds[ 1 ][ axis ] ||
					 !bsp.ReadBrushSide( brush.firstSide + i, side ) || side.shader != brush.shader ||
					 side.surface != -1 || !bsp.ReadPlane( side.plane, plane ) ||
					 plane.distance != ( positive ? bounds[ 1 ][ axis ] : -bounds[ 0 ][ axis ] ) ) {
					common->Warning( "jkxQ3Convert: invalid Post door aim prop %d brush side %d", index, i );
					return false;
				}
				for ( int component = 0; component < 3; ++component ) {
					if ( plane.normal[ component ] != ( component == axis ? ( positive ? 1 : -1 ) : 0 ) ) {
						common->Warning( "jkxQ3Convert: invalid Post door aim prop %d brush normal %d", index, i );
						return false;
					}
				}
			}
			// The authored nodraw volume supplies an aim origin but is absent from Raven movement and shot masks.
			runner.aimPropModel = 52;
			runners.entries.Append( runner );
			++usableCount;
			continue;
		}
		if ( staticUse || usable || door || breakable || scriptedMover || wall ) {
			const char *scriptTarget = runner.scriptTargetName;
			const bool	towerPedestal	  = scriptedMover && index == 86 && strcmp( scriptTarget, "tower" ) == 0;
			const bool	towerElevator	  = scriptedMover && index == 378 && strcmp( scriptTarget, "elevator" ) == 0;
			const bool	towerMover		  = towerPedestal || towerElevator;
			const int	sourceCrusherFlag = 8;
			const bool	hologramIdle = idStr::Icmp( scriptTarget, "mon_mothma_idle" ) == 0;
			const bool	hologramBack = idStr::Icmp( scriptTarget, "mon_mothma_back" ) == 0;
			const bool	hologram =
				usable && !frameStatic &&
				( hologramIdle || hologramBack || idStr::Icmp( scriptTarget, "mon_mothma_talking" ) == 0 ||
				  idStr::Icmp( scriptTarget, "mon_mothma_talking2" ) == 0 ||
				  idStr::Icmp( scriptTarget, "mon_mothma_fadein" ) == 0 ||
				  idStr::Icmp( scriptTarget, "mon_mothma_fadeout" ) == 0 );
			const bool laserBreakable = breakable && flags == 1 &&
										( ( index == 145 && strcmp( runner.targetName, "laser_window" ) == 0 ) ||
										  ( index == 158 && strcmp( runner.targetName, "door_corner" ) == 0 ) ||
										  ( index == 163 && strcmp( runner.targetName, "laser_border3" ) == 0 ) ||
										  ( index == 164 && strcmp( runner.targetName, "laser_border2" ) == 0 ) ||
										  ( index == 165 && strcmp( runner.targetName, "laser_border1" ) == 0 ) );
			const bool walkwaySupport =
				breakable && flags == 1 && index == 1 && strcmp( runner.targetName, "walkway2" ) == 0;
			const bool hallwaySkin =
				breakable && flags == 1 && index == 1772 && strcmp( runner.targetName, "bhall_brake" ) == 0;
			const postWalkwayBrush_t *walkway = breakable || usable ? profiles.walkway.Find( index ) : NULL;
			if ( walkway && ( walkway->replacement != usable || strcmp( walkway->alias, runner.targetName ) ) ) {
				return false;
			}
			const bool brokenPipes =
				usable && index >= 13 && index <= 15 && strcmp( runner.targetName, "broken_pipes" ) == 0;
			const bool walkwayFloor			   = walkway != NULL && !walkway->replacement;
			const bool walkwayHall2b		   = breakable && index == 1781 && IsKejimPostExit( entities );
			const bool walkwayChunk			   = breakable && index == 1780 && IsKejimPostExit( entities ) &&
												 strcmp( runner.targetName, "hall2_chunk1" ) == 0;
			const bool activationOnlyBreakable =
				laserBreakable || walkwaySupport || hallwaySkin || walkwayFloor || walkwayHall2b || walkwayChunk;
			constexpr int thinBreakableFlag = 8;
			constexpr int saberOnlyBreakableFlag = 16;
			constexpr int noExplosionBreakableFlag = 2048;
			const bool	  thinBreakable		= breakable && ( int( flags ) & thinBreakableFlag ) != 0;
			const int	  breakableFlags =
				walkwayFloor ? walkway->flags
							 : ( activationOnlyBreakable
									 ? 1
									 : 32 | thinBreakableFlag | saberOnlyBreakableFlag | noExplosionBreakableFlag );
			const bool generatorSwitch =
				usable && index == 234 && flags == 64 && entities.Find( index, "target" ) != NULL;
			const bool securityToggleReceiver = usable && flags == 1 &&
												( strcmp( runner.targetName, "toggle_panel1_off" ) == 0 ||
												  strcmp( runner.targetName, "toggle_panel2_off" ) == 0 );
			const bool securityToggleSwitch	  = usable && flags == 64 &&
												( strcmp( runner.targetName, "toggle_panel1_on" ) == 0 ||
												  strcmp( runner.targetName, "toggle_panel2_on" ) == 0 );
			char	   monitorTarget[ 128 ];
			const bool securityMonitor =
				usable && index == 52 && flags == ( 8 | 64 ) && haveSecurityBundle &&
				RunnerText( entities, index, "target", monitorTarget, sizeof( monitorTarget ) ) &&
				idStr::Icmp( monitorTarget, "sec_cam1" ) == 0;
			const bool mouseSwitch = usable && index == 81 && flags == 64 && strcmp( runner.targetName, "poot1" ) == 0;
			const char *comboColor	= !usable		 ? NULL
									  : index == 266 ? "red"
									  : index == 935 ? "blue"
									  : index == 937 ? "green"
													 : NULL;
			const bool	comboSwitch = comboColor != NULL && flags == ( 8 | 64 ); // ALWAYS_ON | PLAYER_USE.
			const int  supplyIndex = index == 1605 ? 1 : index == 1611 ? 2 : index == 1617 ? 3 : index == 1623 ? 4 : 0;
			const int  supplyFlags = 32 | 64; // Raven GOODIE and PLAYER_USE.
			const bool supplyDoor  = door && supplyIndex != 0 && flags == supplyFlags;
			constexpr int startOffForceField = 1 | 16;
			const int	  usableFlags		 = ( staticUse || wall ) ? 65535 : ( usable ? 255 : 1 );
			char modelName[ 32 ];
			if ( ( int( flags ) &
				   ~( door ? doorStartOpen | doorCrusher | doorLocked | doorToggle | ( supplyDoor ? supplyFlags : 0 )
						   : ( breakable	? breakableFlags
							   : towerMover ? sourceCrusherFlag
											: usableFlags ) ) ) != 0 ||
				 ( !door && !usable && !staticUse && !wall && callback[ 0 ] != '\0' ) ||
				 ( !scriptedMover && !hologram && !walkwayHall2b && !staticUse && !wall &&
				   ( runner.origin[ 0 ] != 0 || runner.origin[ 1 ] != 0 || runner.origin[ 2 ] != 0 ) ) ||
				 ( !breakable && !usable && !staticUse && !wall && entities.Find( index, "health" ) != NULL ) ||
				 !RunnerText( entities, index, "model", modelName, sizeof( modelName ) ) || modelName[ 0 ] != '*' ) {
				common->Warning( "jkxQ3Convert: deferred usable entity %d (unsupported source fields)", index );
				continue;
			}
			char	  *end;
			const long modelIndex = strtol( modelName + 1, &end, 10 );
			bspModel_t model;
			if ( modelIndex <= 0 || modelIndex >= bsp.RecordCount( LUMP_MODELS ) || *end != '\0' ||
				 !bsp.ReadModel( int( modelIndex ), model ) ||
				 ( !examinerMover && !radarDishClip && !comboSwitch && !usable && !staticUse && !wall &&
				   model.surfaceCount <= 0 && !( walkwayFloor && walkway->surfaceCount == 0 ) &&
				   !( brokenPipes && index == 13 ) ) ||
				 ( model.brushCount == 0 && !usable && !staticUse && !wall && !hallwaySkin && !thinBreakable ) ) {
				common->Warning( "jkxQ3Convert: deferred usable entity %d (invalid brush model)", index );
				continue;
			}
			const bool brushlessShield = usable && flags == startOffForceField && IsBrushlessForceField( bsp, model );
			if ( usable && flags == startOffForceField && !brushlessShield && model.brushCount == 0 ) {
				continue;
			}
			if ( brushlessShield ) {
				runner.projectileShield = true;
				runner.inactive			= true;
				runner.usableModel		= int( modelIndex );
				runners.entries.Append( runner );
				++usableCount;
				continue;
			}
			if ( brokenPipes ) {
				const bool clipOnly	 = index == 13;
				const bool startsOff = index != 14;
				if ( modelIndex != index - 8 || flags != int( startsOff ) ||
					 entities.Entity( index )->pairCount != ( startsOff ? 4 : 3 ) ||
					 model.firstSurface != ( index == 15 ? 13151 : 13147 ) ||
					 model.surfaceCount != ( clipOnly	   ? 0
											 : index == 14 ? 4
														   : 2 ) ||
					 model.firstBrush != ( clipOnly ? 6142 : 6143 ) || model.brushCount != int( clipOnly ) ) {
					common->Warning( "jkxQ3Convert: invalid Post broken pipes model %d", index );
					return false;
				}
				if ( clipOnly ) {
					bspBrush_t	brush;
					bspShader_t shader;
					if ( work == 0 || !bsp.ReadBrush( model.firstBrush, brush ) || brush.sideCount != 6 ||
						 !bsp.ReadShader( brush.shader, shader ) ||
						 strcmp( shader.name, "textures/system/clip" ) != 0 ||
						 shader.contents != ( raven::CONTENTS_TRANSLUCENT | raven::CONTENTS_PLAYERCLIP |
											  raven::CONTENTS_MONSTERCLIP ) ) {
						common->Warning( "jkxQ3Convert: invalid Post broken pipes actor clip" );
						return false;
					}
					--work;
					runner.toggleActorClipModel = int( modelIndex );
					runner.inactive				= startsOff;
					runners.entries.Append( runner );
					++usableCount;
					continue;
				}
			}
			if ( walkway != NULL ) {
				if ( flags != walkway->flags || modelIndex != walkway->model ||
					 model.firstSurface != walkway->firstSurface || model.surfaceCount != walkway->surfaceCount ||
					 model.firstBrush != walkway->firstBrush || model.brushCount != walkway->brushCount ||
					 entities.Entity( index )->pairCount != 4 || uint64_t( model.brushCount ) > work ) {
					common->Warning( "jkxQ3Convert: invalid Post first walkway source brush %d", index );
					return false;
				}
				work -= uint64_t( model.brushCount );
				const bool collisionFree = model.surfaceCount == 0;
				for ( int brushIndex = 0; brushIndex < model.brushCount; ++brushIndex ) {
					bspBrush_t	brush;
					bspShader_t shader;
					if ( !bsp.ReadBrush( model.firstBrush + brushIndex, brush ) ||
						 !bsp.ReadShader( brush.shader, shader ) ||
						 ( collisionFree ? shader.contents != raven::CONTENTS_TRANSLUCENT || brush.sideCount != 12 ||
											   strcmp( shader.name, "textures/system/nodraw" ) != 0
										 : shader.contents != ( raven::CONTENTS_SOLID | raven::CONTENTS_OPAQUE ) ) ) {
						common->Warning( "jkxQ3Convert: unverified Post first walkway collision %d", index );
						return false;
					}
				}
				if ( collisionFree ) {
					// Keep the authored USE receiver without turning a translucent-only brush into solid clip.
					runner.noDrawBreakable = true;
					runner.breakable	   = true;
					runners.entries.Append( runner );
					++usableCount;
					continue;
				}
			}
			if ( comboSwitch ) {
				if ( modelIndex != ( index == 266	? 109
									 : index == 935 ? 226
													: 227 ) ||
					 model.brushCount != 1 || model.surfaceCount != 0 || runner.wait != 0.3f ||
					 entities.Entity( index )->pairCount != 6 ||
					 strcmp( runner.targetName, va( "%s_code_panel", comboColor ) ) != 0 ||
					 !RunnerText( entities, index, "target", runner.relayTarget, sizeof( runner.relayTarget ) ) ||
					 strcmp( runner.relayTarget, va( "run_%s_combo", comboColor ) ) != 0 ) {
					common->Warning( "jkxQ3Convert: invalid Post confirmation panel %d", index );
					return false;
				}
				runner.triggerModel		= int( modelIndex );
				runner.alwaysOnUseBrush = true;
				runner.aimUse			= true;
				runners.entries.Append( runner );
				++usableCount;
				continue;
			}
			runner.usableModel = int( modelIndex );
			if ( usable && firstWalkwayPost ) {
				runner.aimUse				= IsConsoleDigit( runner.targetName ) && callback[ 0 ] != '\0';
				runner.consoleSymbolOverlay = IsConsoleSymbolOverlay( runner.targetName );
			}
			if ( examinerMover ) {
				const entityString_t *model2 = entities.Find( index, "model2" );
				bspBrush_t			  brush;
				bspShader_t			  shader;
				if ( flags != 0 || !hasRunnerOrigin || entities.Entity( index )->pairCount != 5 ||
					 model.surfaceCount != 0 || model.brushCount != 1 || model2 == NULL ||
					 !entities.Equal( *model2, "models/map_objects/kejim/examiner.md3" ) ||
					 !entities.CopyString( *model2, runner.placedSource, sizeof( runner.placedSource ) ) ||
					 !bsp.ReadBrush( model.firstBrush, brush ) || !bsp.ReadShader( brush.shader, shader ) ||
					 strcmp( shader.name, "textures/system/physics_clip" ) != 0 ||
					 ( shader.contents & raven::CONTENTS_SOLID ) == 0 ) {
					common->Warning( "jkxQ3Convert: invalid Base examiner mover %d", index );
					return false;
				}
				for ( int axis = 0; axis < 3; ++axis ) {
					runner.placedScale[ axis ] = 1;
				}
				runner.scriptedMover = true;
				runners.entries.Append( runner );
				++usableCount;
				continue;
			}
			if ( walkwayHall2b ) {
				bspBrush_t			 brush;
				bspShader_t			 shader;
				campaignRunContext_t context = { assets, work };
				roffClip_t			 clip;
				if ( flags != 1 || entities.Entity( index )->pairCount != 6 ||
					 strcmp( runner.targetName, "hall2b" ) != 0 || strcmp( runner.scriptTargetName, "hall2b" ) != 0 ||
					 !hasRunnerOrigin || modelIndex != 412 || model.firstSurface != 14964 || model.surfaceCount != 4 ||
					 model.firstBrush != 6697 || model.brushCount != 1 || !bsp.ReadBrush( model.firstBrush, brush ) ||
					 brush.sideCount != 12 || !bsp.ReadShader( brush.shader, shader ) ||
					 strcmp( shader.name, "textures/impdetention/black_panel" ) != 0 ||
					 shader.contents != ( raven::CONTENTS_SOLID | raven::CONTENTS_OPAQUE ) ||
					 !LoadCampaignIcarusRun( "scripts/kejim_post/roff/tom_hall2b.rof", bytes,
											 20 + 60 * 32 + ROFF_NOTE_BYTES, &context ) ||
					 !ReadRoffClip( bytes.Ptr( ), bytes.Num( ), clip ) || clip.frameCount != 60 ||
					 clip.milliseconds != 50 ) {
					common->Warning( "jkxQ3Convert: invalid Post hall2b mover, collision or ROFF" );
					return false;
				}
				runner.scriptedMover	= true;
				runner.walkwayRoffBreak = true;
				runner.scriptedRoffs.Append( clip );
				runners.entries.Append( runner );
				++usableCount;
				continue;
			}
			if ( towerMover ) {
				char		soundSet[ 32 ];
				float		damage;
				bool		haveDamage;
				if ( classname == NULL || !entities.Equal( *classname, "func_static" ) || flags != sourceCrusherFlag ||
					 entities.Entity( index )->pairCount != 7 || runner.targetName[ 0 ] != '\0' || runner.wait != 0 ||
					 runner.delay != 0 || !hasRunnerOrigin || modelIndex != ( towerPedestal ? 35 : 149 ) ||
					 model.brushCount != ( towerPedestal ? 1 : 4 ) ||
					 model.surfaceCount != ( towerPedestal ? 6 : 32 ) ||
					 !RunnerText( entities, index, "soundset", soundSet, sizeof( soundSet ) ) ||
					 strcmp( soundSet, towerPedestal ? "pedestal" : "platform" ) != 0 ||
					 !entities.Scalar( index, "dmg", damage, haveDamage ) || !haveDamage ||
					 damage != ( towerPedestal ? 8.0f : 25.0f ) ) {
					common->Warning( "jkxQ3Convert: invalid Post tower mover %d (source contract)", index );
					return false;
				}
				const char *const	   cueSuffixes[] = { "start.mp3", "move_lp.wav", "stop.mp3" };
				campaignSoundContext_t sounds		 = { assets, sceneStem, runners.sounds };
				for ( int cue = 0; cue < 3; ++cue ) {
					char sample[ 96 ];
					idStr::snPrintf( sample, sizeof( sample ), "sound/movers/platforms/%s_%s", soundSet,
									 cueSuffixes[ cue ] );
					if ( !CollectCampaignAudio( sounds, sample, ICARUS_SOUND_ATTENUATED, false,
												runner.doorSounds[ cue ], cue == 1 ) ) {
						common->Warning( "jkxQ3Convert: missing Post tower sound '%s' on entity %d", sample, index );
						return false;
					}
				}
				runner.doorSoundSet	 = true;
				runner.doorDamage	 = damage;
				runner.scriptedMover = true;
				runners.entries.Append( runner );
				++usableCount;
				continue;
			}
			if ( forceField ) {
				bspSurface_t surface;
				bspShader_t	 shader;
				if ( model.brushCount != 1 || model.surfaceCount != 6 || ( int( flags ) & ~1 ) != 0 ||
					 !bsp.ReadSurface( model.firstSurface, surface ) || !bsp.ReadShader( surface.shader, shader ) ||
					 idStr::Icmp( shader.name, "textures/kejim/redfield1" ) != 0 ) {
					common->Warning( "jkxQ3Convert: invalid Post force field %d", index );
					return false;
				}
				runner.projectileShield = true;
				if ( coreField ) {
					bspBrush_t brush;
					if ( model.firstBrush != 6268 || model.firstSurface != 13433 ||
						 !bsp.ReadBrush( model.firstBrush, brush ) || brush.sideCount != 11 ||
						 brush.shader != surface.shader ||
						 shader.contents != ( raven::CONTENTS_SOLID | raven::CONTENTS_OPAQUE ) ) {
						common->Warning( "jkxQ3Convert: invalid Post core force-field collision hull" );
						return false;
					}
					runner.canonicalCoreShield = true;
				}
			}
			if ( cratePart ) {
				const int	crate = crateOffset / 6 + 1;
				const bool	lid	  = crateOffset % 6 == 2;
				const char *alias = va( "%s%d", lid ? "gdoor" : "gshelf", crate );
				if ( !scriptedMover || flags != 0 || runner.targetName[ 0 ] != '\0' ||
					 strcmp( runner.scriptTargetName, alias ) != 0 || entities.Entity( index )->pairCount != 4 ||
					 modelIndex != 335 + crate * 3 + ( lid ? 0 : 1 ) || model.brushCount != 1 ||
					 model.surfaceCount != ( lid ? 6 : 2 ) ) {
					common->Warning( "jkxQ3Convert: deferred Post supply crate part %d (source contract)", index );
					continue;
				}
			}
			if ( usable && index == 279 && idStr::Icmp( runner.targetName, "t360" ) == 0 ) {
				if ( modelIndex != 101 || model.brushCount != 1 || model.surfaceCount != 6 || flags != 0 ||
					 runner.delay != 0 || runner.wait != 0 || callback[ 0 ] != '\0' ||
					 !RunnerText( entities, index, "target", runner.relayTarget, sizeof( runner.relayTarget ) ) ||
					 idStr::Icmp( runner.relayTarget, "od" ) != 0 || entities.Find( index, "target2" ) != NULL ||
					 entities.Find( index, "endframe" ) != NULL ) {
					common->Warning( "jkxQ3Convert: invalid Base bridge relay 279" );
					return false;
				}
				runner.toggleBrushOutput = true;
				runners.entries.Append( runner );
				++usableCount;
				continue;
			}
			if ( securityToggleSwitch ) {
				if ( callback[ 0 ] != '\0' ||
					 !RunnerText( entities, index, "target", runner.relayTarget, sizeof( runner.relayTarget ) ) ) {
					return false;
				}
				runner.playerUseBrush = true;
				runners.entries.Append( runner );
				++usableCount;
				continue;
			}
			if ( securityMonitor ) {
				if ( modelIndex != 22 || runner.wait != 3 || runner.delay != 0 || callback[ 0 ] != '\0' ||
					 runner.targetName[ 0 ] != '\0' || runner.scriptTargetName[ 0 ] != '\0' ||
					 entities.Entity( index )->pairCount != 5 ) {
					common->Warning( "jkxQ3Convert: invalid Base security monitor %d", index );
					return false;
				}
				idStr::Copynz( runner.relayTarget, monitorTarget, sizeof( runner.relayTarget ) );
				runner.playerUseBrush = true;
				runners.entries.Append( runner );
				++usableCount;
				continue;
			}
			if ( mouseSwitch ) {
				if ( modelIndex != 26 || model.brushCount != 2 || model.surfaceCount != 7 ||
					 entities.Entity( index )->pairCount != 5 ||
					 !RunnerText( entities, index, "target", runner.relayTarget, sizeof( runner.relayTarget ) ) ||
					 strcmp( runner.relayTarget, "mousie1" ) != 0 ) {
					common->Warning( "jkxQ3Convert: invalid Base mouse-station switch %d", index );
					return false;
				}
				runner.playerUseBrush = true;
				runners.entries.Append( runner );
				++usableCount;
				continue;
			}
			if ( generatorSwitch ) {
				bspSurface_t surface;
				bspShader_t	 shader;
				if ( modelIndex != 78 || model.brushCount != 1 || model.surfaceCount != 1 ||
					 !bsp.ReadSurface( model.firstSurface, surface ) || !bsp.ReadShader( surface.shader, shader ) ||
					 idStr::Icmp( shader.name, "textures/kejim/keyport" ) != 0 || runner.wait != 0 ||
					 runner.delay != 0 || callback[ 0 ] != '\0' || runner.targetName[ 0 ] != '\0' ||
					 runner.scriptTargetName[ 0 ] != '\0' ||
					 !RunnerText( entities, index, "target", runner.relayTarget, sizeof( runner.relayTarget ) ) ||
					 strcmp( runner.relayTarget, "hurtbrushes_off" ) != 0 ||
					 entities.Find( index, "target2" ) != NULL || entities.Find( index, "endframe" ) != NULL ) {
					common->Warning( "jkxQ3Convert: deferred generator switch %d (unsupported source fields)", index );
					continue;
				}
				runner.playerUseBrush = true;
				runners.entries.Append( runner );
				++usableCount;
				continue;
			}
			if ( hologram ) {
				const char *expectedShader = "textures/video/mon_mothma";
				if ( hologramIdle ) {
					expectedShader = "textures/video/mon_mothma_idle";
				} else if ( hologramBack ) {
					expectedShader = "textures/video/mon_mothma_back";
				}
				bspSurface_t surface;
				bspShader_t	 shader;
				if ( flags != 0 || runner.wait != 0 || runner.delay != 0 || callback[ 0 ] != '\0' ||
					 runner.targetName[ 0 ] != '\0' || entities.Find( index, "origin" ) == NULL ||
					 entities.Find( index, "target" ) != NULL || entities.Find( index, "target2" ) != NULL ||
					 entities.Find( index, "model2" ) != NULL || entities.Find( index, "endframe" ) != NULL ||
					 entities.Find( index, "spawnscript" ) != NULL || entities.Find( index, "deathscript" ) != NULL ||
					 model.surfaceCount != 1 || !bsp.ReadSurface( model.firstSurface, surface ) ||
					 !bsp.ReadShader( surface.shader, shader ) || idStr::Icmp( shader.name, expectedShader ) != 0 ) {
					common->Warning( "jkxQ3Convert: deferred hologram panel %d (unsupported fields or material)",
									 index );
					continue;
				}
				runner.scriptedMover = true;
				runner.hologram		 = true;
				runners.entries.Append( runner );
				++usableCount;
				continue;
			}
			if ( scriptedMover ) {
				for ( const hallRoffBinding_t &binding : HALL_ROFF_BINDINGS ) {
					if ( index != binding.sourceEntity || strcmp( runner.scriptTargetName, binding.alias ) != 0 ) {
						continue;
					}
					campaignRunContext_t context = { assets, work };
					roffClip_t			 clip;
					if ( classname == NULL || !entities.Equal( *classname, "func_static" ) || flags != 0 ||
						 entities.Entity( index )->pairCount != 4 || runner.targetName[ 0 ] != '\0' ||
						 modelIndex != binding.model || model.brushCount != binding.brushCount ||
						 ( binding.frameCount == 160 && !IsKejimPostExit( entities ) ) ||
						 model.surfaceCount != binding.surfaceCount || !hasRunnerOrigin ||
						 !LoadCampaignIcarusRun( binding.archiveMember, bytes,
												 20 + ROFF_FRAME_LIMIT * 32 + ROFF_NOTE_BYTES, &context ) ||
						 !ReadRoffClip( bytes.Ptr( ), bytes.Num( ), clip ) || clip.frameCount != binding.frameCount ||
						 clip.milliseconds != 50 ) {
						common->Warning( "jkxQ3Convert: invalid Post hallway mover %d or ROFF '%s'", index,
										 binding.archiveMember );
						return false;
					}
					runner.scriptedRoffs.Append( clip );
					break;
				}
			}
			runner.scriptedMover = scriptedMover;
			runner.collisionOnlyMover = radarDishClip;
			// The authored chamber script reveals its digit controls after lowering the core.
			runner.inactive = runner.aimUse || ( int( flags ) & 1 ) != 0;
			if ( wall ) {
				if ( !ReadWall( flags, runner ) ) {
					return false;
				}
			} else if ( usable || staticUse ) {
				if ( !ReadBrushUse( entities, index, staticUse, flags, runner ) ) {
					common->Warning( "jkxQ3Convert: invalid brush use fields at %d", index );
					return false;
				}
				runner.securityDisplay = firstWalkwayPost && !runner.shaderEndFrame &&
										 ( strcmp( runner.targetName, "display_none" ) == 0 ||
										   strcmp( runner.targetName, "display_green" ) == 0 ||
										   strcmp( runner.targetName, "display_red" ) == 0 ||
										   strcmp( runner.targetName, "display_all" ) == 0 );
				// The chamber script reveals its digit controls after lowering the core.
				if ( runner.aimUse || runner.securityDisplay || runner.consoleSymbolOverlay || securityToggleReceiver ||
					 frameStatic ) {
					runner.worldBrush	= false;
					runner.shaderFrames = true;
					runner.inactive		= runner.aimUse || ( int( flags ) & 1 ) != 0;
				}
			}
			if ( breakable ) {
				if ( laserBreakable ) {
					const int expectedModel = index == 145	 ? 60
											  : index == 158 ? 61
											  : index == 163 ? 63
											  : index == 164 ? 64
															 : 65;
					if ( modelIndex != expectedModel || model.brushCount != 1 ||
						 entities.Find( index, "health" ) != NULL || entities.Find( index, "target" ) != NULL ) {
						common->Warning( "jkxQ3Convert: deferred laser breakable %d (unsupported source fields)",
										 index );
						continue;
					}
				}
				if ( ( walkwaySupport || hallwaySkin ) &&
					 ( modelIndex != ( walkwaySupport ? 1 : 404 ) ||
					   model.firstSurface != ( walkwaySupport ? 13141 : 14875 ) ||
					   model.surfaceCount != ( walkwaySupport ? 6 : 3 ) ||
					   model.brushCount != ( walkwaySupport ? 2 : 0 ) || entities.Entity( index )->pairCount != 4 ) ) {
					common->Warning( "jkxQ3Convert: invalid Post hall collapse brush %d", index );
					return false;
				}
				if ( walkwayChunk ) {
					if ( flags != 1 || modelIndex != 411 || model.firstSurface != 14954 || model.surfaceCount != 10 ||
						 model.firstBrush != 6693 || model.brushCount != 4 ||
						 entities.Entity( index )->pairCount != 4 ) {
						common->Warning( "jkxQ3Convert: invalid Post hall2_chunk1 source model" );
						return false;
					}
					for ( int brushIndex = 0; brushIndex < model.brushCount; ++brushIndex ) {
						bspBrush_t	brush;
						bspShader_t shader;
						if ( !bsp.ReadBrush( model.firstBrush + brushIndex, brush ) ||
							 !bsp.ReadShader( brush.shader, shader ) ||
							 ( shader.contents & raven::CONTENTS_SOLID ) == 0 ) {
							common->Warning( "jkxQ3Convert: invalid Post hall2_chunk1 solid hull %d", brushIndex );
							return false;
						}
					}
				}
				float health = activationOnlyBreakable ? 0.0f : 10.0f;
				if ( entities.Find( index, "paintarget" ) != NULL ) {
					int		   shield;
					char	   shieldModel[ 32 ];
					int		   shieldModelIndex;
					bspModel_t shieldBounds;
					if ( !RunnerText( entities, index, "paintarget", runner.painTarget, sizeof( runner.painTarget ) ) ||
						 !sourceTargets.FindUnique( runner.painTarget, work, shield ) ||
						 !RunnerText( entities, shield, "model", shieldModel, sizeof( shieldModel ) ) ||
						 shieldModel[ 0 ] != '*' ||
						 !ModelIndex( shieldModel + 1, bsp.RecordCount( LUMP_MODELS ), shieldModelIndex ) ||
						 !bsp.ReadModel( shieldModelIndex, shieldBounds ) ||
						 !IsBrushlessForceField( bsp, shieldBounds ) ) {
						common->Warning( "jkxQ3Convert: deferred breakable %d (unsupported pain target)", index );
						continue;
					}
					runner.externalBrushClip = true;
				}
				if ( runner.delay != 0 || runner.wait != 0 || entities.Find( index, "model2" ) != NULL ||
					 entities.Find( index, "splashDamage" ) != NULL || entities.Find( index, "splashRadius" ) != NULL ||
					 entities.Find( index, "team" ) != NULL || !entities.Scalar( index, "health", health, found ) ||
					 health < ( activationOnlyBreakable ? 0.0f : 1.0f ) || health > 100000.0f ||
					 health != float( int( health ) ) ||
					 !RunnerText( entities, index, "target", runner.relayTarget, sizeof( runner.relayTarget ) ) ) {
					common->Warning( "jkxQ3Convert: deferred breakable entity %d (unsupported damage or target fields)",
									 index );
					continue;
				}
				runner.breakable	   = true;
				runner.breakableSaberOnly	   = ( int( flags ) & saberOnlyBreakableFlag ) != 0;
				runner.breakableHeavy		   = !runner.breakableSaberOnly && ( int( flags ) & 32 ) != 0;
				runner.breakableNoExplosion	   = ( int( flags ) & noExplosionBreakableFlag ) != 0;
				runner.breakableHealth = int( health );
				runner.breakableThin   = thinBreakable;
				const entityString_t *material = entities.Find( index, "material" );
				runner.breakableGrate		   = material != NULL && entities.Equal( *material, "12" );
			}
			if ( door ) {
				runner.doorSpeed  = 400;
				runner.doorLip	  = 8;
				runner.doorDamage = 2;
				const entityString_t *team = entities.Find( index, "team" );
				const bool			  coolantDoor =
					( ( index == 286 && modelIndex == 108 ) || ( index == 287 && modelIndex == 109 ) ) &&
					team != NULL && entities.Equal( *team, "smalldoor" ) && flags == 0 && runner.wait == -1 &&
					idStr::Cmp( runner.targetName, "smalldoor" ) == 0 && entities.Entity( index )->pairCount == 7;
				const bool podDoor =
					( ( index == 308 && modelIndex == 121 ) || ( index == 309 && modelIndex == 122 ) ) &&
					team != NULL && entities.Equal( *team, "pod_door" ) && flags == 0 && runner.wait == 0 &&
					runner.targetName[ 0 ] == '\0' && entities.Entity( index )->pairCount == ( index == 308 ? 6 : 5 );
				if ( runner.delay != 0 || ( team != NULL && !coolantDoor && !podDoor ) ||
					 !RunnerText( entities, index, "target", runner.doorTargets[ 0 ],
								  sizeof( runner.doorTargets[ 0 ] ) ) ||
					 !RunnerText( entities, index, "opentarget", runner.doorTargets[ 1 ],
								  sizeof( runner.doorTargets[ 1 ] ) ) ||
					 !RunnerText( entities, index, "closetarget", runner.doorTargets[ 2 ],
								  sizeof( runner.doorTargets[ 2 ] ) ) ||
					 entities.Find( index, "target2" ) != NULL || entities.Find( index, "model2" ) != NULL ||
					 !entities.Scalar( index, "angle", runner.doorDirection, found ) ||
					 ( runner.doorDirection != -1 && runner.doorDirection != -2 &&
					   ( runner.doorDirection < 0 || runner.doorDirection > 360 ) ) ||
					 !entities.Scalar( index, "speed", runner.doorSpeed, found ) || runner.doorSpeed < 0 ||
					 !entities.Scalar( index, "lip", runner.doorLip, found ) ||
					 !entities.Scalar( index, "dmg", runner.doorDamage, found ) ) {
					common->Warning( "jkxQ3Convert: deferred door entity %d (unsupported mover fields)", index );
					continue;
				}
				if ( supplyDoor ) {
					const char *target = supplyIndex == 1 ? "goodie_use" : va( "goodie_use%d", supplyIndex );
					if ( modelIndex != 334 + supplyIndex * 3 || runner.doorDirection != -2 || runner.doorLip != 42 ||
						 runner.wait != -1 || runner.targetName[ 0 ] != '\0' ||
						 strcmp( runner.doorTargets[ 0 ], target ) != 0 || entities.Entity( index )->pairCount != 7 ) {
						common->Warning( "jkxQ3Convert: deferred Post supply door %d (source contract)", index );
						continue;
					}
					campaignSoundContext_t sounds = { assets, sceneStem, runners.sounds };
					if ( !CollectCampaignAudio( sounds, "sound/movers/goodie_fail.wav", ICARUS_SOUND_DEFAULT, false,
												runner.doorSupplySounds[ 0 ] ) ||
						 !CollectCampaignAudio( sounds, "sound/movers/goodie_pass.wav", ICARUS_SOUND_DEFAULT, false,
												runner.doorSupplySounds[ 1 ] ) ) {
						common->Warning( "jkxQ3Convert: missing Post supply door cues" );
						return false;
					}
					runner.doorSupplyKey = true;
				}
				if ( coolantDoor ) {
					if ( runner.doorDirection != ( index == 286 ? 360 : 180 ) ) {
						common->Warning( "jkxQ3Convert: deferred Base coolant door %d (unexpected direction)", index );
						continue;
					}
					idStr::Copynz( runner.doorTeam, "base_coolant_smalldoor", sizeof( runner.doorTeam ) );
					runner.doorTeamMember = index == 287;
					++coolantDoorCount;
				}
				if ( podDoor ) {
					const bool master = index == 308;
					if ( runner.doorDirection != ( master ? 270 : 90 ) ||
						 idStr::Cmp( runner.doorTargets[ 0 ], master ? "podenemies" : "" ) != 0 ) {
						common->Warning( "jkxQ3Convert: deferred Base pod door %d (unexpected direction or target)",
										 index );
						continue;
					}
					idStr::Copynz( runner.doorTeam, "base_pod_door", sizeof( runner.doorTeam ) );
					runner.doorTeamMember = !master;
					++podDoorCount;
				}
				runner.slidingDoor = true;
				runner.doorStartOpen	 = ( int( flags ) & doorStartOpen ) != 0;
				runner.externalBrushClip = runner.doorStartOpen;
				runner.doorLocked  = ( int( flags ) & doorLocked ) != 0;
				runner.doorCrusher = ( int( flags ) & doorCrusher ) != 0;
				runner.doorToggle  = ( int( flags ) & doorToggle ) != 0;
				if ( runner.wait == 0 ) {
					runner.wait = 2;
				}
				if ( runner.doorSpeed == 0 ) {
					runner.doorSpeed = 400;
				}
				if ( runner.doorDamage < 0 ) {
					runner.doorDamage = 0;
				}
			}
			if ( door || scriptedMover ) {
				char soundSet[ 128 ];
				if ( !RunnerText( entities, index, "soundset", soundSet, sizeof( soundSet ) ) ) {
					return false;
				}
				if ( soundSet[ 0 ] != '\0' ) {
					if ( !checkedDoorSounds ) {
						checkedDoorSounds = true;
						assetReference_t reference;
						if ( assets.Find( "sound/sound.txt", reference ) ) {
							idList<unsigned char> soundSetBytes;
							if ( !assets.Read( reference, soundSetBytes, MAX_DOOR_SOUND_FILE_BYTES ) ||
								 uint64_t( soundSetBytes.Num( ) ) > work ||
								 !doorSounds.Open( reinterpret_cast<const char *>( soundSetBytes.Ptr( ) ),
												   soundSetBytes.Num( ), true ) ) {
								return false;
							}
							work -= uint64_t( soundSetBytes.Num( ) );
						}
					}
					const int			   firstSound	= runners.sounds.Num( );
					campaignSoundContext_t soundContext = { assets, sceneStem, runners.sounds };
					runner.doorSoundSet =
						CollectDoorSounds( doorSounds, soundSet, runner, soundContext, scriptedMover );
					if ( !runner.doorSoundSet ) {
						runners.sounds.SetNum( firstSound );
						memset( runner.doorSounds, 0, sizeof( runner.doorSounds ) );
						common->Warning( "jkxQ3Convert: unresolved mover sound set '%s' on entity %d", soundSet,
										 index );
					}
				}
			}
			if ( ( !door && !usable && !staticUse && !wall ) || callback[ 0 ] == '\0' ) {
				runners.entries.Append( runner );
				++usableCount;
				continue;
			}
			runner.usableCallback = true;
		}
		if ( trigger ) {
			const int  playerOnly	= 1;
			const int  facing		= 2;
			const int  useButton	= 4;
			const int  npcOnly		= 16;
			const int  inactive		= 128;
			const int  triggerFlags = int( flags );
			const bool playerTouch	= ( triggerFlags & playerOnly ) != 0;
			const bool npcTouch		= !playerTouch && ( triggerFlags & npcOnly ) != 0;
			const bool anyActorTouch = !playerTouch && !npcTouch;
			char modelName[ 32 ];
			char	   noise[ 512 ];
			float	   hideRadius = 0;
			if ( !entities.Scalar( index, "radius", hideRadius, found ) ||
				 !RunnerText( entities, index, "model", modelName, sizeof( modelName ) ) || modelName[ 0 ] != '*' ||
				 ( triggerFlags & ~( playerOnly | facing | useButton | npcOnly | inactive | 2048 ) ) != 0 ||
				 ( !playerTouch && ( triggerFlags & ( facing | useButton ) ) != 0 ) ||
				 !RunnerText( entities, index, "NPC_targetname", runner.triggerNPCName,
							  sizeof( runner.triggerNPCName ) ) ||
				 !RunnerText( entities, index, "target2", runner.triggerExitTarget,
							  sizeof( runner.triggerExitTarget ) ) ||
				 ( runner.triggerExitTarget[ 0 ] != '\0' &&
				   ( triggerOnce || runner.wait < 0 ||
					 !entities.Scalar( index, "speed", runner.triggerExitDelay, found ) ||
					 runner.triggerExitDelay < 0 || runner.triggerExitDelay > 600 ) ) ||
				 !RunnerText( entities, index, "noise", noise, sizeof( noise ) ) || runner.origin[ 0 ] != 0 ||
				 runner.origin[ 1 ] != 0 || runner.origin[ 2 ] != 0 ||
				 !RunnerText( entities, index, "target", runner.relayTarget, sizeof( runner.relayTarget ) ) ||
				 ( !hideRadius && runner.relayTarget[ 0 ] == '\0' && callback[ 0 ] == '\0' && noise[ 0 ] == '\0' &&
				   !HasAmbientSet( entities, index ) ) ||
				 !entities.Scalar( index, "random", runner.triggerRandom, found ) || runner.triggerRandom < 0 ||
				 ( runner.triggerRandom > 0 && runner.triggerRandom >= runner.wait ) ||
				 !entities.Scalar( index, "angle", runner.triggerYaw, found ) ) {
				common->Warning( "jkxQ3Convert: deferred brush trigger entity %d (unsupported source fields)", index );
				continue;
			}
			char	  *end;
			const long modelIndex = strtol( modelName + 1, &end, 10 );
			bspModel_t model;
			if ( modelIndex <= 0 || modelIndex >= bsp.RecordCount( LUMP_MODELS ) || *end != '\0' ||
				 !bsp.ReadModel( int( modelIndex ), model ) || model.brushCount <= 0 ) {
				common->Warning( "jkxQ3Convert: deferred brush trigger entity %d (invalid brush model)", index );
				continue;
			}
			campaignSoundContext_t sounds = { assets, sceneStem, runners.sounds };
			if ( noise[ 0 ] != '\0' &&
				 !CollectCampaignSound( noise, 0, ICARUS_SOUND_ATTENUATED, runner.triggerSound, &sounds ) ) {
				common->Warning( "jkxQ3Convert: deferred brush trigger entity %d (unresolved sound)", index );
				continue;
			}
			runner.triggerModel	   = int( modelIndex );
			runner.triggerFlags		   = triggerFlags;
			runner.triggerFacing   = ( triggerFlags & facing ) != 0;
			runner.triggerUse	   = ( triggerFlags & useButton ) != 0;
			runner.aimUseReplacesTouch = firstWalkwayPost && runner.triggerUse &&
										 strcmp( runner.targetName, "code_panels" ) == 0 &&
										 IsConsoleDigit( runner.relayTarget );
			runner.triggerNPCOnly  = npcTouch;
			runner.triggerAnyActor = anyActorTouch;
			runner.triggerCallback = callback[ 0 ] != '\0';
			if ( triggerOnce || runner.wait < 0 ) {
				runner.wait = -1;
			}
			if ( !runner.triggerCallback ) {
				runners.entries.Append( runner );
				++triggerCount;
				continue;
			}
		}
		if ( worldTarget ) {
			runner.worldTarget	 = true;
			runner.relayCallback = true;
		} else if ( relay ) {
			if ( ( int( flags ) & ~128 ) != 0 ||
				 !RunnerText( entities, index, "target", runner.relayTarget, sizeof( runner.relayTarget ) ) ||
				 ( runner.relayTarget[ 0 ] == '\0' && !checkpoint ) ||
				 ( checkpoint && ( runner.targetName[ 0 ] == '\0' || flags != 0 || runner.delay != 0 ||
								   runner.wait != 0 || runner.relayTarget[ 0 ] != '\0' ) ) ) {
				common->Warning( "jkxQ3Convert: deferred relay entity %d (unsupported flags or missing target)",
								 index );
				++deferredRelays;
				continue;
			}
			runner.checkpoint		  = checkpoint;
			runner.changesActiveState = activate || deactivate;
			runner.activeState		  = activate;
			if ( callback[ 0 ] == '\0' ) {
				runners.entries.Append( runner );
				++relayCount;
				continue;
			}
			runner.relayCallback = true;
		}
		idStr			 path;
		assetReference_t reference;
		int				&deferredCallback = relay ? deferredRelays : deferred;
		const bool		 difficultyRunner = classname != NULL && entities.Equal( *classname, "target_scriptrunner" );
		const int		 difficultyShift  = 8;
		const int		 difficultyMask	  = 7 << difficultyShift;
		const int		 allowedFlags	  = 1 | 128 | ( difficultyRunner ? difficultyMask : 0 );
		if ( ( !trigger && !worldTarget && !runner.usableCallback && ( int( flags ) & ~allowedFlags ) != 0 ) ||
			 !CanonicalIcarusPath( callback, path ) || !assets.Find( path, reference ) ||
			 !assets.Read( reference, bytes, 1024u * 1024u ) ) {
			common->Warning( "jkxQ3Convert: deferred runner entity %d (unsupported flags or unavailable callback '%s')",
							 index, callback );
			++deferredCallback;
			continue;
		}
		if ( difficultyRunner ) {
			runner.excludedSkills = ( int( flags ) & difficultyMask ) >> difficultyShift;
		}
		const firstWalkwayCallback_t *walkway = firstWalkwayPost ? FirstWalkwayCallback( callbacks, index ) : NULL;
		if ( walkway != NULL &&
			 ( !difficultyRunner || entities.Entity( index )->pairCount != 4 || flags != 0 || count != 1 ||
			   runner.wait != 0 || runner.delay != 0 || runner.scriptTargetName[ 0 ] != '\0' ||
			   strcmp( runner.targetName, walkway->alias ) != 0 || path.Icmp( walkway->path ) != 0 ||
			   !hasRunnerOrigin || !FirstWalkwayCallbackIdentity( *walkway, bytes ) ) ) {
			common->Warning( "jkxQ3Convert: first walkway invalid source runner or callback hash %d '%s'", index,
							 path.c_str( ) );
			return false;
		}
		const mapRule_t *const *binding	  = profiles.callbacks.Find( index );
		const mapRule_t		   *policy	  = binding ? *binding : NULL;
		const idStr				operation = policy ? policy->set.GetString( "operation" ) : "";
		if ( policy && path.Icmp( va( "scripts/%s.ibi", policy->set.GetString( "script" ) ) ) ) {
			return policy->Error( "selected use script does not match the translated callback" );
		}
		const bool checkBigDoor	 = operation == "checkDoor";
		const bool finishBigDoor = operation == "finishDoor";
		if ( checkBigDoor || finishBigDoor ) {
			const char *alias = policy->set.GetString( "alias" );
			if ( !difficultyRunner || entities.Entity( index )->pairCount != 4 || flags != 0 || count != 1 ||
				 runner.wait != 0 || runner.delay != 0 || strcmp( runner.targetName, alias ) != 0 ||
				 runner.scriptTargetName[ 0 ] != '\0' || !hasRunnerOrigin ) {
				common->Warning( "jkxQ3Convert: invalid Post door check runner %d (source contract)", index );
				return false;
			}
		}
		if ( operation == "danger" ) {
			const int preset = policy->set.GetInt( "preset" );
			float	  value	 = 0.0f;
			if ( preset == 0 || classname == NULL || !entities.Equal( *classname, "target_scriptrunner" ) ||
				 idStr::Icmp( runner.targetName, va( "scenario%d", preset ) ) != 0 ||
				 !entities.Scalar( index, "parm1", value, found ) || !found || value != float( preset ) ) {
				common->Warning( "jkxQ3Convert: invalid Base danger scenario %d", index );
				return false;
			}
			runner.numericParmCount	 = 1;
			runner.numericParms[ 0 ] = preset;
		}
		const bool cinematic2 = operation == "comlink";
		const bool cinematic3 = operation == "crystalProp";
		if ( cinematic3 && !HaveCinematic3Actors( ) ) {
			common->Warning( "jkxQ3Convert: deferred runner %d (missing native cinematic3 actor bundle)", index );
			++deferredCallback;
			continue;
		}
		if ( ( cinematic2 && !HaveCinematicHandProp( CINEMATIC_COMLINK_MODEL ) ) ||
			 ( cinematic3 && !HaveCinematicHandProp( CINEMATIC_CRYSTAL_MODEL ) ) ) {
			common->Warning( "jkxQ3Convert: deferred runner %d (missing native cinematic hand prop bundle)", index );
			++deferredCallback;
			continue;
		}
		const uint64_t scriptWork = uint64_t( bytes.Num( ) ) * 3 + assets.Diagnostic( ).references;
		if ( scriptWork > work ) {
			return false;
		}
		work -= scriptWork;
		icarusView_t script;
		if ( !script.Open( bytes.Ptr( ), bytes.Num( ) ) || script.Count( ) > 2048 ) {
			common->Warning( "jkxQ3Convert: deferred runner entity %d (invalid or oversized callback '%s')", index,
							 path.c_str( ) );
			++deferredCallback;
			continue;
		}
		translated.Clear( false );
		char stem[ 32 ];
		const bool			 coolantCycle	 = operation == "coolant";
		const bool			 coolantShutdown = operation == "shutdown";
		const bool			 mouseZaps		 = operation == "zaps";
		idList<const char *> absentZapTargets;
		if ( mouseZaps && ( flags != 0 || count != 1 || runner.delay != 0 || runner.wait != 0 ||
							!ReadBaseMouseZapTargets( entities, work, absentZapTargets ) ) ) {
			common->Warning( "jkxQ3Convert: invalid Base mouse-zap runner or receivers" );
			return false;
		}
		if ( coolantCycle && ( !difficultyRunner || flags != 0 || count != 1 || runner.delay != 0 || runner.wait != 0 ||
							   idStr::Icmp( runner.targetName, policy->set.GetString( "alias" ) ) != 0 ) ) {
			common->Warning( "jkxQ3Convert: invalid Base coolant cycle runner" );
			return false;
		}
		idStr::snPrintf( stem, sizeof( stem ), coolantShutdown ? "runner_%d_source" : "runner_%d", index );
		icarusTranslation_t result;
		const int			   firstSound	= runners.sounds.Num( );
		campaignSoundContext_t soundContext = { assets, sceneStem, runners.sounds };
		bool				   translatedCallback =
			coolantCycle || mouseZaps
				? WriteIcarusTimedUseCycle( script, index, &translated, result, mouseZaps ? &absentZapTargets : NULL )
				: WriteIcarusScript( script, stem, &translated, result, CollectCampaignSound, &soundContext );
		if ( mouseZaps && !translatedCallback ) {
			common->Warning( "jkxQ3Convert: invalid Base mouse-zap callback (opcode %u at byte %d)", result.opcode,
							 result.offset );
			return false;
		}
		char failurePath[ 512 ] = { };
		if ( !translatedCallback && result.opcode == ravenIcarus::ID_RUN ) {
			runners.sounds.SetNum( firstSound );
			translated.Clear( false );
			campaignRunContext_t runContext = { assets, work };
			translatedCallback =
				WriteIcarusScriptWithRuns( script, path.c_str( ), stem, &translated, result, failurePath, work,
										   LoadCampaignIcarusRun, &runContext, CollectCampaignSound, &soundContext );
		}
		if ( !translatedCallback ) {
			runners.sounds.SetNum( firstSound );
			common->Warning( "jkxQ3Convert: deferred runner entity %d callback '%s' (opcode %u at byte %d)", index,
							 failurePath[ 0 ] != '\0' ? failurePath : path.c_str( ), result.opcode, result.offset );
			++deferredCallback;
			continue;
		}
		if ( operation == "busy" ) {
			idList<unsigned char> busyBytes;
			idFile_Memory		  busyScript;
			if ( !BindEncounterActorScript( assets, policy->set.GetString( "alternate" ),
											policy->set.GetString( "stem" ), boundJanBusy, busyBytes, busyScript, work,
											runners, &soundContext ) ) {
				return false;
			}
		}
		if ( operation == "rescue" ) {
			// The previous console scene suppresses combat until this rescue handoff.
			idStr scriptText;
			scriptText.Append( translated.GetDataPtr( ), translated.Length( ) );
			const char releasePose[] = "\tif ( !owner.jkxSetActor( \"SET_ANIM_HOLDTIME_BOTH\", 0 ) ) { return; }\n";
			if ( scriptText.Find( releasePose ) < 0 ) {
				return false;
			}
			scriptText.Replace( releasePose,
								"\tif ( !owner.jkxSetActor( \"SET_ANIM_HOLDTIME_BOTH\", 0 ) ) { return; }\n"
								"\tif ( !owner.jkxSetActor( \"SET_IGNOREENEMIES\", 0 ) ) { return; }\n" );
			translated.Clear( false );
			translated.Write( scriptText.c_str( ), scriptText.Length( ) );
		}
		if ( operation == "dish" ) {
			// Keep camera ownership in the switch thread, including when a mover command fails.
			idStr scriptText;
			scriptText.Append( translated.GetDataPtr( ), translated.Length( ) );
			const char camera[] = "if ( !sys.jkxCameraBegin( \"radar_cam\", 90.000 ) ) { return; }";
			const char dispatch[] =
				"owner.jkxAffect( \"radar_dish\", \"icarus_runner_256_affect_798\", \"runner_256:798\" );";
			if ( scriptText.Find( camera ) < 0 || scriptText.Find( dispatch ) < 0 ) {
				return false;
			}
			scriptText.Replace( "\tsys.firstPerson();\n", "" );
			scriptText.Replace( camera, "entity dish = sys.getEntity( \"q3_mover_352\" );\n"
										"\tif ( !dish || !sys.jkxCameraBegin( \"radar_cam\", 90.000 ) ) { return; }" );
			scriptText.Replace( dispatch, "icarus_runner_256_affect_798( dish );\n\tsys.firstPerson();" );
			translated.Clear( false );
			if ( translated.Write( scriptText.c_str( ), scriptText.Length( ) ) != scriptText.Length( ) ) {
				return false;
			}
			// Retail's target string has no receiver. The trigger's use script owns this action.
			runner.relayTarget[ 0 ] = '\0';
		}
		if ( coolantShutdown ) {
			static const char shutdownWrapper[] =
				"void icarus_runner_557( entity owner ) {\n"
				"\tif ( $q3_runner_1563 ) { $q3_runner_1563.setKey( \"inactive\", \"1\" ); }\n"
				"\ticarus_runner_557_source( owner );\n"
				"}\n";
			if ( translated.Write( shutdownWrapper, sizeof( shutdownWrapper ) - 1 ) != sizeof( shutdownWrapper ) - 1 ) {
				return false;
			}
		}
		mapScriptRunner_t skip = { };
		idFile_Memory	  skipTranslated;
		if ( cinematic2 || cinematic3 ) {
			const char			 *source = policy->set.GetString( "skip" );
			idStr				  skipPath;
			icarusInstruction_t	  registration;
			icarusMember_t		  field;
			icarusMember_t		  callbackPath;
			assetReference_t	  skipReference;
			idList<unsigned char> skipBytes;
			icarusView_t		  skipScript;
			icarusTranslation_t	  skipResult = { };
			char				  skipStem[ 32 ];
			idStr::snPrintf( skipStem, sizeof( skipStem ), "skip_runner_%d", index );
			if ( !script.ReadInstruction( icarusView_t::FIRST_INSTRUCTION, registration ) ||
				 registration.opcode != ravenIcarus::ID_SET || registration.flags != 0 ||
				 registration.memberCount != 2 || !script.ReadMember( registration, 0, field ) ||
				 field.Text( ) == NULL || idStr::Icmp( field.Text( ), "SET_CINEMATIC_SKIPSCRIPT" ) != 0 ||
				 !script.ReadMember( registration, 1, callbackPath ) || callbackPath.Text( ) == NULL ||
				 idStr::Icmp( callbackPath.Text( ), source ) != 0 || !CanonicalIcarusPath( source, skipPath ) ||
				 !assets.Find( skipPath, skipReference ) || !assets.Read( skipReference, skipBytes, 16384 ) ||
				 !skipScript.Open( skipBytes.Ptr( ), skipBytes.Num( ) ) || skipScript.Count( ) > 64 ||
				 !WriteIcarusScript( skipScript, skipStem, &skipTranslated, skipResult, CollectCampaignSound,
									 &soundContext ) ) {
				runners.sounds.SetNum( firstSound );
				common->Warning( "jkxQ3Convert: deferred runner %d: skip '%s' unavailable (opcode %u at byte %d)",
								 index, source, skipResult.opcode, skipResult.offset );
				++deferredCallback;
				continue;
			}
			const uint64_t skipWork = uint64_t( skipBytes.Num( ) ) * 3 + assets.Diagnostic( ).references;
			if ( skipWork > work || runners.entries.Num( ) - combatPointCount >= RUNNER_LIMIT - 2 ) {
				return false;
			}
			work -= skipWork;
			skip.sourceEntity  = index;
			skip.cinematicSkip = true;
			idStr::Copynz( skip.sourceScript, skipPath.c_str( ), sizeof( skip.sourceScript ) );
		}
		idFile_Memory crystalUp;
		if ( operation == "crystals" ) {
			const char			 *alternate = policy->set.GetString( "alternate" );
			assetReference_t	  upReference;
			idList<unsigned char> upBytes;
			icarusView_t		  upScript;
			icarusTranslation_t	  upResult = { };
			if ( count != -1 || flags != 0 || runner.delay != 0 || runner.wait != 0 ||
				 idStr::Icmp( runner.targetName, policy->set.GetString( "alias" ) ) != 0 ||
				 !assets.Find( alternate, upReference ) || !assets.Read( upReference, upBytes, 16384 ) ||
				 !upScript.Open( upBytes.Ptr( ), upBytes.Num( ) ) || upScript.Count( ) > 64 ||
				 !WriteIcarusScript( upScript, policy->set.GetString( "stem" ), &crystalUp, upResult,
									 CollectCampaignSound, &soundContext ) ) {
				common->Warning( "jkxQ3Convert: deferred runner %d: alternate '%s' unavailable (opcode %u at byte %d)",
								 index, alternate, upResult.opcode, upResult.offset );
				runners.sounds.SetNum( firstSound );
				++deferredCallback;
				continue;
			}
			const uint64_t upWork = uint64_t( upBytes.Num( ) ) * 3 + assets.Diagnostic( ).references;
			if ( upWork > work ) {
				return false;
			}
			work -= upWork;
			runner.crystalCallback = true;
		}
		if ( checkBigDoor ) {
			// The retail callback re-enables combat after Kyle's wait_here cue.
			// Restore perception without the SDK's unseen proximity acquisition.
			const char callback[] = "void icarus_runner_338_affect_1529( entity owner ) {\n";
			const char hold[] = "\tif ( !owner.jkxSetActor( \"SET_HOLD_DISABLE_ENEMY_PROXIMITY\", 1 ) ) { return; }\n";
			idStr	   scriptText;
			scriptText.Append( translated.GetDataPtr( ), translated.Length( ) );
			const int entry = scriptText.Find( callback );
			if ( entry < 0 || scriptText.Find( callback, true, entry + sizeof( callback ) - 1 ) >= 0 ) {
				common->Warning( "jkxQ3Convert: Post door wait callback changed" );
				return false;
			}
			scriptText.Insert( hold, entry + sizeof( callback ) - 1 );
			translated.Clear( false );
			if ( translated.Write( scriptText.c_str( ), scriptText.Length( ) ) != scriptText.Length( ) ) {
				return false;
			}
		}
		const int length = translated.Length( );
		const int skipLength = skipTranslated.Length( );
		const int crystalLength = crystalUp.Length( );
		if ( length + skipLength + crystalLength > RUNNER_SCRIPT_LIMIT - runners.script.Length( ) ||
			 ( crystalLength > 0 && runners.script.Write( crystalUp.GetDataPtr( ), crystalLength ) != crystalLength ) ||
			 runners.script.Write( translated.GetDataPtr( ), length ) != length ||
			 ( skipLength > 0 && runners.script.Write( skipTranslated.GetDataPtr( ), skipLength ) != skipLength ) ) {
			return false;
		}
		if ( skip.cinematicSkip ) {
			runners.entries.Append( skip );
		}
		if ( worldTarget || checkpoint ) {
			++relayCount;
		} else if ( trigger ) {
			++triggerCount;
		} else if ( runner.usableCallback ) {
			++usableCount;
		} else {
			runner.count = int( count );
		}
		runner.runOnActivator = !worldTarget && ( int( flags ) & 1 ) != 0;
		idStr::Copynz( runner.sourceScript, path.c_str( ), sizeof( runner.sourceScript ) );
		runners.entries.Append( runner );
		if ( cinematic3 ) {
			const int			  boundarySource = 232;
			const entityString_t *className		 = entities.Find( boundarySource, "classname" );
			const entityString_t *target		 = entities.Find( boundarySource, "targetname" );
			const entityString_t *destination	 = entities.Find( boundarySource, "mapname" );
			mapScriptRunner_t	  boundary		 = { };
			if ( className == NULL || !entities.Equal( *className, "target_level_change" ) || target == NULL ||
				 !entities.Equal( *target, "endlevel" ) || destination == NULL ||
				 !entities.Equal( *destination, "artus_mine" ) ||
				 !entities.Vector( boundarySource, "origin", boundary.origin, found ) || !found ||
				 runners.entries.Num( ) - combatPointCount >= RUNNER_LIMIT ) {
				common->Warning( "jkxQ3Convert: rejected authored Kejim Base exit 232" );
				return false;
			}
			boundary.sourceEntity	  = boundarySource;
			boundary.campaignBoundary = true;
			idStr::Copynz( boundary.targetName, "endlevel", sizeof( boundary.targetName ) );
			idStr::Copynz( boundary.nextMap, "artus_mine", sizeof( boundary.nextMap ) );
			runners.entries.Append( boundary );
			++relayCount;
		}
	}
	if ( firstWalkwayPost ) {
		if ( CheckFirstWalkwayClosure( entities, runners, sceneRules ) ) {
			common->Printf( "jkxQ3Convert: verified first walkway callbacks and native receivers\n" );
			common->Printf( "jkxQ3Convert: preserved #315 byte 524 broken_pipe_fx as the authored unmatched USE\n" );
		} else if ( baseExitStem != NULL ) {
			common->Warning( "jkxQ3Convert: incomplete first walkway; refusing to publish linked Kejim Post" );
			return false;
		} else {
			// Standalone diagnostic exports must never present a dead progression trigger.
			for ( int i = runners.entries.Num( ) - 1; i >= 0; --i ) {
				const int sourceEntity = runners.entries[ i ].sourceEntity;
				if ( sourceEntity == 18 || sourceEntity == 316 ) {
					runners.entries.RemoveIndex( i );
					--triggerCount;
				} else if ( FirstWalkwayCallback( callbacks, sourceEntity ) != NULL ) {
					runners.entries.RemoveIndex( i );
					++deferred;
				}
			}
			common->Warning( "jkxQ3Convert: standalone Post omits incomplete first walkway activation" );
		}
	}
	int	 crystalPods	 = 0;
	bool crystalSequence = false;
	for ( int entry = 0; entry < runners.entries.Num( ); ++entry ) {
		crystalPods += runners.entries[ entry ].crystalPod ? 1 : 0;
		crystalSequence |= runners.entries[ entry ].crystalCallback;
	}
	if ( ( crystalSequence || crystalPods != 0 ) &&
		 ( !crystalSequence || crystalPods != profiles.crystals.entries.Num( ) ) ) {
		common->Warning( "jkxQ3Convert: incomplete Base crystal sequence: %d of 14 pods, callback %d", crystalPods,
						 crystalSequence );
		return false;
	}
	if ( coolantDoorCount != 0 && coolantDoorCount != 2 ) {
		common->Warning( "jkxQ3Convert: Base coolant door exported %d of 2 source halves", coolantDoorCount );
		return false;
	}
	if ( coolantDoorCount == 2 ) {
		common->Printf( "jkxQ3Convert: prepared native JK2 Base coolant door pair\n" );
	}
	if ( podDoorCount != 0 && podDoorCount != 2 ) {
		common->Warning( "jkxQ3Convert: Base pod door exported %d of 2 source halves", podDoorCount );
		return false;
	}
	if ( coolantGuardCount != 0 && coolantGuardCount != 4 ) {
		common->Warning( "jkxQ3Convert: Base coolant encounter exported %d of 4 source guards", coolantGuardCount );
		return false;
	}
	if ( cutterGuardCount != 0 && cutterGuardCount != 7 ) {
		common->Warning( "jkxQ3Convert: Base cutter encounter exported %d of 7 source guards", cutterGuardCount );
		return false;
	}
	if ( podGuardCount != 0 && podGuardCount != 4 ) {
		common->Warning( "jkxQ3Convert: Base pod encounter exported %d of 4 unscripted guards", podGuardCount );
		return false;
	}
	if ( turretRunnerCount != 0 && turretRunnerCount != 2 ) {
		common->Warning( "jkxQ3Convert: Base turret encounter exported %d of 2 scripted guards", turretRunnerCount );
		return false;
	}
	if ( fieldRunnerCount != 0 && fieldRunnerCount != 2 ) {
		common->Warning( "jkxQ3Convert: Base field encounter exported %d of 2 source runners", fieldRunnerCount );
		return false;
	}
	if ( crystalGuardCount != 0 && crystalGuardCount != 8 ) {
		common->Warning( "jkxQ3Convert: Base crystal encounter exported %d of 8 source guards", crystalGuardCount );
		return false;
	}
	if ( crystalGuardCount == 8 ) {
		common->Printf( "jkxQ3Convert: prepared 8 native JK2 Base crystal combat spawners\n" );
	}
	if ( dangerBlockCount != 0 && dangerBlockCount != 90 ) {
		common->Warning( "jkxQ3Convert: Base danger room exported %d of 90 source movers", dangerBlockCount );
		return false;
	}
	if ( dangerBlockCount != 0 ) {
		common->Printf( "jkxQ3Convert: prepared %d native JK2 danger-room movers\n", dangerBlockCount );
	}
	if ( kejimTurretMap && !firstWalkwayPost && !ValidateBaseExaminerBindings( runners, work ) ) {
		return false;
	}
	if ( baseExitStem != NULL ) {
		bool haveExitTrigger = false;
		for ( int i = 0; i < runners.entries.Num( ); ++i ) {
			const mapScriptRunner_t &entry = runners.entries[ i ];
			if ( entry.sourceEntity == 279 && entry.triggerModel == 118 && entry.wait == -1 ) {
				haveExitTrigger = true;
				break;
			}
		}
		idStr nextMap;
		if ( !IsKejimPostExit( entities ) || !haveExitTrigger ||
			 runners.entries.Num( ) - combatPointCount >= RUNNER_LIMIT ||
			 !ResolveKejimBaseDestination( assets, baseExitStem, settings.limits, work, nextMap,
										   runners.playerDefinition ) ) {
			common->Warning( "jkxQ3Convert: rejected the authored Post exit or unverified converted Base destination" );
			return false;
		}
		mapScriptRunner_t transition = { };
		transition.sourceEntity		 = 278;
		bool found;
		// The trigger's target activates this exit. Only the exit's own
		// target can identify a player start on the destination map.
		if ( !entities.Vector( transition.sourceEntity, "origin", transition.origin, found ) || !found ||
			 !RunnerText( entities, transition.sourceEntity, "target", transition.exitSpawnTarget,
						  sizeof( transition.exitSpawnTarget ) ) ||
			 !RunnerText( entities, transition.sourceEntity, "spawnflags", transition.exitFlags,
						  sizeof( transition.exitFlags ) ) ) {
			return false;
		}
		idStr::Copynz( transition.targetName, "to_kejim_base", sizeof( transition.targetName ) );
		idStr::Copynz( transition.nextMap, nextMap.c_str( ), sizeof( transition.nextMap ) );
		runners.entries.Append( transition );
		++relayCount;
		common->Printf( "jkxQ3Convert: bound authored Post exit 278/279 to %s\n", nextMap.c_str( ) );
	}
	const int baseSpawnCount = profiles.spawn.Num( );
	for ( int i = 0; i < runners.entries.Num( ); ++i ) {
		mapScriptRunner_t &entry = runners.entries[ i ];
		const bool		   labMiner = idStr::Icmp( entry.actorSpawnDef, "base_lab_miner" ) == 0;
		if ( !labMiner && entry.actorKind != MAP_ACTOR_BASE_AMBUSH_GUARD &&
			 entry.actorKind != MAP_ACTOR_BASE_SECURITY_OFFICER ) {
			continue;
		}
		int callbackIndex = 0;
		while ( callbackIndex < baseSpawnCount &&
				idStr::Icmp( entry.sourceScript, profiles.spawn[ callbackIndex ].path ) != 0 ) {
			++callbackIndex;
		}
		if ( callbackIndex == baseSpawnCount ) {
			if ( labMiner ) {
				return false;
			}
			continue;
		}
		if ( ( profiles.spawn[ callbackIndex ].tripMine || labMiner ) && !haveBaseTripMine ) {
			common->Warning( "jkxQ3Convert: deferred Base actor %d spawn callback '%s' (trip1 mine not exported)",
							 entry.sourceEntity, entry.sourceScript );
			if ( labMiner ) {
				return false;
			}
			continue;
		}
		const char *role =
			labMiner ? "lab miner"
					 : ( entry.actorKind == MAP_ACTOR_BASE_SECURITY_OFFICER ? "security officer" : "ambush guard" );
		if ( !profiles.spawn[ callbackIndex ].bound ) {
			assetReference_t	reference;
			icarusView_t		view;
			icarusTranslation_t result = { };
			translated.Clear( false );
			if ( !assets.Find( entry.sourceScript, reference ) || !assets.Read( reference, bytes, 1024u ) ||
				 !view.Open( bytes.Ptr( ), bytes.Num( ) ) ||
				 view.Count( ) != profiles.spawn[ callbackIndex ].instructions ||
				 !WriteIcarusScript( view, profiles.spawn[ callbackIndex ].stem, &translated, result ) ) {
				common->Warning( "jkxQ3Convert: deferred Base actor %d spawn callback '%s' (opcode %u at byte %d)",
								 entry.sourceEntity, entry.sourceScript, result.opcode, result.offset );
				if ( labMiner ) {
					return false;
				}
				continue;
			}
			const uint64_t scriptWork = uint64_t( bytes.Num( ) ) * 3;
			const int	   length	  = translated.Length( );
			if ( scriptWork > work || length > RUNNER_SCRIPT_LIMIT - runners.script.Length( ) ||
				 runners.script.Write( translated.GetDataPtr( ), length ) != length ) {
				return false;
			}
			work -= scriptWork;
			profiles.spawn[ callbackIndex ].bound = true;
		}
		entry.actorSpawnCallback = true;
		if ( labMiner ) {
			idStr::snPrintf( entry.actorSpawnFunction, sizeof( entry.actorSpawnFunction ), "icarus_%s",
							 profiles.spawn[ callbackIndex ].stem );
		}
		if ( entry.securityKey == 2 ) {
			// The authored callback now owns the initial crouch at activation.
			entry.actorInitialCrouch = false;
		}
		common->Printf( "jkxQ3Convert: bound Base %s %d spawn callback '%s'\n", role, entry.sourceEntity,
						entry.sourceScript );
	}
	if ( shuttleGuardCount != 0 ) {
		const char *guardScript		= "scripts/kejim_post/attack_kyle2.ibi";
		bool		haveAngerRunner = false;
		for ( int i = 0; i < runners.entries.Num( ); ++i ) {
			const mapScriptRunner_t &entry = runners.entries[ i ];
			if ( idStr::Icmp( entry.targetName, "run_anger_shuttle" ) == 0 &&
				 idStr::Icmp( entry.sourceScript, "scripts/kejim_post/anger_shuttle.ibi" ) == 0 && entry.count == 1 ) {
				haveAngerRunner = true;
				break;
			}
		}
		assetReference_t	reference;
		icarusView_t		view;
		icarusInstruction_t remove;
		icarusInstruction_t use;
		icarusMember_t		removedTarget;
		icarusMember_t		usedTarget;
		icarusTranslation_t result;
		translated.Clear( false );
		if ( haveAngerRunner && assets.Find( guardScript, reference ) && assets.Read( reference, bytes, 1024u ) &&
			 view.Open( bytes.Ptr( ), bytes.Num( ) ) && view.Count( ) == 2 &&
			 view.ReadInstruction( icarusView_t::FIRST_INSTRUCTION, remove ) &&
			 remove.opcode == ravenIcarus::ID_REMOVE && view.ReadMember( remove, 0, removedTarget ) &&
			 removedTarget.Text( ) != NULL && idStr::Icmp( removedTarget.Text( ), "run_start_level" ) == 0 &&
			 view.ReadInstruction( remove.nextOffset, use ) && use.opcode == ravenIcarus::ID_USE &&
			 view.ReadMember( use, 0, usedTarget ) && usedTarget.Text( ) != NULL &&
			 idStr::Icmp( usedTarget.Text( ), "run_anger_shuttle" ) == 0 &&
			 WriteIcarusScript( view, "shuttle_guard_callback", &translated, result ) ) {
			const uint64_t scriptWork = uint64_t( bytes.Num( ) ) * 3;
			const int	   length	  = translated.Length( );
			if ( scriptWork > work || length > RUNNER_SCRIPT_LIMIT - runners.script.Length( ) ||
				 runners.script.Write( translated.GetDataPtr( ), length ) != length ) {
				return false;
			}
			work -= scriptWork;
			for ( int i = 0; i < runners.entries.Num( ); ++i ) {
				mapScriptRunner_t &entry = runners.entries[ i ];
				if ( entry.actorKind == MAP_ACTOR_STORMTROOPER ) {
					idStr::Copynz( entry.sourceScript, guardScript, sizeof( entry.sourceScript ) );
				}
			}
		} else {
			common->Warning(
				"jkxQ3Convert: shuttle guard anger/death callbacks deferred (incomplete anger_shuttle closure)" );
		}
	}
	if ( !LinkWorldSpawnScript( entities, assets, work, sceneStem, runners ) ) {
		return false;
	}
	common->Printf( "jkxQ3Convert: prepared %d native JK2 script runners, %d deferred\n",
					runners.entries.Num( ) - relayCount - triggerCount - usableCount - navGoalCount - combatPointCount -
						janCount - cinematicActorCount - cockpitSpeakerCount - cinematicAudioCount - shuttleGuardCount -
						baseAmbushGuardCount - sentryCount - crystalGuardCount - fieldRunnerCount - turretRunnerCount -
						podGuardCount - coolantGuardCount - cutterGuardCount - baseSecurityCount - fixedBeamCount -
						mouseSpawnerCount - beamTrainCount - movingBeamCount - coolantSteamCount - hallSteamCount -
						tubeEffectCount - elevatorGuardCount - shieldPickupCount - bactaPickupCount -
						floorStationCount - securityCount - loosePickupCount,
					deferred );
	common->Printf( "jkxQ3Convert: prepared %d native JK2 point relays, %d deferred\n", relayCount, deferredRelays );
	common->Printf( "jkxQ3Convert: prepared %d native JK2 brush triggers\n", triggerCount );
	common->Printf( "jkxQ3Convert: prepared %d native JK2 navigation goals\n", navGoalCount );
	common->Printf( "jkxQ3Convert: prepared %d native JK2 combat points\n", combatPointCount );
	common->Printf( "jkxQ3Convert: prepared %d native Jan actors\n", janCount );
	common->Printf( "jkxQ3Convert: prepared %d native JK2 cockpit actors\n", cinematicActorCount );
	common->Printf( "jkxQ3Convert: prepared %d native JK2 shuttle guards\n", shuttleGuardCount );
	common->Printf( "jkxQ3Convert: prepared %d native JK2 Base ambush guards\n", baseAmbushGuardCount );
	common->Printf( "jkxQ3Convert: prepared %d native JK2 Base security entities\n", baseSecurityCount );
	common->Printf( "jkxQ3Convert: prepared %d native JK2 cockpit speakers\n", cockpitSpeakerCount );
	common->Printf( "jkxQ3Convert: prepared %d native JK2 Kejim audio targets\n", cinematicAudioCount );
	common->Printf( "jkxQ3Convert: prepared %d native JK2 Base mouse spawners\n", mouseSpawnerCount );
	common->Printf( "jkxQ3Convert: prepared %d native JK2 moving beam trains\n", beamTrainCount );
	common->Printf( "jkxQ3Convert: prepared %d native JK2 moving beams\n", movingBeamCount );
	common->Printf( "jkxQ3Convert: prepared %d native JK2 fixed beams\n", fixedBeamCount );
	common->Printf( "jkxQ3Convert: prepared %d native JK2 bacta pickups\n", bactaPickupCount );
	common->Printf( "jkxQ3Convert: prepared %d native JK2 floor stations\n", floorStationCount );
	common->Printf( "jkxQ3Convert: prepared %d native JK2 security cameras\n", securityCount );
	common->Printf( "jkxQ3Convert: prepared %d native JK2 shield pickups\n", shieldPickupCount );
	common->Printf( "jkxQ3Convert: prepared %d native JK2 loose battery and blaster ammo pickups\n", loosePickupCount );
	common->Printf( "jkxQ3Convert: prepared %d native JK2 Base elevator guards\n", elevatorGuardCount );
	common->Printf( "jkxQ3Convert: prepared %d native JK2 Base tube effects\n", tubeEffectCount );
	common->Printf( "jkxQ3Convert: prepared %d native JK2 coolant steam emitters\n", coolantSteamCount );
	common->Printf( "jkxQ3Convert: prepared %d native JK2 hall steam emitters\n", hallSteamCount );
	common->Printf( "jkxQ3Convert: prepared %d native JK2 toggled brush entities\n", usableCount );
	return true;
}

#include "Q3BrushProjection.inl"

static bool ReadBrushMover( const entityView_t &entities, int i, int modelIndex, bool platform, bool multiplayer,
							float flags, mapScriptRunner_t &runner ) {
	if ( flags < 0 || flags > 65535 || flags != int( flags ) ) {
		return false;
	}
	bool found;
	runner.usableModel = modelIndex;
	runner.platform	   = platform;
	if ( platform ) {
		runner.scriptedMover = true;
		return entities.Vector( i, "origin", runner.origin, found );
	}
	const bool legacyArena = multiplayer && !outputNamespace.academy;
	runner.slidingDoor	   = true;
	runner.doorStartOpen   = ( int( flags ) & 1 ) != 0;
	runner.doorCrusher	   = ( int( flags ) & 4 ) != 0;
	runner.doorToggle	   = !legacyArena && ( int( flags ) & 8 ) != 0;
	runner.doorLocked	   = !legacyArena && ( int( flags ) & 16 ) != 0;
	if ( !entities.Scalar( i, "delay", runner.delay, found ) ||
		 !entities.Scalar( i, "angle", runner.doorDirection, found ) ||
		 !entities.Scalar( i, "speed", runner.doorSpeed, found ) || !entities.Scalar( i, "wait", runner.wait, found ) ||
		 !entities.Scalar( i, "lip", runner.doorLip, found ) ) {
		return false;
	}
	if ( !found ) {
		runner.doorLip = 8;
	}
	if ( !entities.Scalar( i, "dmg", runner.doorDamage, found ) ||
		 !RunnerText( entities, i, "team", runner.doorTeam, sizeof( runner.doorTeam ) ) ||
		 !RunnerText( entities, i, "target", runner.doorTargets[ 0 ], sizeof( runner.doorTargets[ 0 ] ) ) ||
		 !RunnerText( entities, i, "opentarget", runner.doorTargets[ 1 ], sizeof( runner.doorTargets[ 1 ] ) ) ||
		 !RunnerText( entities, i, "closetarget", runner.doorTargets[ 2 ], sizeof( runner.doorTargets[ 2 ] ) ) ) {
		return false;
	}
	runner.doorDamage = found ? Max( 0.0f, runner.doorDamage ) : 2;
	runner.doorSpeed  = runner.doorSpeed ? runner.doorSpeed : 400;
	runner.wait		  = runner.wait ? runner.wait : 2;
	return true;
}

// Keep campaign-specific script bindings and compiled beam routes. Fill only
// the unclaimed brush entities before collecting their surface dependencies.
#include "Q3ArenaBreakable.inl"
#include "Q3Stations.inl"
#include "Q3Breakables.inl"
#include "Q3CampaignInventory.inl"

static bool ReadWorldMovers( const bspView_t &bsp, assetSet_t &assets, const char *scene, bool multiplayer,
							 campaignRunners_t &campaign, uint64_t &work ) {
	entityView_t	 entities;
	entitySettings_t limits;
	limits.limits.maximumReferences = work;
	if ( !entities.Open( bsp, limits ) ) {
		return false;
	}
	work -= entities.Diagnostic( ).references;
	idList<int> byEntity;
	byEntity.SetNum( entities.Count( ) );
	for ( int i = 0; i < byEntity.Num( ); ++i ) {
		byEntity[ i ] = -1;
	}
	for ( int j = 0; j < campaign.entries.Num( ); ++j ) {
		const int i = campaign.entries[ j ].sourceEntity;
		if ( i > 0 && i < byEntity.Num( ) ) {
			byEntity[ i ] = j;
		}
	}
	doorSoundLibrary_t library;
	bool			   loaded = false;
	for ( int i = 1; i < entities.Count( ); ++i ) {
		const entityString_t *type = entities.Find( i, "classname" );
		if ( !type || byEntity[ i ] >= 0 ) {
			continue;
		}
		const bool lock		= outputNamespace.academy && entities.Equal( *type, "misc_maglock" );
		const bool button	= entities.Equal( *type, "func_button" );
		const bool train	= entities.Equal( *type, "func_train" );
		const bool platform = entities.Equal( *type, "func_plat" );
		const bool door		= entities.Equal( *type, "func_door" );
		const bool periodic = entities.Equal( *type, "func_rotating" ) || entities.Equal( *type, "func_bobbing" ) ||
							  entities.Equal( *type, "func_pendulum" );
		const bool academy = outputNamespace.academy && !multiplayer;
		const bool track   = academy && entities.Equal( *type, "rail_track" );
		const bool lane	   = academy && entities.Equal( *type, "rail_lane" );
		const bool rail	   = academy && entities.Equal( *type, "rail_mover" );
		const bool glass   = multiplayer && !outputNamespace.academy && entities.Equal( *type, "func_glass" );
		if ( !glass && !track && !lane && !rail && !lock && !button && !train && !periodic && !platform && !door ) {
			continue;
		}
		mapScriptRunner_t runner = { };
		runner.sourceEntity		 = i;
		bool found;
		if ( campaign.entries.Num( ) >= 4096 ||
			 !RunnerText( entities, i, "targetname", runner.targetName, sizeof( runner.targetName ) ) ||
			 !RunnerText( entities, i, "script_targetname", runner.scriptTargetName,
						  sizeof( runner.scriptTargetName ) ) ||
			 !RunnerText( entities, i, "target", runner.relayTarget, sizeof( runner.relayTarget ) ) ||
			 !entities.Vector( i, "origin", runner.origin, found ) ) {
			return false;
		}
		if ( lock ) {
			if ( !found || !entities.Scalar( i, "angle", runner.actorYaw, found ) ||
				 !BindMaglock( entities, runner, assets, scene, campaign, multiplayer, work ) ) {
				return false;
			}
		} else {
			char  name[ 32 ];
			int	  model;
			float flags = 0;
			if ( !RunnerText( entities, i, "model", name, sizeof( name ) ) || name[ 0 ] != '*' ||
				 !ModelIndex( name + 1, bsp.RecordCount( LUMP_MODELS ), model ) || model <= 0 ||
				 !entities.Scalar( i, "spawnflags", flags, found ) ) {
				return false;
			}
			if ( glass ) {
				campaignSoundContext_t sounds = { assets, scene, campaign.sounds };
				if ( !ReadGlass( bsp, entities, i, runner, sounds ) ) {
					return false;
				}
			} else if ( track || lane ) {
				runner.railTrack  = track;
				runner.railLane	  = lane;
				runner.railVolume = model;
				if ( track && !campaign.readRailSounds ) {
					campaign.readRailSounds		  = true;
					campaignSoundContext_t sounds = { assets, scene, campaign.sounds };
					for ( int j = 1; j <= 30; ++j ) {
						const idStr source = j == 30 ? "sound/effects/whoosh_tunnel" : va( "sound/effects/woosh%d", j );
						char ( &path )[ 128 ] = campaign.railSounds[ j - 1 ];
						if ( !CollectCampaignSound( source.c_str( ), 0, ICARUS_SOUND_ATTENUATED, path, &sounds ) ) {
							common->Warning( "jkxQ3Convert: missing rail sound %s", source.c_str( ) );
						}
					}
				}
			} else if ( platform || door ) {
				if ( !ReadBrushMover( entities, i, model, platform, multiplayer, flags, runner ) ) {
					return false;
				}
			} else {
				runner.usableModel	 = model;
				runner.scriptedMover = true;
				runner.binaryButton	 = button;
				runner.brushTrain	 = train;
				runner.periodicMover = periodic;
				runner.railMover	 = rail;
				const bool secondary = multiplayer && outputNamespace.academy &&
									   entities.Equal( *type, "func_rotating" ) && entities.Find( i, "model2" );
				if ( secondary || ( train && !multiplayer && FighterTrain( entities, i ) ) ) {
					// Detention fighters and model2 rotors can use a clip-only
					// brush. Keep its hull instead of exporting an empty LWO.
					bspModel_t hull;
					if ( !bsp.ReadModel( model, hull ) ) {
						return false;
					}
					runner.collisionOnlyMover = hull.surfaceCount == 0;
				}
			}
		}
		if ( runner.brushTrain || runner.binaryButton || runner.periodicMover || runner.platform ||
			 runner.slidingDoor ) {
			char name[ 128 ];
			if ( !RunnerText( entities, i, "soundset", name, sizeof( name ) ) ) {
				return false;
			}
			if ( name[ 0 ] ) {
				if ( !loaded ) {
					assetReference_t	  source;
					idList<unsigned char> bytes;
					if ( !assets.Find( "sound/sound.txt", source ) ||
						 !assets.Read( source, bytes, MAX_DOOR_SOUND_FILE_BYTES ) || uint64_t( bytes.Num( ) ) > work ||
						 !library.Open( reinterpret_cast<const char *>( bytes.Ptr( ) ), bytes.Num( ),
										!multiplayer || outputNamespace.academy ) ) {
						return false;
					}
					work -= uint64_t( bytes.Num( ) );
					loaded = true;
				}
				campaignSoundContext_t context = { assets, scene, campaign.sounds };
				const int			   before  = campaign.sounds.Num( );
				runner.doorSoundSet = CollectDoorSounds( library, name, runner, context, !runner.slidingDoor );
				if ( !runner.doorSoundSet ) {
					campaign.sounds.SetNum( before );
					common->Warning( "jkxQ3Convert: unresolved mover sound set '%s' on entity %d", name, i );
				}
			}
		}
		campaign.entries.Append( runner );
	}
	return true;
}

static bool ReadOutcastArenaTriggers( const bspView_t &bsp, assetSet_t &assets, const arena_t &arena,
									  campaignRunners_t &campaign, uint64_t &work ) {
	entityView_t	 entities;
	entitySettings_t limits;
	limits.limits.maximumReferences = work;
	if ( !entities.Open( bsp, limits ) ) {
		return false;
	}
	work -= entities.Diagnostic( ).references;
	for ( int i = 1; i < entities.Count( ); ++i ) {
		const entityString_t *type = entities.Find( i, "classname" );
		if ( type == NULL ) {
			continue;
		}
		if ( arena.saga && entities.Equal( *type, "info_saga_objective" ) ) {
			char number[ 64 ];
			char side[ 64 ];
			char notTeam[ 64 ];
			char notTa[ 64 ];
			char gametype[ 1024 ];
			if ( !RunnerText( entities, i, "objective", number, sizeof( number ) ) ||
				 !RunnerText( entities, i, "side", side, sizeof( side ) ) ||
				 !RunnerText( entities, i, "notteam", notTeam, sizeof( notTeam ) ) ||
				 !RunnerText( entities, i, "notta", notTa, sizeof( notTa ) ) ||
				 !RunnerText( entities, i, "gametype", gametype, sizeof( gametype ) ) ) {
				return false;
			}
			// SP_info_saga_objective frees incomplete links. sagaTriggerUse
			// issues neither target if the authored group cannot be found.
			const int objective = atoi( number );
			const int team		= atoi( side );
			if ( !team || !objective || atoi( notTeam ) || atoi( notTa ) ||
				 ( entities.Find( i, "gametype" ) && !strstr( gametype, "saga" ) ) ) {
				continue;
			}
			if ( objective < 1 || objective > 16 || team < 1 || team > 2 ) {
				common->Warning( "jkxQ3Convert: unsupported Saga objective %d, side %d", objective, team );
				return false;
			}
			if ( !arena.sides[ team - 1 ].objectives[ objective - 1 ].present ) {
				continue;
			}
			mapScriptRunner_t receiver = { };
			if ( campaign.entries.Num( ) >= 4096 ||
				 !RunnerText( entities, i, "targetname", receiver.targetName, sizeof( receiver.targetName ) ) ||
				 !RunnerText( entities, i, "target", receiver.relayTarget, sizeof( receiver.relayTarget ) ) ) {
				return false;
			}
			receiver.sourceEntity	= i;
			receiver.siegeTarget	= true;
			receiver.siegeObjective = objective;
			receiver.siegeSide		= team;
			campaign.entries.Append( receiver );
			continue;
		}
		const bool platform = entities.Equal( *type, "func_plat" );
		const bool door		= entities.Equal( *type, "func_door" );
		const bool usable	 = entities.Equal( *type, "func_usable" );
		const bool staticUse = InteractiveStatic( entities, i );
		if ( !door && !platform && !usable && !staticUse && !entities.Equal( *type, "trigger_multiple" ) ) {
			continue;
		}
		mapScriptRunner_t runner = { };
		runner.sourceEntity		 = i;
		bool	   found;
		float	   flags;
		int		   modelIndex;
		char	   modelName[ 32 ];
		bspModel_t model;
		if ( campaign.entries.Num( ) >= 4096 || !RunnerText( entities, i, "model", modelName, sizeof( modelName ) ) ||
			 modelName[ 0 ] != '*' || !ModelIndex( modelName + 1, bsp.RecordCount( LUMP_MODELS ), modelIndex ) ||
			 modelIndex <= 0 || !bsp.ReadModel( modelIndex, model ) ||
			 !RunnerText( entities, i, "targetname", runner.targetName, sizeof( runner.targetName ) ) ||
			 !RunnerText( entities, i, "target", runner.relayTarget, sizeof( runner.relayTarget ) ) ||
			 !entities.Scalar( i, "spawnflags", flags, found ) ) {
			return false;
		}
		if ( !found ) {
			flags = 0;
		}
		if ( usable || staticUse ) {
			if ( !ReadBrushUse( entities, i, staticUse, flags, runner ) ||
				 !RunnerText( entities, i, "script_targetname", runner.scriptTargetName,
							  sizeof( runner.scriptTargetName ) ) ||
				 !entities.Vector( i, "origin", runner.origin, found ) ) {
				return false;
			}
			runner.usableModel = modelIndex;
		} else if ( platform || door ) {
			if ( !ReadBrushMover( entities, i, modelIndex, platform, true, flags, runner ) ) {
				return false;
			}
			if ( !runner.usableModel ) {
				continue;
			}
		} else {
			if ( flags < 0 || flags > 7 || flags != int( flags ) ||
				 ( !runner.relayTarget[ 0 ] && !HasShaderRemap( entities, i ) && !entities.Find( i, "roffname" ) ) ) {
				common->Printf( "Outcast deferred trigger %d (activation or ROFF)\n", i );
				continue;
			}
			if ( entities.Find( i, "roffname" ) ) {
				char path[ 128 ];
				if ( !RunnerText( entities, i, "roffname", path, sizeof( path ) ) ||
					 !CacheArenaRoff( assets, work, campaign.arenaRoffs, path ) ) {
					common->Warning( "jkxQ3Convert: invalid Outcast trigger motion at entity %d", i );
					return false;
				}
			}
			runner.triggerModel = modelIndex;
			runner.triggerFlags = int( flags );
			runner.triggerUse	= ( runner.triggerFlags & 1 ) != 0;
			if ( !entities.Scalar( i, "wait", runner.wait, found ) ) {
				return false;
			}
			if ( !found ) {
				runner.wait = 0.5f;
			}
			if ( !entities.Scalar( i, "random", runner.triggerRandom, found ) ) {
				return false;
			}
		}
		campaign.entries.Append( runner );
	}
	return true;
}

#include "Q3MapExport.inl"

#include "Q3SurfaceLighting.inl"

#include "Q3SurfaceRefresh.inl"

static bool LinkCampaignRunner( campaignRunContext_t &context, campaignRunners_t &campaign, const char *scene,
								const mapScriptRunner_t &runner, const char *role = NULL ) {
	idList<unsigned char> bytes;
	icarusView_t		  script;
	context.tracks = &campaign.arenaRoffs;
	context.programs = &campaign.programs;
	if ( !LoadCampaignIcarusRun( runner.sourceScript, bytes, icarusView_t::MAX_BYTES, &context ) ||
		 !script.Open( bytes.Ptr( ), bytes.Num( ), bspSettings_t( ), outputNamespace.academy ) ) {
		common->Warning( "ICARUS entity %d missing program %s", runner.sourceEntity, runner.sourceScript );
		return false;
	}
	icarusTranslation_t result = { };
	if ( runner.campaignBrush && !BrushCallbackSupported( script, runner ) ) {
		return false;
	}
	char stem[ 64 ];
	if ( role ) {
		idStr::snPrintf( stem, sizeof( stem ), "%s_%d", role, runner.sourceEntity );
	} else {
		idStr::snPrintf( stem, sizeof( stem ), runner.cinematicSkip ? "skip_runner_%d" : "runner_%d",
						 runner.cinematicSkip ? runner.skipIndex : runner.sourceEntity );
	}
	char				   failurePath[ 512 ] = { };
	idFile_Memory		   translated;
	const int			   firstSound = campaign.sounds.Num( );
	const int			   firstMotion = campaign.motions.Num( );
	campaignSoundContext_t sound	  = { context.assets, scene, campaign.sounds };
	if ( !WriteIcarusScriptWithRuns(
			 script, runner.sourceScript, stem, &translated, result, failurePath, context.work, LoadCampaignIcarusRun,
			 &context, CollectCampaignSound, &sound, !context.arenaUse && role && !idStr::Icmp( role, "spawn" ),
			 role && !idStr::Icmpn( role, "prop_", 5 ) && !runner.campaignBrush, context.arenaUse,
			 outputNamespace.academy && !context.arenaUse ? &campaign.motions : NULL ) ) {
		campaign.sounds.SetNum( firstSound );
		campaign.motions.SetNum( firstMotion );
		common->Warning( "ICARUS entity %d unsupported %s (opcode %u at byte %d)", runner.sourceEntity,
						 failurePath[ 0 ] ? failurePath : runner.sourceScript, result.opcode, result.offset );
		return false;
	}
	const int length = translated.Length( );
	if ( length > RUNNER_SCRIPT_LIMIT - campaign.script.Length( ) ||
		 campaign.script.Write( translated.GetDataPtr( ), length ) != length ) {
		return false;
	}
	// Keep the retail sample identity with the generated script. Cue numbers
	// are local to this conversion and can change when a runner is added.
	for ( int i = firstSound; i < campaign.sounds.Num( ); ++i ) {
		const icarusSoundEntry_t &entry = campaign.sounds[ i ];
		if ( entry.music || entry.looping ) {
			continue;
		}
		idStr reference = entry.reference.name;
		reference.StripPath( );
		reference.StripFileExtension( );
		idStr shader = entry.path;
		shader.StripFileExtension( );
		if ( reference.Find( "\n" ) >= 0 || reference.Find( "\r" ) >= 0 ) {
			return false;
		}
		const idStr marker = va( "// ICARUS sample %s %s\n", shader.c_str( ), reference.c_str( ) );
		if ( marker.Length( ) > RUNNER_SCRIPT_LIMIT - campaign.script.Length( ) ||
			 campaign.script.Write( marker.c_str( ), marker.Length( ) ) != marker.Length( ) ) {
			return false;
		}
	}
	if ( !role ) {
		campaign.entries.Append( runner );
	}
	return true;
}

static bool LinkMindTrickScript( const entityView_t &entities, campaignRunContext_t &context,
								 campaignRunners_t &campaign, const char *scene, mapScriptRunner_t &actor ) {
	char callback[ 512 ];
	if ( !RunnerText( entities, actor.sourceEntity, "mindtrickscript", callback, sizeof( callback ) ) ) {
		return false;
	}
	if ( !callback[ 0 ] || !idStr::Icmp( callback, "null" ) || !idStr::Icmp( callback, "none" ) ) {
		return true;
	}
	// The actor's spawn script still has its own entry point. Register the
	// deferred behavior independently without adding a second map entity.
	mapScriptRunner_t link = { };
	link.sourceEntity	   = actor.sourceEntity;
	if ( !CanonicalIcarusPath( callback, link.sourceScript ) ||
		 !LinkCampaignRunner( context, campaign, scene, link, "mindtrick" ) ) {
		common->Warning( "jkxQ3Convert: cannot bind actor %d mindtrickscript %s", actor.sourceEntity, callback );
		return false;
	}
	idStr::snPrintf( actor.actorMindTrickFunction, sizeof( actor.actorMindTrickFunction ), "%sicarus_mindtrick_%d",
					 outputNamespace.academy ? "jk3::" : "", actor.sourceEntity );
	return true;
}

// Resolve after brush and prop collection. AFFECT addresses the script alias,
// not the entity which owns the IBI. Do not copy clips to unrelated actors.
static bool BindCampaignMotions( const bspView_t &bsp, assetSet_t &assets, campaignRunners_t &campaign,
								 uint64_t &work ) {
	if ( !campaign.motions.Num( ) ) {
		return true;
	}
	entityView_t	 entities;
	entitySettings_t limits;
	limits.limits.maximumReferences = work;
	if ( !entities.Open( bsp, limits ) ) {
		return false;
	}
	work -= entities.Diagnostic( ).references;
	for ( int i = 0; i < campaign.motions.Num( ); ++i ) {
		const icarusRoffRequest_t &request	= campaign.motions[ i ];
		mapScriptRunner_t		  *receiver = NULL;
		for ( int j = 0; j < campaign.entries.Num( ); ++j ) {
			mapScriptRunner_t &candidate = campaign.entries[ j ];
			if ( !work ) {
				return false;
			}
			--work;
			if ( !candidate.scriptedMover && !candidate.campaignBrush &&
				 idStr::Icmp( candidate.sourceModelClass, "misc_model_breakable" ) ) {
				continue;
			}
			const entityString_t *alias = entities.Find( candidate.sourceEntity, "script_targetname" );
			if ( alias && entities.Equal( *alias, request.receiver ) ) {
				if ( receiver ) {
					common->Warning( "jkxQ3Convert: ambiguous ROFF receiver '%s'", request.receiver );
					return false;
				}
				receiver = &candidate;
			}
		}
		if ( !receiver || receiver->scriptedRoffs.Num( ) ) {
			common->Warning( "jkxQ3Convert: no named motion receiver '%s' for '%s'", request.receiver, request.path );
			return false;
		}
		bool bound = false;
		for ( int j = 0; j < receiver->namedRoffs.Num( ); ++j ) {
			bound |= !receiver->namedRoffs[ j ].name.Icmp( request.path );
		}
		if ( bound ) {
			continue;
		}
		const idStr		 member = idStr( "scripts/" ) + request.path + ".rof";
		assetReference_t source;
		idList<byte>	 bytes;
		flightClip_t	 clip;
		if ( !assets.Find( member, source ) ||
			 !assets.Read( source, bytes, 20 + ROFF_FLIGHT_LIMIT * 32 + ROFF_NOTE_BYTES ) ||
			 assets.Diagnostic( ).references + uint64_t( bytes.Num( ) ) > work ||
			 !ReadRoffClip( bytes.Ptr( ), bytes.Num( ), clip, false, true ) ) {
			common->Warning( "jkxQ3Convert: invalid motion '%s' on '%s'", member.c_str( ), request.receiver );
			return false;
		}
		work -= assets.Diagnostic( ).references + uint64_t( bytes.Num( ) );
		clip.name = request.path;
		receiver->namedRoffs.Append( clip );
	}
	return true;
}

static bool LinkCampaignEntityScripts( const bspView_t &bsp, assetSet_t &assets, const char *scene,
									   campaignRunners_t &campaign, uint64_t &work ) {
	entityView_t	 entities;
	entitySettings_t limits;
	limits.limits.maximumReferences = work;
	if ( !entities.Open( bsp, limits ) ) {
		return false;
	}
	work -= entities.Diagnostic( ).references;
	campaignRunContext_t context = { assets, work };
	for ( int i = 0; i < campaign.entries.Num( ); ++i ) {
		mapScriptRunner_t &item = campaign.entries[ i ];
		if ( item.actorSpawnDef[ 0 ] || item.actorKind != MAP_ACTOR_NONE ) {
			if ( !LinkMindTrickScript( entities, context, campaign, scene, item ) ) {
				return false;
			}
			continue;
		}
		if ( item.baseSecurityPanel ||
			 ( !item.campaignPickup && !item.arsenalPickupSlot && item.pickupKind == MAP_PICKUP_NONE ) ) {
			continue;
		}
		char callback[ 512 ];
		if ( !RunnerText( entities, item.sourceEntity, "usescript", callback, sizeof( callback ) ) ) {
			return false;
		}
		if ( callback[ 0 ] ) {
			if ( !CanonicalIcarusPath( callback, item.sourceScript ) ||
				 !LinkCampaignRunner( context, campaign, scene, item, "pickup" ) ) {
				common->Warning( "jkxQ3Convert: cannot bind pickup %d usescript %s", item.sourceEntity, callback );
				return false;
			}
			idStr::snPrintf( item.actorUseFunction, sizeof( item.actorUseFunction ), "%sicarus_pickup_%d",
							 outputNamespace.academy ? "jk3::" : "", item.sourceEntity );
		}
	}
	return true;
}

static bool LinkWorldSpawnScript( const entityView_t &entities, assetSet_t &assets, uint64_t &work, const char *scene,
								  campaignRunners_t &campaign, bool arenaUse ) {
	// G_SpawnEntitiesFromString gives worldspawn's program its own one-shot
	// runner after ordinary entities. The world itself never joins ICARUS.
	char callback[ 512 ];
	if ( !RunnerText( entities, 0, "spawnscript", callback, sizeof( callback ) ) ) {
		return false;
	}
	if ( !*callback ) {
		return true;
	}
	mapScriptRunner_t runner = { };
	runner.count			 = 1;
	runner.worldSpawn		 = true;
	if ( campaign.entries.Num( ) >= ( outputNamespace.academy ? 4096 : RUNNER_LIMIT ) ||
		 !CanonicalIcarusPath( callback, runner.sourceScript ) ) {
		common->Warning( "jkxQ3Convert: cannot bind world spawnscript '%s' in %s", callback, scene );
		return false;
	}
	campaignRunContext_t context = { assets, work, NULL, arenaUse };
	return LinkCampaignRunner( context, campaign, scene, runner );
}

static const char *AcademyCinematicCast( const entityView_t &entities, const entityString_t &type ) {
	static const struct cast_t {
		const char *source;
		const char *definition;
	} cast[] = { { "NPC_Alora", "cin_alora" },	{ "NPC_Rebel", "cin_rebel" },	  { "NPC_Luke", "cin_luke" },
				 { "NPC_Jedi", "cin_student" }, { "NPC_Rosh_Penin", "cin_rosh" }, { "NPC_Tavion_New", "cin_tavion" },
				 { "NPC_Player", "cin_jaden" } };

	for ( const cast_t &actor : cast ) {
		if ( entities.Equal( type, actor.source ) ) {
			return actor.definition;
		}
	}
	return NULL;
}

static bool ArenaWorldUseTarget( const entityView_t &entities, const entityString_t &type ) {
	// Only receivers that call G_ActivateBehavior( BSET_USE ) in codemp.
	static const char *const classes[] = {
		"target_delay", "target_print",	  "target_speaker", "target_play_music", "target_teleporter",  "target_relay",
		"target_kill",	"target_counter", "target_random",	"func_timer",		 "target_level_change" };
	for ( const char *name : classes ) {
		if ( entities.Equal( type, name ) ) {
			return true;
		}
	}
	return false;
}

static const academyInfantry_t *AcademyInfantrySpawner( const entityView_t &entities, const entityString_t &type ) {
	for ( const academyInfantry_t &spawner : academyInfantry ) {
		if ( entities.Equal( type, spawner.classname ) ) {
			return &spawner;
		}
	}
	return NULL;
}

static bool LinkVehicleCallbacks( const entityView_t &entities, int i, campaignRunContext_t &context,
								  campaignRunners_t &campaign, const char *scene ) {
	const char *fields[] = { "spawnscript", "deathscript" };
	const char *roles[]	 = { "vehicle_spawn", "vehicle_death" };
	for ( int j = 0; j < 2; ++j ) {
		const entityString_t *field = entities.LastField( i, fields[ j ] );
		if ( !field ) {
			continue;
		}
		mapScriptRunner_t link = { };
		link.sourceEntity	   = i;
		char callback[ 512 ];
		if ( !entities.CopyString( *field, callback, sizeof( callback ) ) ) {
			return false;
		}
		const int before = campaign.script.Length( );
		if ( !CanonicalIcarusPath( callback, link.sourceScript ) ||
			 !LinkCampaignRunner( context, campaign, scene, link, roles[ j ] ) ) {
			if ( context.work == 0 || campaign.script.Length( ) != before ) {
				return false;
			}
			// A scripted mount cannot become a plain seat when a required
			// callback is unavailable. Leave the entire source entity deferred.
			common->Warning( "jkxQ3Convert: deferred vehicle %s '%s' on entity %d", fields[ j ], callback, i );
			return true;
		}
	}
	campaign.vehicleCallbacks.Append( i );
	return true;
}

static bool BindCinematicActorName( const entityView_t &entities, mapScriptRunner_t &runner, uint64_t &work ) {
	if ( !runner.scriptTargetName[ 0 ] ) {
		idStr::Copynz( runner.scriptTargetName, runner.targetName, sizeof( runner.scriptTargetName ) );
	}
	if ( runner.scriptTargetName[ 0 ] ) {
		return true;
	}
	// Raven permits anonymous members of a cinematic cast. The native spawner
	// needs an actor alias even for a self-directed spawnscript. Keep the
	// spawner unnamed and reserve a distinct identity for the spawned actor.
	// Check references as well as definitions, including later and duplicate keys.
	const uint64_t charge = uint64_t( entities.PairCount( ) ) + entities.Count( );
	for ( int suffix = 0; suffix <= entities.PairCount( ); ++suffix ) {
		if ( charge > work ) {
			common->Warning( "jkxQ3Convert: Academy entity %d NPC_targetname allocation exceeded work budget",
							 runner.sourceEntity );
			return false;
		}
		work -= charge;
		idStr::snPrintf( runner.scriptTargetName, sizeof( runner.scriptTargetName ), "q3_cinematic_actor_%d_%d",
						 runner.sourceEntity, suffix );
		bool used = false;
		for ( int i = 0; i < entities.Count( ) && !used; ++i ) {
			for ( int j = 0; j < entities.Entity( i )->pairCount; ++j ) {
				if ( entities.Equal( entities.Pair( i, j )->value, runner.scriptTargetName ) ) {
					used = true;
					break;
				}
			}
		}
		if ( !used ) {
			return true;
		}
	}
	return false;
}

static bool ReadAcademyScenery( const bspView_t &bsp, assetSet_t &assets, const char *scene, const arena_t &arena,
								campaignRunners_t &campaign, uint64_t &work, idList<skipBinding_t> *bindings = NULL ) {
	const bool		 multiplayer = !arena.longName.IsEmpty( );
	int				 combatPointCount = 0;
	entityView_t	 entities;
	entitySettings_t limits;
	limits.limits.maximumReferences = work;
	if ( !entities.Open( bsp, limits ) ) {
		common->Warning( "jkxQ3Convert: Academy %s entity %d parse error %d at offset %d", scene,
						 entities.Diagnostic( ).entity, int( entities.Diagnostic( ).error ),
						 entities.Diagnostic( ).offset );
		return false;
	}
	work -= entities.Diagnostic( ).references;
	mapRules_t				  sceneRules;
	idList<const mapRule_t *> castBindings;
	if ( !ReadMapRules( idStr( "jk3/" ) + outputNamespace.RuleStem( scene ), sceneRules ) ||
		 !BindSceneActors( sceneRules, entities, "cast", castBindings ) ) {
		return false;
	}
	bool scopedCast	   = false;
	bool externalSpawn = true;
	for ( int r = 0; r < sceneRules.entries.Num( ); ++r ) {
		const mapRule_t &rule = sceneRules.entries[ r ];
		scopedCast |= rule.kind == "cast";
		if ( rule.kind == "scene" ) {
			externalSpawn = rule.set.GetBool( "externalSpawn", "1" );
		}
	}
	for ( int i = 1; i < entities.Count( ); ++i ) {
		const entityString_t *type = entities.Find( i, "classname" );
		if ( type == NULL ) {
			continue;
		}
		const bool decomplete = arena.siege && entities.Equal( *type, "info_siege_decomplete" );
		const bool endRound	  = arena.siege && entities.Equal( *type, "target_siege_end" );
		if ( decomplete || endRound ) {
			// Both are use-only receivers. Neither forwards its own target
			// or advertises an objective icon on the radar.
			mapScriptRunner_t receiver = { };
			receiver.sourceEntity	   = i;
			receiver.siegeTarget	   = true;
			receiver.siegeEnd		   = endRound;
			receiver.siegeDecomplete   = decomplete;
			bool found;
			if ( campaign.entries.Num( ) >= 4096 || !entities.Vector( i, "origin", receiver.origin, found ) ||
				 !RunnerText( entities, i, "targetname", receiver.targetName, sizeof( receiver.targetName ) ) ||
				 !RunnerText( entities, i, "script_targetname", receiver.scriptTargetName,
							  sizeof( receiver.scriptTargetName ) ) ) {
				return false;
			}
			if ( decomplete &&
				 ( !ArenaBrushInt( entities, i, "side", receiver.siegeSide ) || receiver.siegeSide < 1 ||
				   receiver.siegeSide > 2 || !ArenaBrushInt( entities, i, "objective", receiver.siegeObjective ) ||
				   receiver.siegeObjective < 1 || receiver.siegeObjective > 16 ||
				   !arena.sides[ receiver.siegeSide - 1 ].objectives[ receiver.siegeObjective - 1 ].present ) ) {
				common->Warning( "jkxQ3Convert: invalid Siege decomplete entity %d", i );
				continue;
			}
			campaign.entries.Append( receiver );
			continue;
		}
		if ( arena.siege && entities.Equal( *type, "misc_siege_item" ) ) {
			const idStr			   cueRoot = idStr( scene ) + "_siege";
			campaignSoundContext_t sounds  = { assets, cueRoot, campaign.siegeSounds };
			char				   sample[ 512 ];
			mapScriptRunner_t	   item = { };
			item.sourceEntity			= i;
			item.siegeItem				= true;
			item.modelFrames			= 1;
			bool found;
			if ( campaign.entries.Num( ) >= 4096 || !ReadPlacedModel( entities, i, true, 0, item, NULL, true ) ||
				 !entities.Vector( i, "origin", item.origin, found ) ||
				 !RunnerText( entities, i, "pickupsound", sample, sizeof( sample ) ) ||
				 ( sample[ 0 ] &&
				   !CollectCampaignAudio( sounds, sample, ICARUS_SOUND_ATTENUATED, false, item.keyPickupSound ) ) ||
				 !RunnerText( entities, i, "icon", item.siegeIcon, sizeof( item.siegeIcon ) ) ) {
				common->Warning( "jkxQ3Convert: unsupported Siege item at entity %d", i );
				return false;
			}
			const idMat3 axis =
				idAngles( item.placedAngles[ 0 ], item.placedAngles[ 1 ], item.placedAngles[ 2 ] ).ToMat3( );
			memcpy( item.placedAxis, axis.ToFloatPtr( ), sizeof( item.placedAxis ) );
			campaign.entries.Append( item );
			continue;
		}
		// WriteWorldTargets owns scripted ships. Keep static displays in the scenery pass.
		if ( !multiplayer && FlybyKind( entities, i, true ) != FLYBY_NONE ) {
			continue;
		}
		if ( !multiplayer && entities.Equal( *type, "trigger_location" ) ) {
			if ( campaign.entries.Num( ) >= 4096 ) {
				return false;
			}
			ReadCampaignLocation( bsp, entities, i, campaign );
			continue;
		}
		if ( entities.Equal( *type, "point_combat" ) ) {
			if ( campaign.entries.Num( ) >= 4096 ||
				 !ReadCombatPoint( entities, i, combatPointCount, true, campaign ) ) {
				return false;
			}
			continue;
		}
		if ( !multiplayer && entities.Equal( *type, "target_secret" ) ) {
			mapScriptRunner_t	   secret = { };
			campaignSoundContext_t sounds = { assets, scene, campaign.sounds };
			if ( campaign.entries.Num( ) >= 4096 || !ReadCampaignSecret( entities, i, sounds, secret ) ) {
				common->Warning( "jkxQ3Convert: cannot bind Academy secret target %d", i );
				return false;
			}
			campaign.entries.Append( secret );
			continue;
		}
		if ( !multiplayer &&
			 ( entities.Equal( *type, "misc_model_ammo_rack" ) || entities.Equal( *type, "misc_model_gun_rack" ) ) ) {
			mapScriptRunner_t rack = { };
			rack.sourceEntity	   = i;
			bool found;
			int	 flags = 0;
			// G_Spawn leaves an unauthored origin at zero. Still reject malformed vectors.
			if ( campaign.entries.Num( ) >= 4096 || !entities.Vector( i, "origin", rack.origin, found ) ||
				 !ArenaBrushInt( entities, i, "spawnflags", flags ) ||
				 !PrepareRack( entities, i, entities.Equal( *type, "misc_model_gun_rack" ), flags, rack ) ) {
				common->Warning( "jkxQ3Convert: unsupported Academy rack %d", i );
				return false;
			}
			campaign.entries.Append( rack );
			continue;
		}
		if ( !multiplayer &&
			 ( entities.Equal( *type, "misc_gas_tank" ) || entities.Equal( *type, "misc_model_bomb_planted" ) ||
			   entities.Equal( *type, "misc_trip_mine" ) ) ) {
			mapScriptRunner_t	   hazard = { };
			campaignSoundContext_t sounds = { assets, scene, campaign.sounds };
			if ( !( entities.Equal( *type, "misc_trip_mine" )
						? ReadMapMine( entities, i, hazard )
						: ReadCampaignTank( entities, i, sounds, hazard,
											entities.Equal( *type, "misc_model_bomb_planted" ) ) ) ) {
				common->Warning( "jkxQ3Convert: skipped Academy hazard %d with unresolved model, cue or fields", i );
				continue;
			}
			campaign.entries.Append( hazard );
			continue;
		}
		const char *cast   = scopedCast ? ( castBindings[ i ] ? castBindings[ i ]->set.GetString( "def" ) : NULL )
										: AcademyCinematicCast( entities, *type );
		const bool	howler = entities.Equal( *type, "NPC_Monster_Howler" );
		const academyInfantry_t *trooper  = multiplayer ? NULL : AcademyInfantrySpawner( entities, *type );
		const arenaNPC_t specialist = multiplayer ? arenaNPC_t{ } : AcademySpecialist( entities, i, *type, false );
		const bool				 cultist	= specialist.role && entities.Equal( *type, "NPC_Cultist_Saber" );
		// SP_trigger_hurt installs hurt_use only for TOGGLE. A dormant
		// usescript on an ordinary damage volume is never scheduled.
		int		   hurtFlags = 0;
		const bool arenaHurt =
			multiplayer && entities.Equal( *type, "trigger_hurt" ) && entities.Find( i, "usescript" );
		if ( arenaHurt && !ArenaBrushInt( entities, i, "spawnflags", hurtFlags ) ) {
			return false;
		}
		const bool arenaRunner = multiplayer && entities.Equal( *type, "target_scriptrunner" );
		const bool arenaSpawn  = multiplayer && entities.Find( i, "spawnscript" );
		const bool arenaUse	   = multiplayer && entities.Find( i, "usescript" );
		// Scripted Siege relays and counters use the full codemp target
		// behavior, including the terminal counter pulse and one-shot owner.
		const bool siegeOnly = arena.siege && ( arenaSpawn || arenaUse ) &&
							   ( entities.Equal( *type, "target_counter" ) || entities.Equal( *type, "target_relay" ) );
		const bool counter	 = arena.siege && !siegeOnly && entities.Equal( *type, "target_counter" );
		const bool relay	 = arena.siege && !siegeOnly && entities.Equal( *type, "target_relay" );
		const bool worldTarget =
			multiplayer ? !counter && !relay &&
							  ( ( arenaHurt && ( hurtFlags & 2 ) ) || ArenaWorldUseTarget( entities, *type ) ||
								( entities.Equal( *type, "light" ) && entities.Find( i, "targetname" ) ) )
						: WorldTargetClass( entities, i, true, false ) != NULL ||
							  entities.Equal( *type, "shooter_plasma" ) || entities.Equal( *type, "emplaced_gun" ) ||
							  entities.Equal( *type, "emplaced_eweb" ) || entities.Equal( *type, "target_push" ) ||
							  entities.Equal( *type, "trigger_hurt" ) || entities.Equal( *type, "target_speaker" ) ||
							  entities.Equal( *type, "target_laser" ) || entities.Equal( *type, "light" ) ||
							  entities.Equal( *type, "misc_dlight" ) || entities.Equal( *type, "target_play_music" );
		if ( ( worldTarget || arenaRunner ) && !arenaSpawn && !entities.Find( i, "usescript" ) ) {
			continue;
		}
		// Animated and usable props need their own model states, not a rigid cinematic mover.
		const bool cinematicProp = entities.Equal( *type, "misc_model_breakable" ) &&
								   entities.Find( i, "script_targetname" ) && !entities.Find( i, "spawnflags" );
		const entityString_t *saberType	 = entities.Find( i, "sabertype" );
		const entityString_t *spawnFlags = entities.Find( i, "spawnflags" );
		// Suspended, no-glow player display. Do not turn pickups into scenery.
		const bool displaySaber = entities.Equal( *type, "weapon_saber" ) && saberType &&
								  entities.Equal( *saberType, "player" ) && spawnFlags &&
								  entities.Equal( *spawnFlags, "65" );
		// USE_NOT_BREAK alone is an externally animated prop. Do not
		// absorb destructible or player-usable entities into static scenery.
		const bool animated = entities.Equal( *type, "misc_model_breakable" ) && spawnFlags &&
							  entities.Equal( *spawnFlags, "64" ) && entities.Find( i, "script_targetname" ) &&
							  !entities.Find( i, "health" ) && !entities.Find( i, "usescript" ) &&
							  !entities.Find( i, "target" );
		// Academy misc_model_breakable_init leaves unflagged, healthless scenery non-solid.
		// Exclude interactive props and anything with extra scripted or damage state.
		const bool inert = entities.Equal( *type, "misc_model_breakable" ) && SimplePlacedModel( entities, i ) &&
						   ( !spawnFlags || entities.Equal( *spawnFlags, "0" ) );
		const bool faller = multiplayer && entities.Equal( *type, "misc_faller" );
		const bool throwable =
			!multiplayer && entities.Equal( *type, "misc_model_breakable" ) &&
			( entities.Find( i, "target4" ) || entities.Find( i, "throwtarget" ) || entities.Find( i, "gravity" ) );
		const bool staticModel = entities.Equal( *type, "misc_model_static" );
		const bool placed	   = inert || animated || displaySaber || cinematicProp || staticModel;
		const bool tag	  = entities.Equal( *type, "ref_tag" );
		const bool exit	  = entities.Equal( *type, "target_level_change" );
		const int  goal =
			multiplayer || entities.Equal( *type, "waypoint_navgoal" ) ? NavGoalSize( entities, *type ) : 0;
		const bool rosh	  = entities.Equal( *type, "NPC_Rosh_Penin" );
		const bool activate	  = entities.Equal( *type, "target_activate" );
		const bool changeActive = activate || entities.Equal( *type, "target_deactivate" );
		const bool checkpoint = entities.Equal( *type, "target_autosave" );
		const bool trigger	  = entities.Equal( *type, "trigger_once" ) || entities.Equal( *type, "trigger_multiple" );
		const bool usable	  = entities.Equal( *type, "func_usable" );
		const bool staticUse	= InteractiveStatic( entities, i );
		const bool mover		= staticUse && entities.Find( i, "script_targetname" );
		const bool breakable	= !multiplayer && entities.Equal( *type, "func_breakable" );
		const bool door			= entities.Equal( *type, "func_door" );
		const bool platform		= multiplayer && entities.Equal( *type, "func_plat" );
		const bool glass		= entities.Equal( *type, "func_glass" );
		const bool wall			= entities.Equal( *type, "func_wall" );
		const bool brush		= wall || usable || staticUse || trigger || breakable || door || platform || glass;
		const bool objective	= arena.siege && entities.Equal( *type, "info_siege_objective" );
		if ( !worldTarget && !relay && !objective && !cast && !counter && !howler && !trooper && !specialist.role &&
			 !brush && !changeActive && !checkpoint && !rosh && !placed && !throwable && !faller && !tag && !exit &&
			 !goal && !entities.Equal( *type, "target_scriptrunner" ) ) {
			continue;
		}
		mapScriptRunner_t runner = { };
		runner.sourceEntity		 = i;
		runner.arenaRunner		 = arenaRunner;
		runner.siegeOnly		 = siegeOnly;
		bool found;
		if ( usable || staticUse || breakable || placed || throwable ) {
			float forceVisible = 0;
			if ( !entities.Scalar( i, "forcevisible", forceVisible, found ) ) {
				common->Warning( "jkxQ3Convert: invalid forcevisible on Academy entity %d", i );
				return false;
			}
			runner.forceVisible = found && forceVisible != 0;
		}
		if ( campaign.entries.Num( ) >= 4096 || !entities.Vector( i, "origin", runner.origin, found ) ||
			 ( !brush && !found && !staticModel && !arenaRunner &&
			   !( worldTarget && ( multiplayer || entities.Equal( *type, "trigger_hurt" ) ) ) ) ||
			 !RunnerText( entities, i, "targetname", runner.targetName, sizeof( runner.targetName ) ) ||
			 !RunnerText( entities, i, "script_targetname", runner.scriptTargetName,
						  sizeof( runner.scriptTargetName ) ) ) {
			common->Warning( "jkxQ3Convert: invalid Academy entity %d", i );
			return false;
		}
		if ( faller ) {
			float interval = 500;
			float fudge	   = 0;
			if ( !entities.Scalar( i, "interval", interval, found ) ||
				 !entities.Scalar( i, "fudgefactor", fudge, found ) || interval < 0 || interval > 1073741824 ||
				 fudge < 0 || fudge >= 1073741824 || interval != int( interval ) || fudge != int( fudge ) ) {
				return false;
			}
			runner.faller		  = true;
			runner.fallerInterval = int( interval );
			runner.fallerFudge	  = int( fudge );
			campaign.entries.Append( runner );
			continue;
		}
		if ( throwable && !ReadThrownModel( entities, i, true, runner ) ) {
			return false;
		}
		runner.siegeTarget = ( arena.siege && ( counter || relay || objective ) ) || ( multiplayer && changeActive );
		if ( relay || objective ) {
			float flags;
			if ( !RunnerText( entities, i, "target", runner.relayTarget, sizeof( runner.relayTarget ) ) ||
				 !entities.Scalar( i, "spawnflags", flags, found ) ) {
				return false;
			}
			if ( !found ) {
				flags = 0;
			}
			if ( objective ) {
				float side;
				float number;
				if ( ( flags != 0 && flags != 8 ) || !entities.Scalar( i, "side", side, found ) || !found ||
					 ( side != 1 && side != 2 ) || !entities.Scalar( i, "objective", number, found ) || !found ||
					 number < 1 || number > 16 || number != int( number ) ||
					 !arena.sides[ int( side ) - 1 ].objectives[ int( number ) - 1 ].present ) {
					common->Warning( "jkxQ3Convert: invalid Siege objective entity %d", i );
					return false;
				}
				runner.siegeSide	  = int( side );
				runner.siegeObjective = int( number );
				runner.radarHidden	  = flags == 8;
			} else {
				runner.inactive = flags == 128;
				// codemp target_relay_use accepts a named endpoint even when
				// G_UseTargets has no downstream target to activate.
				if ( ( flags != 0 && flags != 128 ) ||
					 ( !runner.relayTarget[ 0 ] && !runner.targetName[ 0 ] && !HasShaderRemap( entities, i ) ) ||
					 entities.Find( i, "usescript" ) || !entities.Scalar( i, "wait", runner.wait, found ) ) {
					common->Warning( "jkxQ3Convert: unsupported Siege relay %d", i );
					return false;
				}
				if ( !found ) {
					runner.wait = 0;
				}
			}
			campaign.entries.Append( runner );
			continue;
		}
		// An authored BSET_USE needs the ordinary Academy script linker and
		// its skip dependencies. The relay remains the callback receiver.
		if ( changeActive ) {
			// target_activate_use still executes BSET_USE when G_SetActiveState
			// has no matching destination. Keep the receiver addressable.
			if ( !RunnerText( entities, i, "target", runner.relayTarget, sizeof( runner.relayTarget ) ) ||
				 ( !runner.relayTarget[ 0 ] && ( multiplayer || !runner.targetName[ 0 ] ) ) ) {
				common->Warning( "jkxQ3Convert: invalid Academy activation target %d", i );
				return false;
			}
			runner.changesActiveState = true;
			runner.activeState		  = activate;
		}
		if ( worldTarget && arenaSpawn && !arenaUse ) {
			runner.worldTarget = true;
			campaign.entries.Append( runner );
			continue;
		}
		if ( ( worldTarget || checkpoint || changeActive ) && entities.Find( i, "usescript" ) ) {
			runner.worldTarget	 = worldTarget;
			runner.checkpoint	 = checkpoint;
			runner.relayCallback = true;
		} else if ( changeActive ) {
			runner.count = -1;
			campaign.entries.Append( runner );
			continue;
		} else if ( checkpoint || counter || brush ) {
			if ( !RunnerText( entities, i, "target", runner.relayTarget, sizeof( runner.relayTarget ) ) ) {
				return false;
			}
			if ( counter ) {
				float count;
				if ( !entities.Scalar( i, "count", count, found ) || count < 0 || count > 100000 ||
					 count != int( count ) ||
					 ( !runner.relayTarget[ 0 ] && !( multiplayer && HasShaderRemap( entities, i ) ) ) ||
					 entities.Find( i, "bounceCount" ) ||
					 !RunnerText( entities, i, "target2", runner.counterTarget2, sizeof( runner.counterTarget2 ) ) ) {
					return false;
				}
				runner.counter = true;
				runner.count   = found && count > 0 ? int( count ) : 2;
				runner.wait	   = -1;
				campaign.entries.Append( runner );
				continue;
			}
			if ( checkpoint ) {
				runner.checkpoint		  = true;
				runner.count			  = -1;
				campaign.entries.Append( runner );
				continue;
			}
			float	   flags;
			char	   modelName[ 32 ];
			int		   modelIndex;
			bspModel_t model;
			if ( !RunnerText( entities, i, "model", modelName, sizeof( modelName ) ) || modelName[ 0 ] != '*' ||
				 !ModelIndex( modelName + 1, bsp.RecordCount( LUMP_MODELS ), modelIndex ) || modelIndex <= 0 ||
				 !bsp.ReadModel( modelIndex, model ) || !entities.Scalar( i, "spawnflags", flags, found ) ) {
				return false;
			}
			if ( !found ) {
				flags = 0;
			}
			if ( glass ) {
				campaignSoundContext_t sounds = { assets, scene, campaign.sounds };
				if ( !ReadGlass( bsp, entities, i, runner, sounds ) ) {
					return false;
				}
				runner.inactive		  = ( int( flags ) & 128 ) != 0;
				runner.playerUseBrush = multiplayer && ( int( flags ) & 64 ) != 0;
			} else if ( platform || door ) {
				if ( !ReadBrushMover( entities, i, modelIndex, platform, multiplayer, flags, runner ) ) {
					return false;
				}
				if ( !runner.usableModel ) {
					continue;
				}
			} else if ( trigger ) {
				float hideRadius = 0;
				if ( !multiplayer && !entities.Scalar( i, "radius", hideRadius, found ) ) {
					return false;
				}
				if ( flags < 0 || flags > 65535 || flags != int( flags ) ||
					 ( int( flags ) & ~( 1 | 2 | 4 | ( multiplayer ? 8 : 32 ) | 16 | 128 | 2048 ) ) ) {
					if ( arenaUse || arenaSpawn ) {
						common->Warning( "jkxQ3Convert: unsupported scripted trigger %d flags %g", i, flags );
						return false;
					}
					continue;
				}
				int siegeItem = 0;
				int balance	  = 0;
				if ( multiplayer ) {
					int useTime;
					if ( !ArenaBrushInt( entities, i, "siegetrig", siegeItem ) ||
						 ( entities.Equal( *type, "trigger_multiple" ) &&
						   !ArenaBrushInt( entities, i, "teambalance", balance ) ) ||
						 !ArenaBrushInt( entities, i, "usetime", useTime ) ) {
						return false;
					}
				}
				if ( !siegeItem && !balance && !hideRadius && !entities.Find( i, "usescript" ) && !arenaSpawn &&
					 !runner.relayTarget[ 0 ] && !HasAmbientSet( entities, i ) &&
					 !( multiplayer && HasShaderRemap( entities, i ) ) ) {
					continue;
				}
				runner.triggerModel = modelIndex;
				runner.triggerFlags	   = int( flags );
				runner.triggerAnyActor = !( runner.triggerFlags & ( 1 | 16 ) );
				runner.triggerNPCOnly  = !( runner.triggerFlags & 1 ) && ( runner.triggerFlags & 16 );
				runner.triggerFacing   = ( runner.triggerFlags & 2 ) != 0;
				runner.triggerUse	   = ( runner.triggerFlags & 4 ) != 0;
				runner.inactive		   = ( runner.triggerFlags & 128 ) != 0;
				if ( !entities.Scalar( i, "angle", runner.triggerYaw, found ) ||
					 !entities.Scalar( i, "random", runner.triggerRandom, found ) ||
					 !RunnerText( entities, i, "NPC_targetname", runner.triggerNPCName,
								  sizeof( runner.triggerNPCName ) ) ||
					 !RunnerText( entities, i, "target2", runner.triggerExitTarget,
								  sizeof( runner.triggerExitTarget ) ) ||
					 ( runner.triggerExitTarget[ 0 ] &&
					   !entities.Scalar( i, "speed", runner.triggerExitDelay, found ) ) ) {
					return false;
				}
				if ( !entities.Scalar( i, "wait", runner.wait, found ) ||
					 !entities.Scalar( i, "delay", runner.delay, found ) ) {
					return false;
				}
				if ( entities.Equal( *type, "trigger_once" ) ) {
					runner.wait = -1;
				}
				if ( multiplayer ) {
					// Both trigger spawners use G_SpawnInt for delay before
					// converting seconds to milliseconds. Runners use float.
					if ( runner.delay < 0 || runner.delay > 2147483 ) {
						return false;
					}
					runner.delay = float( int( runner.delay ) );
				}
				if ( entities.Find( i, "usescript" ) ) {
					char				 callback[ 512 ];
					campaignRunContext_t context = { assets, work, NULL, multiplayer };
					runner.triggerCallback		 = true;
					if ( !RunnerText( entities, i, "usescript", callback, sizeof( callback ) ) ||
						 !CanonicalIcarusPath( callback, runner.sourceScript ) ||
						 !LinkCampaignRunner( context, campaign, scene, runner ) ) {
						return false;
					}
					continue;
				}
			} else {
				runner.usableModel	 = modelIndex;
				runner.scriptedMover = mover || ( usable && runner.scriptTargetName[ 0 ] );
				if ( ( wall && !ReadWall( flags, runner ) ) ||
					 ( ( usable || staticUse ) && !ReadBrushUse( entities, i, staticUse, flags, runner ) ) ) {
					return false;
				}
				// STARTOFF | BLOCKCHECK collision brushes become walkable when enabled.
				runner.toggleFloor = usable && !runner.scriptedMover && flags == 17 && model.surfaceCount == 0 &&
									 !( multiplayer && entities.Find( i, "usescript" ) );
				if ( runner.toggleFloor ) {
					runner.worldBrush = false;
				}
				if ( breakable ) {
					runner.breakable = true;
				}
			}
			if ( ( !glass && !breakable && !runner.worldBrush && !runner.slidingDoor ) ||
				 !entities.Find( i, "usescript" ) || ( multiplayer && !runner.worldBrush ) ) {
				if ( multiplayer && ( runner.worldBrush || runner.slidingDoor ) && entities.Find( i, "usescript" ) ) {
					common->Printf( "Academy deferred multiplayer brush script %d\n", i );
				}
				campaign.entries.Append( runner );
				continue;
			}
			runner.usableCallback = true;
		}
		if ( cast || howler || trooper || rosh || specialist.role ) {
			float flags = 0;
			if ( !entities.Scalar( i, "spawnflags", flags, found ) || flags < 0 || flags > 65535 ||
				 flags != float( int( flags ) ) ) {
				common->Warning( "jkxQ3Convert: Academy actor %d invalid spawnflags", i );
				return false;
			}
			const int  bits		 = found ? int( flags ) : 0;
			const bool cinematic = cast && ( bits & 32 );
			if ( !cinematic && !howler && !trooper && !specialist.role &&
				 !( rosh && ( bits & ~( 2048 | 4096 ) ) == 2 ) ) {
				continue;
			}
			runner.actorSpawnFlags = bits;
			runner.noJediDelay	   = entities.Find( i, "nodelay" ) != NULL;
			if ( trooper && entities.Equal( *type, "NPC_StormtrooperOfficer" ) ) {
				runner.actorSpawnFlags |= 1;
			}
			if ( !entities.Scalar( i, "delay", runner.actorDelay, found ) ||
				 !entities.Scalar( i, "wait", runner.actorWait, found ) || runner.actorDelay < 0 ||
				 runner.actorDelay > 600 || runner.actorWait < -600 || runner.actorWait > 600 ||
				 !RunnerText( entities, i, "opentarget", runner.actorOpenTarget, sizeof( runner.actorOpenTarget ) ) ||
				 !RunnerText( entities, i, "target3", runner.actorRemoveTarget, sizeof( runner.actorRemoveTarget ) ) ||
				 !RunnerText( entities, i, "NPC_targetname", runner.scriptTargetName,
							  sizeof( runner.scriptTargetName ) ) ||
				 !entities.Scalar( i, "angle", runner.actorYaw, found ) ||
				 !RunnerText( entities, i, "NPC_target", runner.relayTarget, sizeof( runner.relayTarget ) ) ) {
				return false;
			}
			runner.actorSpawnOnStart = !runner.targetName[ 0 ];
			runner.checkSpawnFloor	 = cinematic && !( bits & 128 );
			runner.actorSpawnCombat	 = !cinematic;
			if ( cinematic ) {
				if ( !BindCinematicActorName( entities, runner, work ) ) {
					return false;
				}
				idStr::Copynz( runner.actorSpawnDef, cast, sizeof( runner.actorSpawnDef ) );
			} else if ( specialist.role ) {
				const bool beast = CampaignBeast( specialist.role );
				if ( beast && ( !OutcastCreatureMedia( specialist.role, true ) ||
								!ReadCreatureFields( entities, i, runner ) ) ) {
					return false;
				}
				idStr::snPrintf( runner.actorSpawnDef, sizeof( runner.actorSpawnDef ),
								 beast ? "jk3_campaign_npc_%s" : "academy_%s", specialist.role );
				runner.randomCultist = specialist.randomSaber;
				// G_SpawnInt reports key presence, even for an authored zero.
			} else if ( trooper ) {
				char authored[ 128 ] = { };
				if ( trooper->authored && !RunnerText( entities, i, "NPC_type", authored, sizeof( authored ) ) ) {
					return false;
				}
				const char *profile = AcademyInfantryProfile( *trooper, runner.actorSpawnFlags, authored );
				if ( !profile ) {
					common->Warning( "jkxQ3Convert: unsupported Academy infantry NPC_type %s on entity %d", authored,
									 i );
					continue;
				}
				idStr::snPrintf( runner.actorSpawnDef, sizeof( runner.actorSpawnDef ), "academy_%s", profile );
			} else {
				const char *definition = howler	   ? ( bits & 32 ? "academy_howler_cinematic" : "academy_howler" )
										 : cultist ? "academy_cultist_saber"
												   : "rosh_penin_noforce";
				idStr::Copynz( runner.actorSpawnDef, definition, sizeof( runner.actorSpawnDef ) );
			}
			campaignRunContext_t context = { assets, work, NULL };
			const char			*roles[]  = { "spawn", "death", "attack", "victory" };
			const char			*fields[] = { "spawnscript", "deathscript", "attackscript", "victoryscript" };
			char *handlers[] = { runner.actorSpawnFunction, runner.actorDeathFunction, runner.actorAttackFunction,
								 runner.actorVictoryFunction };
			for ( int j = 0; j < 4; ++j ) {
				char callback[ 512 ];
				if ( !RunnerText( entities, i, fields[ j ], callback, sizeof( callback ) ) ) {
					common->Warning( "jkxQ3Convert: Academy actor %d invalid %s", i, fields[ j ] );
					return false;
				}
				if ( !callback[ 0 ] ) {
					continue;
				}
				mapScriptRunner_t link = { };
				link.sourceEntity	   = i;
				if ( j >= 2 && !idStr::Icmpn( callback, "bs_", 3 ) ) {
					if ( strlen( callback ) >= sizeof( runner.actorAttackFunction ) ||
						 !idGameDirPolicy::IsPortableSegment( callback ) ) {
						return false;
					}
					idStr::Copynz( handlers[ j ], callback, sizeof( runner.actorAttackFunction ) );
					continue;
				}
				if ( cinematic && externalSpawn && j == 0 ) {
					if ( !CanonicalIcarusPath( callback, runner.sourceScript ) ) {
						common->Warning( "jkxQ3Convert: Academy actor %d invalid spawnscript path '%s'", i, callback );
						return false;
					}
					idStr function = callback;
					function.ToLower( );
					function.Replace( "/", "_" );
					if ( !idGameDirPolicy::IsPortableSegment( function ) ||
						 function.Length( ) + 13 >= int( sizeof( runner.actorSpawnFunction ) ) ) {
						common->Warning( "jkxQ3Convert: Academy actor %d invalid spawnscript function '%s'", i,
										 callback );
						return false;
					}
					idStr::snPrintf( runner.actorSpawnFunction, sizeof( runner.actorSpawnFunction ), "jk3::icarus_%s",
									 function.c_str( ) );
					continue;
				}
				if ( !CanonicalIcarusPath( callback, link.sourceScript ) ) {
					return false;
				}
				assetReference_t program;
				if ( !assets.Find( link.sourceScript, program ) ) {
					common->Printf( "Academy entity %d missing source callback %s\n", i, link.sourceScript );
					continue;
				}
				if ( !LinkCampaignRunner( context, campaign, scene, link, roles[ j ] ) ) {
					return false;
				}
				if ( j == 0 ) {
					idStr::Copynz( runner.sourceScript, link.sourceScript, sizeof( runner.sourceScript ) );
				}
				idStr::snPrintf( handlers[ j ], 64, "jk3::icarus_%s_%d", roles[ j ], i );
			}
			campaign.entries.Append( runner );
			continue;
		}
		if ( tag ) {
			if ( !runner.targetName[ 0 ] || !ReadReferenceTag( entities, i, runner, work ) ) {
				common->Warning( "jkxQ3Convert: Academy ref_tag %d invalid targetname or transform '%s'", i,
								 runner.targetName );
				return false;
			}
			campaign.entries.Append( runner );
			continue;
		}
		if ( exit && !multiplayer ) {
			char map[ 96 ];
			if ( !RunnerText( entities, i, "mapname", map, sizeof( map ) ) ||
				 !idGameDirPolicy::IsPortableSegment( map[ 0 ] == '+' ? map + 1 : map ) ||
				 !RunnerText( entities, i, "tier_storyinfo", runner.tierStory, sizeof( runner.tierStory ) ) ||
				 !RunnerText( entities, i, "storyhead", runner.storyHead, sizeof( runner.storyHead ) ) ||
				 !RunnerText( entities, i, "saber_menu", runner.saberMenu, sizeof( runner.saberMenu ) ) ||
				 !RunnerText( entities, i, "weapon_menu", runner.weaponMenu, sizeof( runner.weaponMenu ) ) ||
				 !RunnerText( entities, i, "spawnflags", runner.exitFlags, sizeof( runner.exitFlags ) ) ) {
				return false;
			}
			// The exit is the owner of BSET_USE. It must not also be emitted as
			// an independent script runner listening on the same targetname.
			char callback[ 512 ];
			if ( !RunnerText( entities, i, "usescript", callback, sizeof( callback ) ) ) {
				return false;
			}
			if ( *callback && idStr::Icmp( callback, "NULL" ) ) {
				campaignRunContext_t context = { assets, work, NULL };
				if ( !CanonicalIcarusPath( callback, runner.sourceScript ) ||
					 !LinkCampaignRunner( context, campaign, scene, runner, "exit" ) ) {
					return false;
				}
				idStr::snPrintf( runner.actorUseFunction, sizeof( runner.actorUseFunction ), "jk3::icarus_exit_%d", i );
			}
			if ( map[ 0 ] == '+' || !idStr::Icmp( map, "disconnect" ) ) {
				idStr::Copynz( runner.nextMap, map, sizeof( runner.nextMap ) );
			} else {
				if ( !RunnerText( entities, i, "target", runner.exitSpawnTarget, sizeof( runner.exitSpawnTarget ) ) ) {
					common->Warning( "jkxQ3Convert: invalid Academy exit destination at source entity %d", i );
					return false;
				}
				idStr::snPrintf( runner.nextMap, sizeof( runner.nextMap ), "%s/%s", outputNamespace.maps, map );
			}
			campaign.entries.Append( runner );
			continue;
		}
		if ( !placed && !runner.placedSource[ 0 ] ) {
			float flags;
			if ( !entities.Scalar( i, "spawnflags", flags, found ) ) {
				return false;
			}
			if ( !found ) {
				flags = 0;
			}
			if ( goal ) {
				// Academy SP filters difficulty before SP_waypoint_navgoal tests
				// SOLID_OK. The high difficulty bits are independent of node flags.
				const int skillMask = multiplayer ? 0 : ( 7 << 8 );
				if ( flags < 0 || flags > ( skillMask | 7 ) || flags != int( flags ) ||
					 ( int( flags ) & ~( skillMask | 7 ) ) ) {
					common->Warning( "jkxQ3Convert: Academy navgoal %d invalid spawnflags %g", i, flags );
					return false;
				}
				if ( !entities.Scalar( i, "radius", runner.navGoalRadius, found ) || runner.navGoalRadius < 0 ||
					 runner.navGoalRadius > 4096 ) {
					common->Warning( "jkxQ3Convert: Academy navgoal %d invalid radius", i );
					return false;
				}
				runner.excludedSkills = ( int( flags ) & skillMask ) >> 8;
				runner.navGoalSize	  = goal;
				runner.navGoalSolidOK = ( int( flags ) & 1 ) != 0;
				campaign.entries.Append( runner );
				continue;
			}
			char  callback[ 512 ];
			float count;
			// SP_target_scriptrunner reads INACTIVE and scriptrunner_run
			// reads RUN_ON_ACTIVATOR. The editor's unused bit 4 can coexist
			// with those flags on Academy campaign runners.
			const int runnerMask = 1 | 128 | ( !multiplayer && entities.Equal( *type, "target_scriptrunner" ) ? 4 : 0 );
			if ( !RunnerText( entities, i, "usescript", callback, sizeof( callback ) ) ||
				 ( !( arenaRunner && !arenaUse ) && !CanonicalIcarusPath( callback, runner.sourceScript ) ) ||
				 !entities.Scalar( i, "delay", runner.delay, found ) ||
				 !entities.Scalar( i, "wait", runner.wait, found ) || !entities.Scalar( i, "count", count, found ) ||
				 flags < 0 || flags > 65535 || flags != int( flags ) ||
				 ( !worldTarget && !runner.usableCallback && !runner.siegeTarget && ( int( flags ) & ~runnerMask ) ) ||
				 ( found && ( count < -1 || count > 100000 || count != int( count ) ) ) ) {
				common->Warning( "jkxQ3Convert: invalid Academy script runner %d", i );
				return false;
			}
			runner.count = runner.relayCallback ? -1 : ( found && ( !arenaRunner || count ) ? int( count ) : 1 );
			// SP_target_activate/deactivate in codemp install only use. They
			// never interpret the script runner's INACTIVE or run-on-activator bits.
			if ( !runner.usableCallback && !runner.siegeTarget ) {
				runner.inactive = ( int( flags ) & 128 ) != 0;
			}
			runner.runOnActivator = !runner.usableCallback && !runner.relayCallback && ( int( flags ) & 1 ) != 0;
			if ( arenaRunner && !arenaUse ) {
				campaign.entries.Append( runner );
				continue;
			}
			idStrList			 skips;
			campaignRunContext_t context = { assets, work, &skips };
			context.arenaUse			 = multiplayer;
			if ( !LinkCampaignRunner( context, campaign, scene, runner ) ) {
				if ( runner.relayCallback || runner.usableCallback || runner.arenaRunner ) {
					return false;
				}
				common->Printf( "Academy deferred runner %d: %s\n", i, runner.sourceScript );
				continue;
			}
			for ( int j = 0; j < skips.Num( ); ++j ) {
				bool bound = false;
				for ( int k = 0; k < campaign.entries.Num( ); ++k ) {
					if ( idStr::Icmp( campaign.entries[ k ].sourceScript, skips[ j ] ) == 0 ) {
						bound = true;
						break;
					}
				}
				if ( bound ) {
					continue;
				}
				mapScriptRunner_t skip = { };
				skip.cinematicSkip	   = true;
				skip.sourceEntity	   = i;
				skip.skipIndex = bindings ? ConsumeSkipBinding( *bindings, i, skips[ j ] ) : campaign.entries.Num( );
				if ( skip.skipIndex < 0 ) {
					common->Warning( "jkxQ3Convert: missing installed skip for entity %d script %s", i,
									 skips[ j ].c_str( ) );
					return false;
				}
				idStr::Copynz( skip.sourceScript, skips[ j ], sizeof( skip.sourceScript ) );
				if ( !LinkCampaignRunner( context, campaign, scene, skip ) ) {
					return false;
				}
			}
			continue;
		}
		runner.scriptedMover = cinematicProp;
		runner.modelFrames	 = animated ? -1 : 0;
		if ( displaySaber ) {
			if ( !entities.Vector( i, "angles", runner.placedAngles, found ) || !found ) {
				return false;
			}
			// Academy FinishSpawningItem raises even suspended items before G_SetOrigin.
			runner.origin[ 2 ] += 1.0f;
			runner.placedScenery = true;
			idStr::Copynz( runner.placedSource, "models/weapons2/saber_1/saber_1.glm", sizeof( runner.placedSource ) );
			idStr::Copynz( runner.placedModel, "cin_hilt_model", sizeof( runner.placedModel ) );
		} else if ( !runner.placedSource[ 0 ] &&
					!ReadPlacedModel( entities, i, true, 0, runner, NULL, staticModel, multiplayer ) ) {
			common->Warning( "jkxQ3Convert: Academy entity %d invalid model or transform", i );
			return false;
		}
		const idMat3 axis =
			idAngles( runner.placedAngles[ 0 ], runner.placedAngles[ 1 ], runner.placedAngles[ 2 ] ).ToMat3( );
		memcpy( runner.placedAxis, axis.ToFloatPtr( ), sizeof( runner.placedAxis ) );
		campaign.entries.Append( runner );
	}
	// Append mover samples after the existing speech and script cue allocations.
	doorSoundLibrary_t library;
	bool			   loaded = false;
	// Q3_Lerp2Pos and rotation callbacks also issue BMS events.
	// ReadWorldMovers skips scene-owned brushes, including arena lifts.
	// Collect these after the doors to preserve existing door cue indices.
	for ( int pass = 0; pass < 2; ++pass ) {
		for ( int i = 0; i < campaign.entries.Num( ); ++i ) {
			mapScriptRunner_t &mover = campaign.entries[ i ];
			if ( pass == 0 ? !mover.slidingDoor : !mover.platform && !IsInlineSurfaceEmitter( mover ) ) {
				continue;
			}
			char name[ 128 ];
			if ( !RunnerText( entities, mover.sourceEntity, "soundset", name, sizeof( name ) ) ) {
				return false;
			}
			if ( !name[ 0 ] ) {
				continue;
			}
			if ( !loaded ) {
				assetReference_t	  source;
				idList<unsigned char> bytes;
				if ( !assets.Find( "sound/sound.txt", source ) ||
					 !assets.Read( source, bytes, MAX_DOOR_SOUND_FILE_BYTES ) || uint64_t( bytes.Num( ) ) > work ||
					 !library.Open( reinterpret_cast<const char *>( bytes.Ptr( ) ), bytes.Num( ), true ) ) {
					common->Warning( "jkxQ3Convert: invalid Academy door sound library" );
					return false;
				}
				work -= uint64_t( bytes.Num( ) );
				loaded = true;
			}
			campaignSoundContext_t context = { assets, scene, campaign.sounds };
			if ( !CollectDoorSounds( library, name, mover, context, !mover.slidingDoor && !mover.platform ) ) {
				common->Warning( "jkxQ3Convert: unresolved Academy mover sound set %s on entity %d", name,
								 mover.sourceEntity );
				return false;
			}
			mover.doorSoundSet = true;
		}
	}
	if ( !multiplayer ) {
		campaignRunContext_t context = { assets, work };
		for ( int i = 1; i < entities.Count( ); ++i ) {
			const entityString_t *type = entities.Find( i, "classname" );
			if ( type && entities.Equal( *type, "NPC_Vehicle" ) &&
				 ( entities.Find( i, "spawnscript" ) || entities.Find( i, "deathscript" ) ) &&
				 VehicleProfile( entities, i, false ) &&
				 !LinkVehicleCallbacks( entities, i, context, campaign, scene ) ) {
				return false;
			}
		}
	}
	// G_SpawnGEntityFromSpawnVars starts BSET_SPAWN on the entity itself.
	// NPC spawners own their separate startup path. A spawn role emits a
	// second function without adding a second map entity or a use callback.
	if ( multiplayer ) {
		campaignRunContext_t context = { assets, work, NULL, true };
		for ( int i = 1; i < entities.Count( ); ++i ) {
			if ( !ArenaNPCRole( entities, i ).role ) {
				continue;
			}
			char			  callback[ 512 ];
			mapScriptRunner_t spawn = { };
			spawn.sourceEntity		= i;
			if ( !ArenaNPCScript( entities, i, callback, "attackscript" ) ||
				 ( callback[ 0 ] && ( !CanonicalIcarusPath( callback, spawn.sourceScript ) ||
									  !LinkCampaignRunner( context, campaign, scene, spawn, "npc_attack" ) ) ) ) {
				return false;
			}
			if ( !ArenaNPCScript( entities, i, callback, "victoryscript" ) ||
				 ( callback[ 0 ] && ( !CanonicalIcarusPath( callback, spawn.sourceScript ) ||
									  !LinkCampaignRunner( context, campaign, scene, spawn, "npc_victory" ) ) ) ) {
				return false;
			}
			if ( !ArenaNPCScript( entities, i, callback, "painscript" ) ||
				 ( callback[ 0 ] && ( !CanonicalIcarusPath( callback, spawn.sourceScript ) ||
									  !LinkCampaignRunner( context, campaign, scene, spawn, "npc_pain" ) ) ) ) {
				return false;
			}
			if ( !ArenaNPCScript( entities, i, callback, "awakescript" ) ||
				 ( callback[ 0 ] && ( !CanonicalIcarusPath( callback, spawn.sourceScript ) ||
									  !LinkCampaignRunner( context, campaign, scene, spawn, "npc_awake" ) ) ) ) {
				return false;
			}
			if ( !ArenaNPCScript( entities, i, callback, "fleescript" ) ||
				 ( callback[ 0 ] && ( !CanonicalIcarusPath( callback, spawn.sourceScript ) ||
									  !LinkCampaignRunner( context, campaign, scene, spawn, "npc_flee" ) ) ) ) {
				return false;
			}
			if ( !ArenaNPCScript( entities, i, callback ) ||
				 ( callback[ 0 ] && ( !CanonicalIcarusPath( callback, spawn.sourceScript ) ||
									  !LinkCampaignRunner( context, campaign, scene, spawn, "npc_spawn" ) ) ) ) {
				return false;
			}
		}
		for ( int i = 0; i < campaign.entries.Num( ); ++i ) {
			mapScriptRunner_t &owner = campaign.entries[ i ];
			if ( !( owner.worldTarget || owner.arenaRunner || owner.triggerModel || owner.worldBrush ||
					owner.changesActiveState ) ||
				 !entities.Find( owner.sourceEntity, "spawnscript" ) ) {
				continue;
			}
			char			  callback[ 512 ];
			mapScriptRunner_t spawn = { };
			spawn.sourceEntity		= owner.sourceEntity;
			if ( !RunnerText( entities, owner.sourceEntity, "spawnscript", callback, sizeof( callback ) ) ||
				 !CanonicalIcarusPath( callback, spawn.sourceScript ) ||
				 !LinkCampaignRunner( context, campaign, scene, spawn, "spawn" ) ) {
				return false;
			}
			owner.arenaSpawn = true;
		}
	}
	if ( bindings ) {
		for ( int i = 0; i < bindings->Num( ); i++ ) {
			if ( !( *bindings )[ i ].consumed ) {
				common->Warning( "jkxQ3Convert: stale installed skip %s", ( *bindings )[ i ].script.c_str( ) );
				return false;
			}
		}
	}
	return LinkWorldSpawnScript( entities, assets, work, scene, campaign, multiplayer );
}

static bool PublishSceneMedia( const idStr &path, const void *bytes, int size, uint64_t &output,
							   idList<idStr> &owned ) {
	if ( size <= 0 || uint64_t( size ) > output || fileSystem->ReadFile( path, NULL ) >= 0 ||
		 fileSystem->ReadFile( path + ".pending", NULL ) >= 0 || !PublishGeneratedFile( path, bytes, size ) ) {
		return false;
	}
	output -= uint64_t( size );
	owned.Append( path );
	return true;
}

static bool ReuseRetailImage( const assetReference_t &source, const idList<byte> &bytes, idStr &path ) {
#ifdef JKX_SETUP
	return InstalledImage( source.name, bytes, path );
#else
	return false;
#endif
}

// A verified retail image is already published by the media pack. Only
// a local write consumes the scene output budget or belongs to rollback.
static bool PublishSceneImage( const assetReference_t &source, const idList<byte> &bytes, idStr &path, uint64_t &output,
							   idList<idStr> &owned ) {
	if ( ReuseRetailImage( source, bytes, path ) ) {
		return true;
	}
	return PublishSceneMedia( path, bytes.Ptr( ), bytes.Num( ), output, owned );
}

static bool ExportTankMedia( assetSet_t &assets, const idStr &root, uint64_t &output, idList<idStr> &owned ) {
	idDict images;
	idStr  materials;
	idStr  effects;
	idStr  stageMaterials;
	if ( !BuildGasTankEffects( assets, root, images, stageMaterials, effects ) ) {
		return false;
	}
	for ( int i = 0; i < images.GetNumKeyVals( ); ++i ) {
		const idKeyValue *entry = images.GetKeyVal( i );
		assetReference_t  ref;
		idList<byte>	  bytes;
		idStr			  image = "textures/" + entry->GetKey( ) + ".jpg";
		if ( !assets.Find( entry->GetValue( ), ref ) || !assets.Read( ref, bytes ) ||
			 !PublishSceneImage( ref, bytes, image, output, owned ) ) {
			return false;
		}
		materials += entry->GetKey( ) + "\n{\ntranslucent\nnoShadows\ntwoSided\n{\nblend add\nmap " + image +
					 "\nclamp\nvertexColor\n}\n}\n";
	}
	materials += stageMaterials;
	return PublishSceneMedia( "materials/" + root + ".mtr", materials.c_str( ), materials.Length( ), output, owned ) &&
		   PublishSceneMedia( "effects/" + root + ".fx", effects.c_str( ), effects.Length( ), output, owned );
}

static bool ExportMapMine( const char *base, idList<idStr> *published );

static bool ExportRackGoods( const char *base, const char *scene, assetSet_t &assets, campaignRunners_t &campaign,
							 uint64_t memory, uint64_t &work, uint64_t &output, idList<idStr> &owned );

#include "Q3PanelTurret.inl"
#include "Q3TurretShots.inl"

static bool ExportMapEquipment( const bspView_t &bsp, const char *base, const char *stem, bool multiplayer,
								assetSet_t &assets, idList<mapVolumeCue_t> &volumeCues, campaignRunners_t &campaign,
								uint64_t held, uint64_t &work, uint64_t &output, idList<idStr> &owned );

static bool ExportReplicators( const bspView_t &bsp, const char *base, const char *scene, assetSet_t &assets,
							   campaignRunners_t &campaign, uint64_t memory, uint64_t &work, uint64_t &output,
							   idList<idStr> &owned ) {
	entityView_t entities;
	bool		 opened = false;
	for ( int n = 0; n < campaign.entries.Num( ); ++n ) {
		mapScriptRunner_t &runner = campaign.entries[ n ];
		if ( idStr::Icmp( runner.sourceModelClass, "misc_replicator_item" ) ) {
			continue;
		}
		if ( !opened ) {
			entitySettings_t limits;
			limits.limits.maximumReferences = work;
			if ( !entities.Open( bsp, limits ) ) {
				return false;
			}
			work -= entities.Diagnostic( ).references;
			opened = true;
		}
		const idStr stem = idStr( scene ) + va( "_replicator_%d_", runner.sourceEntity );
		const idStr path = outputNamespace.Assets( "models" ) + stem;
		if ( path.Length( ) + 8 >= int( sizeof( runner.replacementStem ) ) ) {
			return false;
		}
		idStr::Copynz( runner.replacementStem, path, sizeof( runner.replacementStem ) );
		for ( int slot = 1; slot <= 6; ++slot ) {
			char member[ 512 ];
			if ( !RunnerText( entities, runner.sourceEntity, slot == 1 ? "model" : va( "model%d", slot ), member,
							  sizeof( member ) ) ) {
				return false;
			}
			if ( !member[ 0 ] ) {
				break;
			}
			mapScriptRunner_t pose = { };
			if ( !ReadPlacedModel( entities, runner.sourceEntity, true, 0, pose, member ) ) {
				return false;
			}
			const placedMd3Export_t placed = { pose, assets, memory + PathMemory( owned ), work, output };
			if ( !ExportStaticMd3( base, pose.placedSource, stem + va( "%d", slot ), &owned, NULL, &placed ) ) {
				common->Warning( "jkxQ3Convert: cannot export replicator %d model %d", runner.sourceEntity, slot );
				return false;
			}
			runner.replacementMask = slot;
		}
		if ( !runner.replacementMask ) {
			common->Warning( "jkxQ3Convert: replicator %d has no first model", runner.sourceEntity );
			return false;
		}
	}
	return true;
}

static bool ExportBreakableVariants( const char *base, const char *scene, assetSet_t &assets, mapScriptRunner_t &runner,
									 uint64_t memory, uint64_t &work, uint64_t &output, idList<idStr> &owned ) {
	const bool barrel = !idStr::Icmp( runner.sourceModelClass, "object_cargo_barrel1" );
	if ( runner.cargo || !idStr::Icmp( runner.sourceModelClass, "misc_crystal_crate" ) ||
		 ( barrel && ( runner.modelFlags & 10 ) ) ) {
		return true;
	}
	const idStr stem = idStr( scene ) + va( "_prop_%d_", runner.sourceEntity );
	const idStr path = outputNamespace.Assets( "models" ) + stem;
	if ( path.Length( ) + 8 >= int( sizeof( runner.replacementStem ) ) ) {
		return false;
	}
	idStr::Copynz( runner.replacementStem, path, sizeof( runner.replacementStem ) );
	mapScriptRunner_t pose = { };
	memcpy( pose.placedScale, runner.placedScale, sizeof( pose.placedScale ) );
	if ( !outputNamespace.academy && !runner.modelFrames ) {
		memcpy( pose.placedAngles, runner.placedAngles, sizeof( pose.placedAngles ) );
	}
	for ( int i = 0; i < ( barrel ? 3 : 2 ); ++i ) {
		if ( !barrel && ( i == 1 ? !( runner.modelFlags & 32 ) : ( runner.modelFlags & 8 ) != 0 ) ) {
			continue;
		}
		idStr member = runner.placedSource;
		member.StripFileExtension( );
		if ( barrel ) {
			member = va( "models/mapobjects/cargo/barrel%d.md3", i );
		} else {
			member += i ? "_u1.md3" : "_d1.md3";
		}
		assetReference_t ref;
		if ( !assets.Find( member, ref ) ) {
			if ( barrel || i ) {
				common->Warning( "jkxQ3Convert: missing variant %s for %d", member.c_str( ), runner.sourceEntity );
			}
			continue;
		}
		const placedMd3Export_t placed = { pose, assets, memory + PathMemory( owned ), work, output };
		if ( !ExportStaticMd3( base, member, stem + va( "%d", i ), &owned, NULL, &placed ) ) {
			return false;
		}
		runner.replacementMask |= 1 << i;
	}
	return true;
}

static bool ExportSiegeRadar( assetSet_t &assets, const char *scene, uint64_t &work, uint64_t &output,
							  idStrList &owned ) {
	const idStr		  stem	  = idStr( scene ) + "_siege_radar";
	const char *const names[] = { "radar", "goalitem", "arrow_w" };
	idStr			  shaders;
	for ( const char *name : names ) {
		assetReference_t	  image;
		idList<unsigned char> bytes;
		if ( !assets.Find( idStr( "gfx/menus/radar/" ) + name + ".png", image ) ||
			 !assets.Read( image, bytes, 4u * 1024u * 1024u ) || assets.Diagnostic( ).references > work ) {
			return false;
		}
		work -= assets.Diagnostic( ).references;
		const idStr material = outputNamespace.Assets( "textures" ) + stem + "/" + name;
		const idStr texture	 = material + ".png";
		if ( !PublishSceneMedia( texture, bytes.Ptr( ), bytes.Num( ), output, owned ) ) {
			return false;
		}
		shaders += material + "\n{\nnoShadows\n{\nblend blend\nclamp\nmap " + texture + "\ncolored\n}\n}\n";
	}
	return PublishSceneMedia( outputNamespace.Assets( "materials" ) + stem + ".mtr", shaders.c_str( ),
							  shaders.Length( ), output, owned );
}

static bool ExportSiegeIcon( assetSet_t &assets, const char *scene, mapScriptRunner_t &runner, idDict &icons,
							 uint64_t &work, uint64_t &output, idStrList &owned ) {
	char path[ 512 ];
	if ( !archiveView_t::Normalize( runner.siegeIcon, path ) ) {
		return false;
	}
	idStr member = path;
	member.StripFileExtension( );
	const char *known = icons.GetString( member );
	if ( *known ) {
		idStr::Copynz( runner.siegeIcon, known, sizeof( runner.siegeIcon ) );
		return true;
	}
	// The Hoth droid names a TGA but the archive contains a JPEG. Use
	// Raven's extension search and retain the resolved image format.
	assetReference_t	  image;
	idList<unsigned char> bytes;
	const bool			  tga = assets.Find( member + ".tga", image );
	if ( ( !tga && !assets.Find( member + ".jpg", image ) ) || !assets.Read( image, bytes, 4u * 1024u * 1024u ) ||
		 assets.Diagnostic( ).references > work ) {
		common->Warning( "jkxQ3Convert: missing Siege item icon %s", path );
		return false;
	}
	work -= assets.Diagnostic( ).references;
	const idStr stem	 = va( "%s_siege_item_%d", scene, runner.sourceEntity );
	const idStr material = outputNamespace.Assets( "textures" ) + stem + "/icon";
	const idStr texture	 = material + ( tga ? ".tga" : ".jpg" );
	const idStr shader	 = material + "\n{\nnoShadows\n{\nblend blend\nclamp\nmap " + texture + "\ncolored\n}\n}\n";
	if ( !PublishSceneMedia( texture, bytes.Ptr( ), bytes.Num( ), output, owned ) ||
		 !PublishSceneMedia( outputNamespace.Assets( "materials" ) + stem + ".mtr", shader.c_str( ), shader.Length( ),
							 output, owned ) ) {
		return false;
	}
	icons.Set( member, material );
	idStr::Copynz( runner.siegeIcon, material, sizeof( runner.siegeIcon ) );
	return true;
}

// Both campaign glass_impact profiles emit four tiny shards and choose
// one of three tumble sounds. The MP poly trap never attaches this effect.
static bool ExportGlassImpact( assetSet_t &assets, const idStr &stem, idStr &materials, uint64_t &work,
							   uint64_t &output, idStrList &owned ) {
	const idStr effect = outputNamespace.Assets( "effects" ) + stem + "_impact";
	const idStr sound  = outputNamespace.Assets( "sound" ) + stem;
	idStr		graph  = "effect " + effect + "\n{\nsize 1024\nsound \"tumble\" { soundShader \"" + sound + "\" }\n";
	idStr		sounds = sound + "\n{\n";
	assetReference_t source;
	for ( int i = 1; i <= 3; ++i ) {
		idStr sample;
		if ( !assets.Find( i == 1 ? "sound/effects/glass_tumble.wav" : va( "sound/effects/glass_tumble%d.wav", i ),
						   source ) ||
			 !BindRetailSound( assets, source, sample, owned, 1024u * 1024u, &output, &work ) ) {
			return false;
		}
		sounds += sample + "\n";
	}
	sounds += "}\n";
	for ( int i = 1; i <= 2; ++i ) {
		idList<byte> bytes;
		const idStr	 shader = outputNamespace.Assets( "textures" ) + stem + va( "_chunk%d", i );
		idStr		 image	= shader + ".jpg";
		if ( !assets.Find( va( "gfx/misc/small_glass%d.jpg", i ), source ) ||
			 !assets.Read( source, bytes, 1024u * 1024u ) || assets.Diagnostic( ).references > work ||
			 !PublishSceneImage( source, bytes, image, output, owned ) ) {
			return false;
		}
		work -= assets.Diagnostic( ).references;
		materials +=
			shader + "\n{\ntranslucent\nnoShadows\ntwoSided\n{\nblend add\nvertexColor\nmap " + image + "\n}\n}\n";
		// Each shard draws a shader independently and uses one size for both axes.
		if ( i == 1 ) {
			graph += "spawner \"shards\" { count 4,4\nsprite { duration 3,3 blend add material \"" + shader + "\"\n";
		} else {
			graph += "ravenMaterial \"" + shader + "\"\n";
		}
	}
	graph += "ravenGravity -550,-500\nravenAlphaCurve 2 90 90\n"
			 "start { velocity { box 100,-110,-110,200,110,110 } size { line 1,1,3,3 } fade { point 0.2 } }\n"
			 "motion { fade { envelope linear } }\nend { fade { point 0 } }\n}\n}\n}\n";
	const idStr bank = idStr( "sound/" ) + outputNamespace.assets + "_" + stem + ".sndshd";
	return PublishSceneMedia( bank, sounds.c_str( ), sounds.Length( ), output, owned ) &&
		   PublishSceneMedia( effect + ".fx", graph.c_str( ), graph.Length( ), output, owned );
}

// CG_DoGlassQuad supplies its own UVs and fading vertex alpha. Keep the
// declaration scene-owned while sharing the verified image across both games.
static bool ExportGlassMaterial( assetSet_t &assets, const char *scene, bool arena, idStr &material, uint64_t &work,
								 uint64_t &output, idStrList &owned ) {
	const char		*source = "gfx/misc/test_crackle.tga";
	assetReference_t image;
	idList<byte>	 bytes;
	if ( !assets.Find( source, image ) || !assets.Read( image, bytes, 4u * 1024u * 1024u ) ||
		 assets.Diagnostic( ).references > work ) {
		common->Warning( "jkxQ3Convert: missing glass image %s", source );
		return false;
	}
	work -= assets.Diagnostic( ).references;
	idStr path;
	if ( !SharedSource( source, bytes, "image", path ) ) {
		path = outputNamespace.Assets( "textures" ) + source;
	}
	idFileLocal prior( fileSystem->OpenFileRead( path, false ) );
	if ( static_cast<idFile *>( prior ) != NULL ) {
		idList<byte> existing;
		existing.SetNum( bytes.Num( ) );
		if ( prior->Length( ) != bytes.Num( ) || prior->Read( existing.Ptr( ), bytes.Num( ) ) != bytes.Num( ) ||
			 memcmp( existing.Ptr( ), bytes.Ptr( ), bytes.Num( ) ) ) {
			common->Warning( "jkxQ3Convert: conflicting glass image %s", path.c_str( ) );
			return false;
		}
	} else if ( !PublishSceneMedia( path, bytes.Ptr( ), bytes.Num( ), output, owned ) ) {
		return false;
	}
	const idStr stem = idStr( scene ) + "_glass_shard";
	material		 = outputNamespace.Assets( "textures" ) + stem;
	idStr shader =
		material + "\n{\ntranslucent\nnoShadows\ntwoSided\n{\nblend blend\nvertexColor\nmap " + path + "\n}\n}\n";
	if ( !arena && !ExportGlassImpact( assets, stem, shader, work, output, owned ) ) {
		return false;
	}
	return PublishSceneMedia( outputNamespace.Assets( "materials" ) + stem + ".mtr", shader.c_str( ), shader.Length( ),
							  output, owned );
}

// AUTOANIMATE requests a frame count, even for static retail meshes.
// One frame still matters to breakable scripts, but needs no MD3 playback.
static bool InstalledStaticScenery( const char *base, const assetSet_t &assets, const mapScriptRunner_t &runner ) {
	if ( !SceneryModel( runner.placedSource ) || !InstalledCampaignEffects( assets ) ||
		 ( runner.modelFrames && ( runner.modelFrames != -1 || !runner.sourceModelClass[ 0 ] ) ) ||
		 ( outputNamespace.modelRemaps && outputNamespace.modelRemaps->Num( ) ) ||
		 ( !outputNamespace.academy &&
		   ( runner.placedAngles[ 0 ] || runner.placedAngles[ 1 ] || runner.placedAngles[ 2 ] ) ) ||
		 runner.placedScale[ 0 ] != 1 || runner.placedScale[ 1 ] != 1 || runner.placedScale[ 2 ] != 1 ) {
		return false;
	}
	const conversionContext_t &owner = *ConversionContext( ).recipe;
	char					   logical[ 512 ];
	if ( owner.sourceRoot.Cmp( base ) || !archiveView_t::Normalize( runner.placedSource, logical ) ||
		 owner.animatedScenery.GetInt( logical ) ) {
		return false;
	}
	for ( int i = 0; i < owner.items.Num( ); ++i ) {
		if ( !owner.items[ i ].member.Cmp( logical ) ) {
			return true;
		}
	}
	return false;
}

static bool ExportPlacedModels( const char *base, const char *scene, assetSet_t &assets, campaignRunners_t &campaign,
								bool arena, uint64_t externalMemory, uint64_t &work, uint64_t &output,
								idList<idStr> &owned ) {
	idStr  glassMaterial;
	bool tankMedia	  = false;
	bool checkedMines = false;
	bool mineAssets	  = false;
	idDict icons;
	bool   radar = false;
	for ( int i = 0; i < campaign.entries.Num( ); ++i ) {
		mapScriptRunner_t &runner = campaign.entries[ i ];
		if ( runner.breakableGlass ) {
			if ( ( glassMaterial.IsEmpty( ) &&
				   !ExportGlassMaterial( assets, scene, arena, glassMaterial, work, output, owned ) ) ||
				 glassMaterial.Length( ) >= int( sizeof( runner.glassMaterial ) ) ) {
				return false;
			}
			idStr::Copynz( runner.glassMaterial, glassMaterial, sizeof( runner.glassMaterial ) );
		}
		if ( runner.siegeItem && !radar ) {
			if ( !ExportSiegeRadar( assets, scene, work, output, owned ) ) {
				return false;
			}
			radar = true;
		}
		if ( runner.siegeItem && runner.siegeIcon[ 0 ] &&
			 !ExportSiegeIcon( assets, scene, runner, icons, work, output, owned ) ) {
			return false;
		}
		if ( runner.tripMine ) {
			if ( !checkedMines ) {
				mineAssets	 = ExportMapMine( base, &owned );
				checkedMines = true;
			}
			if ( !mineAssets ) {
				common->Warning( "jkxQ3Convert: cannot stage laser trap model or cues; omitted placed mine %d",
								 runner.sourceEntity );
				runner.omitHazard = true;
			}
			continue;
		}
		if ( runner.gasTank ) {
			const idStr root = idStr( outputNamespace.assets ) + "/" + scene + "_gas";
			if ( root.Length( ) + 24 >= int( sizeof( runner.gasFlame ) ) ||
				 ( !tankMedia && !ExportTankMedia( assets, root, output, owned ) ) ) {
				common->Warning( "jkxQ3Convert: could not export gas jets for %s", scene );
				return false;
			}
			tankMedia = true;
			idStr::snPrintf( runner.gasEffect, sizeof( runner.gasEffect ), "effects/%s/mini_gasjet", root.c_str( ) );
			idStr::snPrintf( runner.gasFlame, sizeof( runner.gasFlame ), "effects/%s/mini_flamejet", root.c_str( ) );
		}
		if ( runner.placedSource[ 0 ] == '\0' ) {
			continue;
		}
		if ( !runner.campaignPickup && !runner.campaignCarrier && runner.floorStation == MAP_FLOOR_STATION_NONE &&
			 runner.sourceModelClass[ 0 ] &&
			 !ExportBreakableVariants( base, scene, assets, runner, externalMemory, work, output, owned ) ) {
			return false;
		}
		for ( int j = 0; j < i; ++j ) {
			if ( work == 0 ) {
				return false;
			}
			--work;
			const mapScriptRunner_t &previous = campaign.entries[ j ];
			if ( previous.placedModel[ 0 ] != '\0' &&
				 ( ( !runner.modelFrames && !previous.modelFrames ) ||
				   ( runner.modelFrames == -1 && previous.modelFrames > 0 ) ||
				   ( runner.siegeItem && previous.siegeItem ) ) &&
				 strcmp( runner.placedSource, previous.placedSource ) == 0 &&
				 memcmp( runner.placedScale, previous.placedScale, sizeof( runner.placedScale ) ) == 0 &&
				 ( outputNamespace.academy ||
				   memcmp( runner.placedAngles, previous.placedAngles, sizeof( runner.placedAngles ) ) == 0 ) ) {
				idStr::Copynz( runner.placedModel, previous.placedModel, sizeof( runner.placedModel ) );
				memcpy( runner.placedExtents, previous.placedExtents, sizeof( runner.placedExtents ) );
				if ( runner.modelFrames == -1 ) {
					runner.modelFrames = previous.modelFrames;
				}
				break;
			}
		}
		if ( runner.placedModel[ 0 ] != '\0' ) {
			continue;
		}
		const bool staticItem = !runner.modelFrames && ItemModel( runner.placedSource ) &&
								runner.placedAngles[ 0 ] == 0 && runner.placedAngles[ 1 ] == 0 &&
								runner.placedAngles[ 2 ] == 0 && runner.placedScale[ 0 ] == 1 &&
								runner.placedScale[ 1 ] == 1 && runner.placedScale[ 2 ] == 1;
		const bool boundStatic = !arena && InstalledStaticScenery( base, assets, runner );
		if ( staticItem || boundStatic || ( outputNamespace.academy && runner.placedScenery ) ||
			 ( !arena && runner.modelFrames && runner.sourceModelClass[ 0 ] ) ) {
			const bool		  frames = runner.modelFrames && !boundStatic;
			mapScriptRunner_t pose = { };
			pose.placedScenery		 = runner.placedScenery;
			idVec3			  scale;
			for ( int axis = 0; axis < 3; ++axis ) {
				scale[ axis ]			 = runner.placedScale[ axis ];
				pose.placedScale[ axis ] = frames ? 1.0f : scale[ axis ];
			}
			const placedMd3Export_t placed = { pose, assets, externalMemory + PathMemory( owned ),
											   work, output, runner.placedExtents };
			idStr					path   = StaticModelPath( runner.placedSource, scale );
			if ( frames ) {
				path.SetFileExtension( "md3" );
			} else if ( runner.modelFrames ) {
				runner.modelFrames = 1;
			}
			if ( size_t( path.Length( ) ) >= sizeof( runner.placedModel ) ||
				 !ExportStaticMd3( base, runner.placedSource, NULL, &owned, NULL, &placed, true,
								   frames ? &runner.modelFrames : NULL, frames ? scale.x : 1.0f ) ) {
				common->Warning( "jkxQ3Convert: cannot export placed model %s at entity %d", runner.placedSource,
								 runner.sourceEntity );
				return false;
			}
			idStr::Copynz( runner.placedModel, path, sizeof( runner.placedModel ) );
			continue;
		}
		const idStr				stem   = idStr( scene ) + va( "_prop_%d", runner.sourceEntity );
		const idStr				native = outputNamespace.Assets( "models" ) + stem + ".lwo";
		const placedMd3Export_t placed = { runner, assets, externalMemory + PathMemory( owned ), work, output };
		if ( size_t( native.Length( ) ) >= sizeof( runner.placedModel ) ||
			 !ExportStaticMd3( base, runner.placedSource, stem, &owned, NULL, &placed ) ) {
			common->Warning( "jkxQ3Convert: cannot export placed model source entity %d", runner.sourceEntity );
			return false;
		}
		idStr::Copynz( runner.placedModel, native, sizeof( runner.placedModel ) );
	}
	return true;
}

#include "Q3BakedModels.inl"

struct sceneVertexLight_t {
	uint64_t sum[ 3 ];
	uint64_t count;
	float	 rgb[ 3 ];

	bool Matches( const sceneVertexLight_t &other ) const {
		return ( count == 0 ) == ( other.count == 0 ) && memcmp( rgb, other.rgb, sizeof( rgb ) ) == 0;
	}
};

static bool VerifySceneVertexAlpha( const bspView_t &bsp, const idList<int> &used, uint64_t &remainingWork,
									idList<sceneAlphaProof_t> &proof, idList<sceneVertexLight_t> &lighting ) {
	lighting.SetNum( used.Num( ) );
	proof.SetNum( used.Num( ) );
	for ( int i = 0; i < proof.Num( ); ++i ) {
		lighting[ i ] = sceneVertexLight_t( );
		proof[ i ] = SCENE_ALPHA_UNCHECKED;
	}
	const int count = bsp.RecordCount( LUMP_SURFACES );
	if ( uint64_t( count ) > remainingWork ) {
		return false;
	}
	remainingWork -= uint64_t( count );
	for ( int i = 0; i < count; ++i ) {
		bspSurface_t surface;
		if ( !bsp.ReadSurface( i, surface ) || surface.shader < 0 || surface.shader >= proof.Num( ) ) {
			return false;
		}
		if ( used[ surface.shader ] == 0 || proof[ surface.shader ] == SCENE_ALPHA_VARIABLE ||
			 surface.type == MST_FLARE || surface.vertexCount == 0 ) {
			continue;
		}
		if ( uint64_t( surface.vertexCount ) > remainingWork ) {
			return false;
		}
		remainingWork -= uint64_t( surface.vertexCount );
		if ( proof[ surface.shader ] == SCENE_ALPHA_UNCHECKED ) {
			proof[ surface.shader ] = SCENE_RGBA_WHITE;
		}
		for ( int j = 0; j < surface.vertexCount; ++j ) {
			bspVertex_t vertex;
			if ( !bsp.ReadVertex( surface.firstVertex + j, vertex ) ) {
				return false;
			}
			// The native scene writer exports vertex color slot zero.
			if ( vertex.color[ 0 ][ 3 ] != 255 ) {
				proof[ surface.shader ] = SCENE_ALPHA_VARIABLE;
				break;
			}
			if ( surface.type == MST_PLANAR || surface.type == MST_PATCH ) {
				sceneVertexLight_t &light = lighting[ surface.shader ];
				++light.count;
				for ( int channel = 0; channel < 3; ++channel ) {
					light.sum[ channel ] += vertex.color[ 0 ][ channel ];
				}
			}
			if ( vertex.color[ 0 ][ 0 ] != 255 || vertex.color[ 0 ][ 1 ] != 255 || vertex.color[ 0 ][ 2 ] != 255 ) {
				proof[ surface.shader ] = SCENE_ALPHA_OPAQUE;
			}
		}
	}
	// Brush and patch materials share one ambient tint. Average the original
	// RGB samples before native tessellation changes their relative density.
	for ( int i = 0; i < lighting.Num( ); ++i ) {
		sceneVertexLight_t &light = lighting[ i ];
		if ( light.count ) {
			for ( int channel = 0; channel < 3; ++channel ) {
				light.rgb[ channel ] = float( light.sum[ channel ] ) / float( light.count * 255 );
			}
		}
	}
	return true;
}

static bool BindWorldMirror( mapPortal_t &binding, const bspView_t &bsp, const bspModel_t &world, int shaderIndex,
							 uint64_t held, uint64_t &work ) {
	idPlane	  plane;
	bool	  hasPlane	   = false;
	const int surfaceCount = bsp.RecordCount( LUMP_SURFACES );
	for ( int i = 0; i < surfaceCount; ++i ) {
		bspSurface_t surface;
		if ( work == 0 || !bsp.ReadSurface( i, surface ) ) {
			return false;
		}
		--work;
		if ( surface.shader != shaderIndex || surface.type == MST_FLARE ||
			 ( surface.type != MST_PATCH && surface.indexCount == 0 ) ) {
			continue;
		}
		// Native render-to-texture mirrors share the subview across uses of the
		// material. Only static, coplanar world faces can share this binding.
		if ( i < world.firstSurface || i - world.firstSurface >= world.surfaceCount || surface.type != MST_PLANAR ||
			 uint64_t( surface.indexCount ) > work ) {
			return false;
		}
		work -= uint64_t( surface.indexCount );
		for ( int j = 0; j < surface.indexCount; j += 3 ) {
			idVec3 points[ 3 ];
			for ( int corner = 0; corner < 3; ++corner ) {
				int			vertexIndex;
				bspVertex_t vertex;
				if ( !bsp.ReadIndex( surface.firstIndex + j + corner, vertexIndex ) ||
					 !bsp.ReadVertex( surface.firstVertex + vertexIndex, vertex ) ) {
					return false;
				}
				points[ corner ].Set( vertex.xyz[ 0 ], vertex.xyz[ 1 ], vertex.xyz[ 2 ] );
			}
			if ( !hasPlane ) {
				hasPlane = plane.FromPoints( points[ 0 ], points[ 1 ], points[ 2 ] );
			}
			if ( !hasPlane ) {
				continue;
			}
			for ( const idVec3 &point : points ) {
				if ( idMath::Fabs( plane.Distance( point ) ) > 0.125f ) {
					return false;
				}
			}
		}
	}
	entitySettings_t settings;
	if ( !hasPlane || held >= settings.limits.memoryLimit ) {
		return false;
	}
	settings.limits.memoryLimit -= size_t( held );
	settings.limits.maximumReferences = work;
	entityView_t entities;
	if ( !entities.Open( bsp, settings ) ) {
		return false;
	}
	work -= entities.Diagnostic( ).references;
	int matched = 0;
	for ( int i = 0; i < entities.Count( ); ++i ) {
		if ( work == 0 ) {
			return false;
		}
		--work;
		const entityString_t *classname = entities.Find( i, "classname" );
		if ( classname == NULL || !entities.Equal( *classname, "misc_portal_surface" ) ) {
			continue;
		}
		float origin[ 3 ];
		bool  found;
		if ( !entities.Vector( i, "origin", origin, found ) || !found ) {
			return false;
		}
		// Raven's portal lookup compares the authored entity to the render
		// plane with this 64-unit tolerance. A target selects a remote camera.
		if ( idMath::Fabs( plane.Distance( idVec3( origin[ 0 ], origin[ 1 ], origin[ 2 ] ) ) ) <= 64.0f ) {
			const entityString_t *target = entities.Find( i, "target" );
			if ( ++matched != 1 ) {
				return false;
			}
			if ( target && target->length ) {
				binding.entity	 = i;
				binding.shader	 = shaderIndex;
				binding.distance = plane.Dist( );
				for ( int axis = 0; axis < 3; ++axis ) {
					binding.normal[ axis ] = plane.Normal( )[ axis ];
				}
			}
		}
	}
	return matched == 1;
}

static bool ExportPortalModel( const bspView_t &bsp, const char *stem, const mapPortal_t &portal,
							   const idList<const char *> &bindings, uint64_t held, uint64_t &work, uint64_t &output,
							   idList<idStr> &owned ) {
	const idStr	  path	  = outputNamespace.Assets( "models" ) + stem + va( "_portal_%d.lwo", portal.entity );
	const idStr	  pending = path + ".pending";
	lwoSettings_t settings;
	if ( held >= settings.geometry.limits.memoryLimit || fileSystem->ReadFile( path, NULL ) >= 0 ||
		 fileSystem->ReadFile( pending, NULL ) >= 0 ) {
		return false;
	}
	settings.requiredShader = portal.shader;
	settings.geometry.limits.memoryLimit -= size_t( held );
	settings.geometry.limits.maximumReferences = work;
	settings.materialNames					   = bindings.Ptr( );
	settings.materialNameCount				   = bindings.Num( );
	settings.outputLimit					   = output;
	lwoReport_t report;
	bool		written;
	{
		idFileLocal file( fileSystem->OpenFileWrite( pending ) );
		written = static_cast<idFile *>( file ) != NULL &&
				  WriteLwoModel( bsp, 0, *static_cast<idFile *>( file ), settings, report ) && file->Sync( );
	}
	if ( !written || !fileSystem->PromoteFile( pending, path ) ) {
		fileSystem->RemoveFileChecked( pending );
		return false;
	}
	owned.Append( path );
	work -= report.references;
	output -= report.bytesWritten;
	return true;
}

// CNavigator::Load validates the NPC graph against the selected BSP, including
// archive overrides. The independent bot route below never supplies NPC nodes.
static bool ReadArenaWaypoints( assetSet_t &assets, const bspView_t &bsp, const unsigned char *bytes, const idStr &stem,
								idFile_Memory &waypoints ) {
	assetReference_t source;
	if ( assets.Find( idStr( "maps/" ) + stem + ".nav", source ) ) {
		idList<byte> data;
		if ( !assets.Read( source, data, 64u * 1024u * 1024u ) ) {
			return false;
		}
		const unsigned checksum = MD4_BlockChecksum( bytes, bsp.FileBytes( ) );
		if ( UseArenaWaypoints( data.Ptr( ), data.Num( ), checksum ) ) {
			if ( !WriteWaypoints( data.Ptr( ), data.Num( ), checksum, waypoints ) ) {
				common->Warning( "jkxQ3Convert: malformed NPC graph %s", source.name );
				return false;
			}
			return true;
		}
		common->Warning( "jkxQ3Convert: stale NPC graph %s, using map waypoints", source.name );
	} else {
		common->Printf( "jkxQ3Convert: no NPC graph for %s, using map waypoints\n", stem.c_str( ) );
	}
	return waypoints.Write( "WRAW", 4 ) == 4;
}

static bool ReadSiegeDefinitions( assetSet_t &assets, idList<siegeClass_t> &classes, idList<siegeTeam_t> *teams ) {
	idList<assetReference_t> files;
	idList<unsigned char>	 data;
	for ( int pass = 0; pass < ( teams ? 2 : 1 ); ++pass ) {
		const bool team = pass == 1;
		files.Clear( );
		if ( !assets.List( team ? "ext_data/siege/teams" : "ext_data/siege/classes", team ? ".team" : ".scl",
						   files ) ) {
			return false;
		}
		for ( int i = 0; i < files.Num( ); ++i ) {
			if ( !assets.Read( files[ i ], data, team ? 2048 : 4096 ) ) {
				common->Warning( "jkxQ3Convert: unreadable Siege profile %s", files[ i ].name );
				return false;
			}
			data.Append( 0 );
			const char *text   = reinterpret_cast<const char *>( data.Ptr( ) );
			const int	length = data.Num( ) - 1;
			if ( team ? !ReadSiegeTeam( text, length, teams->Alloc( ) )
					  : !ReadSiegeClass( text, length, classes.Alloc( ) ) ) {
				common->Warning( "jkxQ3Convert: invalid Siege profile %s", files[ i ].name );
				return false;
			}
		}
	}
	return true;
}

static bool ReadSiegeProfiles( assetSet_t &assets, arena_t &arena ) {
	idList<siegeClass_t> classes;
	idList<siegeTeam_t>	 teams;
	if ( !ReadSiegeDefinitions( assets, classes, &teams ) || !BindSiegeClasses( arena, teams, classes ) ) {
		common->Warning( "jkxQ3Convert: missing or ambiguous Siege team or class for %s / %s",
						 arena.sides[ 0 ].theme.c_str( ), arena.sides[ 1 ].theme.c_str( ) );
		return false;
	}
	return true;
}

static bool BindObjectiveSound( campaignSoundContext_t &sounds, idStr &name, const char *fallback ) {
	if ( name.IsEmpty( ) && !fallback ) {
		return true;
	}
	const char		*sample = name.IsEmpty( ) ? fallback : name.c_str( );
	assetReference_t source;
	if ( !ResolveIcarusSound( sounds.assets, sample, source ) ) {
		// Academy names missing 40MOM clips. Outcast's prototype defaults
		// also have no corresponding sample in the PC archives.
		common->Warning( "jkxQ3Convert: missing objective announcer sound %s", sample );
		name.Clear( );
		return true;
	}
	char shader[ 128 ];
	if ( !CollectCampaignAudio( sounds, sample, ICARUS_SOUND_GLOBAL, false, shader ) ) {
		return false;
	}
	name = shader;
	return true;
}

static bool BindObjectiveSounds( assetSet_t &assets, const char *stem, arena_t &arena,
								 idList<icarusSoundEntry_t> &entries ) {
	const idStr			   prefix = idStr( stem ) + "_objective";
	campaignSoundContext_t sounds = { assets, prefix, entries };
	const char			  *won	  = arena.saga ? "sound/chars/kyle/prototype/personal.mp3" : NULL;
	const char			  *lost	  = arena.saga ? "sound/chars/kyle/prototype/isntworking.mp3" : NULL;
	for ( int i = 0; i < 2; ++i ) {
		siegeSide_t &side = arena.sides[ i ];
		if ( !side.present ) {
			continue;
		}
		if ( !BindObjectiveSound( sounds, side.roundSound[ 0 ], won ) ||
			 !BindObjectiveSound( sounds, side.roundSound[ 1 ], lost ) ) {
			return false;
		}
		for ( siegeObjective_t &objective : side.objectives ) {
			if ( objective.present && ( !BindObjectiveSound( sounds, objective.sound[ 0 ], i == 0 ? won : lost ) ||
										!BindObjectiveSound( sounds, objective.sound[ 1 ], i == 1 ? won : lost ) ) ) {
				return false;
			}
		}
	}
	return true;
}

static bool ReadMultiplayerArena( assetSet_t &assets, const bspView_t &bsp, const unsigned char *bytes,
								  const char *sourceBsp, arena_t &arena, idFile_Memory &waypoints ) {
	entityView_t entities;
	if ( !entities.Open( bsp ) ) {
		return false;
	}
	bool deathmatch = false;
	for ( int i = 1; i < entities.Count( ); i++ ) {
		const entityString_t *classname = entities.Find( i, "classname" );
		if ( classname &&
			 ( entities.Equal( *classname, "info_player_deathmatch" ) ||
			   entities.Equal( *classname, "info_player_start" ) ||
			   entities.Equal( *classname, "team_CTF_redplayer" ) ||
			   entities.Equal( *classname, "team_CTF_blueplayer" ) ||
			   ( !outputNamespace.academy && ( entities.Equal( *classname, "info_player_imperial" ) ||
											   entities.Equal( *classname, "info_player_rebel" ) ) ) ||
			   ( outputNamespace.academy &&
				 ( entities.Equal( *classname, "misc_bsp" ) || entities.Equal( *classname, "info_player_duel" ) ||
				   entities.Equal( *classname, "info_player_siegeteam1" ) ||
				   entities.Equal( *classname, "info_player_siegeteam2" ) ) ) ) ) {
			deathmatch = true;
			break;
		}
	}
	if ( !deathmatch ) {
		return true;
	}
	idStr stem;
	idStr( sourceBsp ).ExtractFileBase( stem );
	if ( outputNamespace.academy ) {
		stem = idStr( "mp/" ) + stem;
	}
	idList<assetReference_t> files;
	assetReference_t		 source;
	if ( !assets.List( "scripts", ".arena", files ) ) {
		return false;
	}
	// Outcast loads the master list first. Academy only scans .arena files.
	if ( !outputNamespace.academy && assets.Find( "scripts/arenas.txt", source ) ) {
		files.Insert( source, 0 );
	}
	idList<unsigned char> data;
	for ( int i = 0; i < files.Num( ); i++ ) {
		if ( !assets.Read( files[ i ], data, 1024 * 1024 ) ) {
			return false;
		}
		data.Append( 0 );
		if ( !ReadArena( reinterpret_cast<const char *>( data.Ptr( ) ), data.Num( ) - 1, stem, outputNamespace.academy,
						 arena ) ) {
			common->Warning( "jkxQ3Convert: invalid or ambiguous arena in %s", files[ i ].name );
			return false;
		}
	}
	if ( arena.longName.IsEmpty( ) || !arena.Playable( ) ) {
		return true;
	}
	// Only bind retail trails to the exact source scene they describe.
	if ( !assets.Find( idStr( "maps/" ) + stem + ".bsp", source ) || !assets.Read( source, data, bsp.FileBytes( ) ) ||
		 data.Num( ) != bsp.FileBytes( ) || memcmp( data.Ptr( ), bytes, data.Num( ) ) ) {
		common->Warning( "jkxQ3Convert: arena BSP differs from retail %s", stem.c_str( ) );
		return false;
	}
	char message[ 1024 ];
	if ( !RunnerText( entities, 0, "message", message, sizeof( message ) ) ) {
		common->Warning( "jkxQ3Convert: invalid loading title for %s", stem.c_str( ) );
		return false;
	}
	arena.loadingName = message;
	data.Clear( );
	if ( !outputNamespace.academy && arena.saga ) {
		if ( !assets.Find( idStr( "maps/" ) + stem + ".saga", source ) || !assets.Read( source, data, 8191 ) ) {
			common->Warning( "jkxQ3Convert: missing or oversized Saga definition %s", stem.c_str( ) );
			arena.saga = false;
			if ( !arena.Playable( ) ) {
				return false;
			}
		} else {
			data.Append( 0 );
			if ( !ReadSaga( reinterpret_cast<const char *>( data.Ptr( ) ), data.Num( ) - 1, arena ) ) {
				common->Warning( "jkxQ3Convert: invalid Saga definition %s", source.name );
				return false;
			}
		}
		data.Clear( );
	}
	if ( outputNamespace.academy && !ReadArenaWaypoints( assets, bsp, bytes, stem, waypoints ) ) {
		return false;
	}
	if ( outputNamespace.academy && arena.siege ) {
		if ( !assets.Find( idStr( "maps/" ) + stem + ".siege", source ) || !assets.Read( source, data, 65536 ) ) {
			common->Warning( "jkxQ3Convert: missing Siege definition %s", stem.c_str( ) );
			return false;
		}
		data.Append( 0 );
		if ( !ReadSiege( reinterpret_cast<const char *>( data.Ptr( ) ), data.Num( ) - 1, arena ) ) {
			common->Warning( "jkxQ3Convert: invalid Siege definition %s", source.name );
			return false;
		}
		data.Clear( );
		if ( !ReadSiegeProfiles( assets, arena ) || !ReadAcademyTargetPrint( assets, arena ) ) {
			return false;
		}
	}
	if ( assets.Find( idStr( "botroutes/" ) + stem + ".wnt", source ) ) {
		if ( !assets.Read( source, data, 524287 ) ) {
			return false;
		}
		data.Append( 0 );
		if ( !ReadBotRoute( reinterpret_cast<const char *>( data.Ptr( ) ), data.Num( ) - 1, arena ) ) {
			common->Warning( "jkxQ3Convert: malformed bot route %s", source.name );
			return false;
		}
	}
	return true;
}

#include "Q3Submaps.inl"

static bool PublishArenaDecl( const idStr &path, const idStr &text, idStrList &owned,
							  const char *rotationKeys = NULL ) {
	// During a roster refresh the mounted files can be an older generation.
	// Keep these candidates outside the declaration search paths until the
	// staging tool verifies the entire roster against the installed files.
	if ( outputNamespace.stageRoster &&
		 ( idStr::CheckExtension( path, ".sndshd" ) || path.Find( "_jk3_force.lang" ) >= 0 ||
		   ( idStr::CheckExtension( path, ".def" ) && path.Find( "_forcecfg." ) < 0 ) ) ) {
		const idStr candidate = "bot-stage/" + path;
		if ( !PublishGeneratedFile( candidate, text.c_str( ), text.Length( ) ) ) {
			return false;
		}
		owned.Append( candidate );
		return true;
	}
	{
		idFileLocal existing( fileSystem->OpenFileRead( path, false ) );
		if ( static_cast<idFile *>( existing ) != NULL ) {
			idList<char> contents;
			contents.SetNum( text.Length( ) );
			if ( existing->Length( ) == text.Length( ) &&
				 existing->Read( contents.Ptr( ), text.Length( ) ) == text.Length( ) &&
				 !memcmp( contents.Ptr( ), text.c_str( ), text.Length( ) ) ) {
				return true;
			}
			// Upgrade only an exact older generated body. Never replace
			// custom map settings, skins or voice mappings.
			idStr previous;
			if ( rotationKeys ) {
				previous = text;
				previous.Replace( rotationKeys, "" );
			} else if ( path == "def/jk3mp_players.def" || path == "def/jk3mp_models.def" ||
						path == "def/jk3mp_team_models.def" ) {
				previous = text;
				previous.Replace(
					playerChannels,
					"channel torso ( *lower_lumbar *Motion )\nchannel legs ( *origin -*lower_lumbar -*Motion )\n" );
			}
			if ( previous.IsEmpty( ) || previous.Length( ) >= text.Length( ) ||
				 existing->Length( ) != previous.Length( ) ||
				 existing->Read( contents.Ptr( ), previous.Length( ) ) != previous.Length( ) ||
				 memcmp( contents.Ptr( ), previous.c_str( ), previous.Length( ) ) ) {
				common->Warning( "jkxQ3Convert: conflicting arena declaration %s", path.c_str( ) );
				return false;
			}
		}
	}
	if ( fileSystem->ReadFile( path + ".pending", NULL ) >= 0 || !PublishGeneratedFile( path, text, text.Length( ) ) ) {
		return false;
	}
	owned.Append( path );
	return true;
}

// Outcast and Academy MP bg_itemlist. Keep the retail identity for bot goal association.
static bool ExportArenaItems( const bspView_t &bsp, const char *base, const char *stem, idStr &output,
							  idStrList &owned ) {
	static const arenaPickup_t pickups[] = {
		{ "item_medpak_instant", "models/map_objects/mp/medpac.md3", 30 },
		{ "item_shield_sm_instant", "models/map_objects/mp/psd_sm.md3", 20 },
		{ "item_shield_lrg_instant", "models/map_objects/mp/psd.md3", 20 },
		{ "item_medpac", "models/map_objects/mp/bacta.md3", 60 },
		{ "item_medpac_big", "models/items/big_bacta.md3", 60, NULL, true },
		{ "item_binoculars", "models/items/binoculars.md3", 60 },
		// Academy uses sentry and bacta models for the unfinished pickup art.
		{ "item_jetpack", "psgun", 60, NULL, true },
		{ "item_cloak", "psgun", 60, NULL, true },
		{ "item_ammodisp", "models/map_objects/mp/bacta.md3", 60, NULL, true },
		{ "item_healthdisp", "models/map_objects/mp/bacta.md3", 60, NULL, true },
		{ "item_eweb_holdable", "", 60, NULL, true },
		{ "item_force_boon", "models/map_objects/mp/force_boon.md3", 120 },
		{ "item_force_enlighten_light", "models/map_objects/mp/jedi_enlightenment.md3", 120 },
		{ "item_force_enlighten_dark", "models/map_objects/mp/dk_enlightenment.md3", 120 },
		{ "item_ysalimari", "models/map_objects/mp/ysalimari.md3", 120 },
		{ "item_seeker", "models/items/remote.md3", 60 },
		{ "item_shield", "models/map_objects/mp/shield.md3", 60 },
		{ "item_sentry_gun", "psgun", 60 },
		// Academy's old Bryar retains the original item classname.
		// Both melee pickups use the baton world model in bg_itemlist.
		{ "weapon_blaster_pistol", "academy_pistol_model", 5, NULL, true },
		{ "weapon_bryar_pistol", "bryar_world_model", 5, NULL, true },
		{ "weapon_concussion_rifle", "academy_concussion_model", 5, NULL, true },
		{ "weapon_stun_baton", "baton_world_model", 5, NULL, true },
		{ "weapon_melee", "baton_world_model", 5, NULL, true },
		{ "weapon_blaster", "e11_world_model", 5 },
		{ "weapon_disruptor", "disruptor_world_model", 5 },
		{ "weapon_demp2", "demp2_world_model", 5 },
		{ "weapon_rocket_launcher", "rocket_world_model", 5 },
		// Both MP CG_RegisterItemVisuals paths use world_model[1] for
		// these weapons. Keep their weapon identities even though they
		// share the ammo meshes and adjustRespawnTime's ammo interval.
		{ "weapon_thermal", "models/weapons2/thermal/thermal_pu.md3", 40 },
		{ "weapon_trip_mine", "models/weapons2/laser_trap/laser_trap_pu.md3", 40 },
		{ "weapon_det_pack", "models/weapons2/detpack/det_pack_pu.md3", 40 },
		{ "ammo_rockets", "models/items/rockets.md3", 40 },
		{ "ammo_thermal", "models/weapons2/thermal/thermal_pu.md3", 40 },
		{ "ammo_tripmine", "models/weapons2/laser_trap/laser_trap_pu.md3", 40 },
		{ "ammo_detpack", "models/weapons2/detpack/det_pack_pu.md3", 40 },
		{ "weapon_bowcaster", "models/jk2/bowcaster_world.md5mesh", 5 },
		{ "weapon_repeater", "models/jk2/repeater_world.md5mesh", 5 },
		{ "weapon_flechette", "models/jk2/flechette_world.md5mesh", 5 },
		ArenaEnergyCell( true ),
		ArenaEnergyCell( false ),
		{ "ammo_powercell", "models/items/power_cell.md3", 40 },
		{ "ammo_metallic_bolts", "models/items/metallic_bolts.md3", 40 },
		{ "team_CTF_redflag", "models/flags/r_flag.md3", 0, "mp_ctf_marine_flag" },
		{ "team_CTF_blueflag", "models/flags/b_flag.md3", 0, "mp_ctf_strogg_flag" } };
	entityView_t		  entities;
	if ( !entities.Open( bsp ) ) {
		return false;
	}
	idStrList converted;
	idStrList	drops;
	idStr		definitions;
	const idStr dropRoot = idStr( outputNamespace.assets ) + "_" + stem + "_toss";
	for ( int i = 1; i < entities.Count( ); i++ ) {
		const entityString_t *type = entities.Find( i, "classname" );
		if ( !type ) {
			continue;
		}
		const bool master = entities.Equal( *type, "info_jedimaster_start" );
		if ( master || entities.Equal( *type, "misc_holocron" ) ) {
			char				  gametype[ 1024 ];
			char				  notFree[ 64 ];
			char				  notTa[ 64 ];
			char				  count[ 64 ] = { };
			const entityString_t *field		  = entities.LastField( i, "count" );
			if ( !RunnerText( entities, i, "gametype", gametype, sizeof( gametype ) ) ||
				 !RunnerText( entities, i, "notfree", notFree, sizeof( notFree ) ) ||
				 !RunnerText( entities, i, "notta", notTa, sizeof( notTa ) ) ||
				 ( field && !entities.CopyString( *field, count, sizeof( count ) ) ) ) {
				return false;
			}
			arenaRelic_t relic;
			if ( !ArenaRelic( outputNamespace.academy, master, atoi( count ), atoi( notFree ), atoi( notTa ),
							  entities.Find( i, "gametype" ) ? gametype : NULL, relic ) ) {
				continue;
			}
			float origin[ 3 ] = { };
			bool  found;
			if ( !entities.Vector( i, "origin", origin, found ) ) {
				return false;
			}
			idStr model = relic.model;
			if ( !master ) {
				model = StaticModelPath( relic.model, idVec3( 1, 1, 1 ) );
				// Academy's force_push carries 40 frames. Preserve the authored
				// frames and let CG_General's equivalent choose the visible pose.
				model.SetFileExtension( "md3" );
				if ( converted.FindIndex( model ) < 0 ) {
					int frames = 0;
					if ( !ExportStaticMd3( base, relic.model, NULL, &owned, NULL, NULL, true, &frames ) ) {
						return false;
					}
					converted.Append( model );
				}
			}
			output += va( "{\n\"classname\" \"arena_relic\"\n\"name\" \"q3_relic_%d\"\n"
						  "\"q3_source_entity\" \"%d\"\n\"title\" \"%s\"\n\"arena_power\" \"%d\"\n"
						  "\"count\" \"%d\"\n\"model\" \"%s\"\n\"origin\" \"%.9g %.9g %.9g\"\n",
						  i, i, outputNamespace.assets, relic.power, atoi( count ), model.c_str( ), origin[ 0 ],
						  origin[ 1 ], origin[ 2 ] );
			if ( relic.pose ) {
				output +=
					va( "\"pose_relic\" \"%s\"\n\"mins\" \"-3 -3 -3\"\n\"maxs\" \"3 3 3\"\n\"triggersize\" \"3\"\n",
						relic.pose );
			}
			output += "}\n";
			continue;
		}
		const char *flagClass = NULL;
		if ( outputNamespace.academy && entities.Equal( *type, "gametype_item" ) ) {
			if ( !GametypeItemCTF( entities, i ) ) {
				continue;
			}
			char teamFilter[ 64 ];
			if ( !RunnerText( entities, i, "jkx_submap_team", teamFilter, sizeof( teamFilter ) ) ) {
				return false;
			}
			flagClass = GametypeItem( entities, i, teamFilter );
			if ( !flagClass ) {
				continue;
			}
		}
		for ( const arenaPickup_t &item : pickups ) {
			if ( ( item.academyOnly && !outputNamespace.academy ) ||
				 ( flagClass ? idStr::Icmp( flagClass, item.name ) != 0 : !entities.Equal( *type, item.name ) ) ) {
				continue;
			}
			float origin[ 3 ];
			bool  found;
			if ( !entities.Vector( i, "origin", origin, found ) || !found ) {
				return false;
			}
			idStr model = item.model;
			if ( model.IsEmpty( ) ) {
				// Every Academy arena exports the same E-Web rig for class deployment.
				model = idStr( outputNamespace.assets ) + "_" + stem + "_eweb_model";
			}
			if ( idStr::CheckExtension( item.model, ".md3" ) ) {
				const float frameScale = item.flag ? 0.7f : 1.0f;
				model				   = StaticModelPath( item.model, idVec3( frameScale, frameScale, frameScale ) );
				// Retail flag models may contain animated cloth. Rebind the native
				// MD3 material slots without discarding frames or tags.
				if ( item.flag ) {
					model.SetFileExtension( "md3" );
				}
				if ( converted.FindIndex( model ) < 0 ) {
					int frames = 0;
					if ( !ExportStaticMd3( base, item.model, NULL, &owned, NULL, NULL, true, item.flag ? &frames : NULL,
										   frameScale ) ) {
						return false;
					}
					converted.Append( model );
				}
			}
			if ( item.flag ) {
				output += va( "{\n\"classname\" \"%s\"\n\"name\" \"q3_flag_%d\"\n"
							  "\"q3_source_entity\" \"%d\"\n\"arena_item\" \"%s\"\n\"model\" \"%s\"\n"
							  "\"skin\" \"\"\n\"origin\" \"%.9g %.9g %.9g\"\n}\n",
							  item.flag, i, i, item.name, model.c_str( ), origin[ 0 ], origin[ 1 ], origin[ 2 ] );
				break;
			}
			float wait = 0;
			float random = 0;
			if ( !entities.Scalar( i, "wait", wait, found ) || !entities.Scalar( i, "random", random, found ) ) {
				return false;
			}
			char targetName[ 128 ];
			char target[ 128 ];
			char team[ 128 ];
			if ( !RunnerText( entities, i, "targetname", targetName, sizeof( targetName ) ) ||
				 !RunnerText( entities, i, "target", target, sizeof( target ) ) ||
				 !RunnerText( entities, i, "team", team, sizeof( team ) ) ) {
				return false;
			}
			output += va( "{\n\"classname\" \"arena_pickup\"\n\"name\" \"q3_pickup_%d\"\n"
						  "\"q3_source_entity\" \"%d\"\n\"arena_item\" \"%s\"\n\"model\" \"%s\"\n"
						  "\"origin\" \"%.9g %.9g %.9g\"\n\"respawn\" \"%g\"\n\"no_respawn\" \"%d\"\n",
						  i, i, item.name, model.c_str( ), origin[ 0 ], origin[ 1 ], origin[ 2 ],
						  wait > 0 ? wait : float( item.respawn ), wait == -1 || GiveOnlyItem( entities, targetName ) );
			// A mapped wait equal to the default still overrides adaptation.
			output += va( "\"arena_wait\" \"%.9g\"\n\"arena_random\" \"%.9g\"\n", wait, random );
			if ( !idStr::Icmpn( item.name, "item_force_", 11 ) || !idStr::Icmp( item.name, "item_ysalimari" ) ) {
				// Drops are dynamically spawned. The native definition supplies the
				// title-specific mesh to joining clients as well as the authority.
				const idStr drop = dropRoot + "_" + item.name;
				output += "\"toss_powerup\" \"" + drop + "\"\n";
				if ( drops.FindIndex( drop ) < 0 ) {
					drops.Append( drop );
					definitions +=
						va( "entityDef %s\n{\n\"inherit\" \"arena_pickup\"\n\"spawnclass\" \"idMoveableItem\"\n"
							"\"arena_item\" \"%s\"\n\"model\" \"%s\"\n\"toss_powerup\" \"%s\"\n"
							"\"dropped\" \"1\"\n\"no_respawn\" \"1\"\n\"spin\" \"0\"\n}\n",
							drop.c_str( ), item.name, model.c_str( ), drop.c_str( ) );
				}
			}
			if ( team[ 0 ] ) {
				output += va( "\"arena_team\" \"%s\"\n", team );
			}
			if ( target[ 0 ] ) {
				output += va( "\"source_target\" \"%s\"\n", target );
			}
			if ( targetName[ 0 ] ) {
				output +=
					va( "\"source_targetname\" \"%s\"\n\"start_off\" \"1\"\n\"triggerFirst\" \"1\"\n", targetName );
			}
			static const char *const keys[] = { "count", "angle", "spawnflags", "notfree", "notteam" };
			for ( const char *key : keys ) {
				float value = 0;
				if ( !entities.Scalar( i, key, value, found ) ) {
					return false;
				}
				if ( found ) {
					// F_ANGLEHACK stores yaw. Q4 reserves -1 and -2 for vertical axes.
					if ( !idStr::Cmp( key, "angle" ) && ( value == -1.0f || value == -2.0f ) ) {
						value = idMath::AngleNormalize360( value );
					}
					output += va( "\"%s\" \"%g\"\n", key, value );
				}
			}
			output += "}\n";
			break;
		}
	}
	if ( !definitions.IsEmpty( ) ) {
		const idStr path = "def/" + dropRoot + ".def";
		if ( !PublishGeneratedFile( path, definitions.c_str( ), definitions.Length( ) ) ) {
			return false;
		}
		owned.Append( path );
	}
	return true;
}

static bool PublishArenaWaypoints( const char *stem, idFile_Memory &waypoints, uint64_t &output, idStrList &owned ) {
	const idStr path = outputNamespace.Map( stem ) + ".waypoints";
	idFileLocal existing( fileSystem->OpenFileRead( path, false ) );
	if ( static_cast<idFile *>( existing ) != NULL ) {
		// Reused files must not be added to this scene's rollback list.
		if ( existing->Length( ) == waypoints.Length( ) ) {
			char buffer[ 4096 ];
			int	 offset = 0;
			while ( offset < waypoints.Length( ) ) {
				const int size = Min( int( sizeof( buffer ) ), waypoints.Length( ) - offset );
				if ( existing->Read( buffer, size ) != size ||
					 memcmp( buffer, waypoints.GetDataPtr( ) + offset, size ) ) {
					break;
				}
				offset += size;
			}
			if ( offset == waypoints.Length( ) ) {
				return true;
			}
		}
		common->Warning( "jkxQ3Convert: conflicting arena waypoints %s", path.c_str( ) );
		return false;
	}
	return PublishSceneMedia( path, waypoints.GetDataPtr( ), waypoints.Length( ), output, owned );
}

static bool ReadCampaignLoading( assetSet_t &assets, const bspView_t &bsp, idStr &decl );

static bool PublishCampaignLoading( const char *stem, const idStr &keys, idStrList &owned ) {
	const idStr	  name	   = idStr( outputNamespace.maps ) + "/" + stem;
	const idStr	  path	   = idStr( "def/" ) + outputNamespace.maps + "_" + stem + ".def";
	const idDecl *existing = declManager->FindType( DECL_MAPDEF, name, false );
	if ( existing && idStr::Icmp( existing->GetFileName( ), path ) != 0 ) {
		common->Warning( "jkxQ3Convert: mapDef %s already belongs to %s", name.c_str( ), existing->GetFileName( ) );
		return false;
	}
	const idStr decl = idStr( "mapDef " ) + name + " {\n\"jkx_campaign_message\" \"1\"\n\"jkx_campaign_title\" \"" +
					   ( outputNamespace.academy ? "jk3" : "jk2" ) + "\"\n" + keys + "}\n";
	return PublishArenaDecl( path, decl, owned );
}

static bool PublishMultiplayerArena( const arena_t &arena, const char *stem, idStrList &owned,
									 bool auditOnly = false ) {
	// Keep the comparison copy out of the declaration search path. The
	// production scene and the audit must serialize exactly the same mapDef.
	const idStr prefix = idStr( auditOnly ? "q3convert/" : "def/" ) + outputNamespace.maps + "_";
	idStr		decl   = va( "mapDef %s/%s {\n", outputNamespace.maps, stem );
	decl += arena.MapNames( );
	const idStr rotationKeys =
		va( "\"title\" \"%s\"\n\"arenaOrder\" \"%d\"\n", outputNamespace.academy ? "jk3" : "jk2", arena.arenaOrder );
	decl += rotationKeys;
	if ( arena.deathmatch ) {
		decl += "\"DM\" \"1\"\n";
	}
	if ( arena.holocron ) {
		decl += "\"Holocron\" \"1\"\n";
	}
	if ( arena.jediMaster ) {
		decl += "\"JediMaster\" \"1\"\n";
	}
	if ( arena.duel ) {
		decl += "\"Duel\" \"1\"\n";
	}
	if ( arena.ctf ) {
		decl += "\"CTF\" \"1\"\n";
	}
	if ( arena.saga ) {
		decl += "\"Saga\" \"1\"\n";
		for ( int i = 0; i < 2; ++i ) {
			decl += va( "\"siege%d_required\" \"%d\"\n\"siege%d_attackers\" \"%d\"\n", i + 1, arena.sides[ i ].required,
						i + 1, arena.sides[ i ].attackers );
		}
	}
	if ( outputNamespace.academy && arena.siege ) {
		decl += "\"Siege\" \"1\"\n";
		if ( arena.preroundState >= 0 ) {
			decl += va( "\"siege_preround_state\" \"%d\"\n", arena.preroundState );
		}
		if ( !arena.roundBeginTarget.IsEmpty( ) ) {
			decl += va( "\"siege_roundbegin_target\" \"%s\"\n", arena.roundBeginTarget.c_str( ) );
		}
		for ( const arenaNotice_t &notice : arena.notices ) {
			if ( !auditOnly && !PublishArenaDecl( notice.file, notice.text, owned ) ) {
				return false;
			}
		}
		for ( int i = 0; i < 2; ++i ) {
			const siegeSide_t &side = arena.sides[ i ];
			decl += va( "\"siege%d_theme\" \"%s\"\n\"siege%d_required\" \"%d\"\n\"siege%d_timed\" \"%d\"\n", i + 1,
						side.theme.c_str( ), i + 1, side.required, i + 1, side.timed );
			decl += va( "\"siege%d_attackers\" \"%d\"\n", i + 1, side.attackers );
			// mp.shader uses the second image for Imperial defenders and
			// Rebel attackers. The theme need not match this side's color.
			const idStr &sprite = side.friendlyShader;
			const char	*ally	= !sprite.Icmp( "sprites/imperial_attack" )	  ? "team_red"
								  : !sprite.Icmp( "sprites/imperial_defend" ) ? "mp_imp_symbol_2"
								  : !sprite.Icmp( "sprites/rebel_attack" )	  ? "mp_rebel_symbol_2"
								  : !sprite.Icmp( "sprites/rebel_defend" )	  ? "team_blue"
																			  : NULL;
			if ( ally ) {
				decl += va( "\"siege%d_friendlyShader\" \"%s/classic/%s\"\n", i + 1, outputNamespace.assets, ally );
			}
			decl += va( "\"siege%d_classCount\" \"%d\"\n", i + 1, side.classCount );
			for ( int slot = 0; slot < side.classCount; ++slot ) {
				const siegeClass_t &profile = side.classes[ slot ];
				// Siege profiles accept ranks through five. Only the ordinary
				// two-bit player levels can be represented in arena snapshots.
				if ( strpbrk( profile.forcePowers, "45" ) ) {
					common->Warning( "jkxQ3Convert: unsupported Force rank in Siege class %s", profile.name.c_str( ) );
					return false;
				}
				const idStr			key		= va( "siege%d_class%d_", i + 1, slot + 1 );
				decl += va( "\"%sname\" \"%s\"\n", key.c_str( ), profile.name.c_str( ) );
				decl += va( "\"%smodel\" \"%s\"\n", key.c_str( ), profile.forcedModel.c_str( ) );
				decl += va( "\"%sskin\" \"%s\"\n", key.c_str( ), profile.forcedSkin.c_str( ) );
				decl += va( "\"%smaxHealth\" \"%d\"\n", key.c_str( ), profile.maxHealth );
				decl += va( "\"%sstartHealth\" \"%d\"\n", key.c_str( ), profile.startHealth );
				decl += va( "\"%smaxArmor\" \"%d\"\n", key.c_str( ), profile.maxArmor );
				decl += va( "\"%sstartArmor\" \"%d\"\n", key.c_str( ), profile.startArmor );
				decl += va( "\"%splayerClass\" \"%d\"\n", key.c_str( ), profile.playerClass );
				decl += va( "\"%sspeed\" \"%.9g\"\n", key.c_str( ), profile.speed );
				decl += va( "\"%sindex\" \"%d\"\n", key.c_str( ), profile.index );
				decl += va( "\"%sweapons\" \"%d\"\n", key.c_str( ), profile.weapons );
				decl += va( "\"%sforcepowers\" \"%s\"\n", key.c_str( ), profile.forcePowers );
				decl += va( "\"%ssaber1\" \"%s\"\n", key.c_str( ), profile.saber1.c_str( ) );
				decl += va( "\"%ssaber2\" \"%s\"\n", key.c_str( ), profile.saber2.c_str( ) );
				decl += va( "\"%ssaberColor\" \"%d\"\n", key.c_str( ), profile.saberColor );
				decl += va( "\"%ssaber2Color\" \"%d\"\n", key.c_str( ), profile.saber2Color );
				decl += va( "\"%ssaberStance\" \"%d\"\n", key.c_str( ), profile.saberStance );
				decl += va( "\"%sholdables\" \"%d\"\n", key.c_str( ), profile.holdables );
				decl += va( "\"%sextraAmmo\" \"%d\"\n", key.c_str( ), int( profile.extraAmmo ) );
				decl += va( "\"%ssingleRocket\" \"%d\"\n", key.c_str( ), int( profile.singleRocket ) );
				decl += va( "\"%sheavyMelee\" \"%d\"\n", key.c_str( ), int( profile.heavyMelee ) );
				decl += va( "\"%smoreSaberDamage\" \"%d\"\n", key.c_str( ), int( profile.moreSaberDamage ) );
				decl += va( "\"%sfastForceRegen\" \"%d\"\n", key.c_str( ), int( profile.fastForceRegen ) );
				decl += va( "\"%sstatViewer\" \"%d\"\n", key.c_str( ), int( profile.statViewer ) );
			}
			if ( !side.roundTarget.IsEmpty( ) ) {
				decl += va( "\"siege%d_roundTarget\" \"%s\"\n", i + 1, side.roundTarget.c_str( ) );
			}
		}
	}
	if ( arena.saga || arena.siege ) {
		for ( int i = 0; i < 2; ++i ) {
			const siegeSide_t &side = arena.sides[ i ];
			for ( int result = 0; result < 2; ++result ) {
				if ( !side.roundMessage[ result ].IsEmpty( ) ) {
					decl += va( "\"siege%d_%s\" \"%s\"\n", i + 1, result ? "lostround" : "wonround",
								side.roundMessage[ result ].c_str( ) );
				}
				if ( !side.roundSound[ result ].IsEmpty( ) ) {
					decl += va( "\"siege%d_roundover_sound_%s\" \"%s\"\n", i + 1, result ? "welost" : "wewon",
								side.roundSound[ result ].c_str( ) );
				}
			}
			for ( int j = 0; j < 16; ++j ) {
				const siegeObjective_t &objective = side.objectives[ j ];
				if ( objective.present ) {
					decl += va( "\"siege%d_obj%d_final\" \"%d\"\n", i + 1, j + 1, objective.final );
					if ( !objective.target.IsEmpty( ) ) {
						decl += va( "\"siege%d_obj%d_target\" \"%s\"\n", i + 1, j + 1, objective.target.c_str( ) );
					}
					for ( int team = 0; team < 2; ++team ) {
						if ( !objective.message[ team ].IsEmpty( ) ) {
							decl += va( "\"siege%d_obj%d_message%d\" \"%s\"\n", i + 1, j + 1, team + 1,
										objective.message[ team ].c_str( ) );
						}
						if ( !objective.sound[ team ].IsEmpty( ) ) {
							decl += va( "\"siege%d_obj%d_sound%d\" \"%s\"\n", i + 1, j + 1, team + 1,
										objective.sound[ team ].c_str( ) );
						}
					}
				}
			}
		}
	}
	if ( arena.team || arena.saga || ( outputNamespace.academy && arena.siege ) ) {
		decl += "\"Team DM\" \"1\"\n";
	}
	decl += "}\n";
	if ( !PublishArenaDecl( prefix + stem + ".def", decl, owned, rotationKeys.c_str( ) ) ) {
		return false;
	}
	if ( auditOnly ) {
		common->Printf( "jkxQ3Convert: verified arena declaration %s%s.def\n", prefix.c_str( ), stem );
		return true;
	}
	if ( arena.pointCount > 0 ) {
		const idStr waypoint = R"DEF(entityDef bot_waypoint {
    "editor_color" "0.1 0.9 0.6"
    "editor_mins" "-6 -6 -6"
    "editor_maxs" "6 6 6"
    "editor_usage" "Outcast MP trail. Place at player origin, 24 units above ground."
    "editor_var target" "Next point on the ordered trail. Leave empty at the end."
    "editor_var target1" "Shortcut to another point. Use target2 etc for additional links."
    "editor_var flags" "65536 goal, 16384 forward only, 32768 backward only, 16 jump, 32 duck."
    "editor_float weight" "Idle goal weight. Set flag 65536 to enable."
}
)DEF";
		if ( !PublishArenaDecl( "def/jk2_bot_waypoint.def", waypoint, owned ) ) {
			return false;
		}
	}
	common->Printf( "jkxQ3Convert: multiplayer arena %s, %d editable bot waypoints\n", stem, arena.pointCount );
	return true;
}

#include "Q3LitScene.inl"

static void IcarusInfo( const char *base, const char *member ) {
	assetSet_t			  assets;
	assetReference_t	  reference;
	idList<unsigned char> bytes;
	if ( !OpenSources( base, assets ) || !assets.Find( member, reference ) ||
		 !assets.Read( reference, bytes, icarusView_t::MAX_BYTES ) ) {
		common->Warning( "jkxQ3Convert: cannot read ICARUS archive member '%s'", member );
		return;
	}
	icarusView_t script;
	if ( !script.Open( bytes.Ptr( ), bytes.Num( ) ) ) {
		common->Warning( "jkxQ3Convert: malformed ICARUS script '%s' (error %d at byte %d)", reference.name,
						 int( script.Error( ) ), script.ErrorOffset( ) );
		return;
	}
	common->Printf( "jkxQ3Convert: ICARUS '%s': %d blocks\n", reference.name, script.Count( ) );
	int					offset = icarusView_t::FIRST_INSTRUCTION;
	icarusInstruction_t instruction;
	while ( script.ReadInstruction( offset, instruction ) ) {
		const char *dependency = script.LiteralDependency( instruction );
		if ( dependency != NULL ) {
			char normalized[ 512 ];
			if ( archiveView_t::Normalize( dependency, normalized ) ) {
				common->Printf( "jkxQ3Convert: ICARUS dependency at byte %d: %s\n", offset, normalized );
			} else {
				common->Warning( "jkxQ3Convert: ICARUS dependency at byte %d is not a portable path", offset );
			}
		}
		offset = instruction.nextOffset;
	}
}

struct icarusPath_t {
	char name[ 512 ];
};

static bool EnqueueIcarus( const char *value, const char *parent, int index, idList<icarusPath_t> &scripts,
						   uint64_t &work ) {
	if ( value[ 0 ] == '\0' || idStr::Icmp( value, "none" ) == 0 || idStr::Icmp( value, "null" ) == 0 ) {
		return true;
	}
	idStr path;
	if ( !CanonicalIcarusPath( value, path ) || uint64_t( scripts.Num( ) ) + 1 > work ) {
		common->Warning( "jkxQ3Convert: ICARUS path or lookup budget exhausted in %s at %d", parent, index );
		return false;
	}
	work -= uint64_t( scripts.Num( ) ) + 1;
	common->Printf( "jkxQ3Convert: ICARUS edge %s:%d -> %s\n", parent, index, path.c_str( ) );
	for ( int i = 0; i < scripts.Num( ); ++i ) {
		if ( idStr::Cmp( scripts[ i ].name, path.c_str( ) ) == 0 ) {
			return true;
		}
	}
	if ( scripts.Num( ) == 4096 ) {
		common->Warning( "jkxQ3Convert: ICARUS graph exceeds 4096 scripts" );
		return false;
	}
	icarusPath_t record;
	idStr::Copynz( record.name, path.c_str( ), sizeof( record.name ) );
	scripts.Append( record );
	return true;
}

static bool ResolveIcarusSound( const assetSet_t &assets, const char *sample, assetReference_t &reference ) {
	char normalized[ 512 ];
	if ( !archiveView_t::Normalize( sample, normalized ) || idStr::Cmpn( normalized, "sound/", 6 ) != 0 ) {
		return false;
	}
	idStr path( normalized );
	path.StripFileExtension( );
	const idStr wave = path + ".wav";
	const idStr mp3	 = path + ".mp3";
	return assets.Find( wave, reference ) || assets.Find( mp3, reference );
}

static bool WritePcm16Header( idFile &file, unsigned int pcmBytes, int channels, int rate ) {
	return pcmBytes > 0 && file.Write( "RIFF", 4 ) == 4 && file.WriteUnsignedInt( 36 + pcmBytes ) == 4 &&
		   file.Write( "WAVEfmt ", 8 ) == 8 && file.WriteUnsignedInt( 16 ) == 4 && file.WriteUnsignedShort( 1 ) == 2 &&
		   file.WriteUnsignedShort( channels ) == 2 && file.WriteUnsignedInt( rate ) == 4 &&
		   file.WriteUnsignedInt( rate * channels * 2 ) == 4 && file.WriteUnsignedShort( channels * 2 ) == 2 &&
		   file.WriteUnsignedShort( 16 ) == 2 && file.Write( "data", 4 ) == 4 && file.WriteUnsignedInt( pcmBytes ) == 4;
}

static bool WriteDecodedMp3( const idList<unsigned char> &bytes, idFile &file, uint64_t outputLimit ) {
	bool	   found;
	const bool success = ReuseSceneAudio( bytes, file, outputLimit, true, found );
	if ( found ) {
		return success;
	}
	int		  inputBytes = bytes.Num( );
	const int id3v1Size	 = 128;
	// Short Raven cues can end before minimp3's initial frame-sync window.
	// Pass only audio bytes so the trailing ID3v1 tag cannot look like a bad frame.
	if ( inputBytes >= id3v1Size && memcmp( bytes.Ptr( ) + inputBytes - id3v1Size, "TAG", 3 ) == 0 ) {
		inputBytes -= id3v1Size;
	}
	const unsigned char blank[ 44 ] = { 0 };
	if ( outputLimit < sizeof( blank ) || file.Write( blank, sizeof( blank ) ) != sizeof( blank ) ) {
		return false;
	}
	mp3dec_t decoder;
	mp3dec_init( &decoder );
	int			 offset	  = 0;
	int			 channels = 0;
	int			 rate	  = 0;
	unsigned int pcmBytes = 0;
	while ( offset < inputBytes ) {
		mp3dec_frame_info_t frame = { };
		mp3d_sample_t		samples[ MINIMP3_MAX_SAMPLES_PER_FRAME ];
		const int frames = mp3dec_decode_frame( &decoder, bytes.Ptr( ) + offset, inputBytes - offset, samples, &frame );
		if ( frame.frame_bytes <= 0 || frame.frame_bytes > inputBytes - offset ) {
			break;
		}
		offset += frame.frame_bytes;
		if ( frames == 0 ) {
			continue;
		}
		if ( frame.channels < 1 || frame.channels > 2 || frame.hz <= 0 || frame.hz > 48000 ||
			 frames > MINIMP3_MAX_SAMPLES_PER_FRAME / frame.channels ||
			 ( channels != 0 && ( channels != frame.channels || rate != frame.hz ) ) ) {
			return false;
		}
		channels					   = frame.channels;
		rate						   = frame.hz;
		const int		   sampleCount = frames * channels;
		const unsigned int blockBytes  = sampleCount * 2;
		if ( blockBytes > 64u * 1024u * 1024u - pcmBytes ||
			 sizeof( blank ) + uint64_t( pcmBytes ) + blockBytes > outputLimit ) {
			return false;
		}
		unsigned char pcm[ 2 * MINIMP3_MAX_SAMPLES_PER_FRAME ];
		for ( int i = 0; i < sampleCount; ++i ) {
			const unsigned short sample = static_cast<unsigned short>( samples[ i ] );
			pcm[ i * 2 ]				= static_cast<unsigned char>( sample );
			pcm[ i * 2 + 1 ]			= static_cast<unsigned char>( sample >> 8 );
		}
		if ( file.Write( pcm, blockBytes ) != int( blockBytes ) ) {
			return false;
		}
		pcmBytes += blockBytes;
	}
	return file.Seek( 0, FS_SEEK_SET ) == 0 && WritePcm16Header( file, pcmBytes, channels, rate );
}

bool CampaignMovieDuration( assetSet_t &assets, const char *name, bool crawl, int &duration ) {
	assetReference_t ref;
	idList<byte>	 bytes;
	roqInfo_t		 info;
	uint64_t		 work = bspSettings_t( ).maximumReferences;
	if ( !assets.Find( va( "video/%s.roq", name ), ref ) || !assets.Read( ref, bytes, MAX_ROQ_BYTES ) ||
		 !InspectRoq( bytes, info, work ) || !info.rate || ( info.audioChunks > 0 ) == crawl ) {
		return false;
	}
	const uint64_t ms = ( uint64_t( info.frames ) * 1000 + info.rate - 1 ) / info.rate;
	if ( ms > idMath::INT_MAX ) {
		return false;
	}
	duration = int( ms );
	return true;
}

static unsigned int ReadWaveU32( const unsigned char *bytes ) {
	return unsigned( bytes[ 0 ] ) | unsigned( bytes[ 1 ] ) << 8 | unsigned( bytes[ 2 ] ) << 16 |
		   unsigned( bytes[ 3 ] ) << 24;
}

static bool WriteExpandedPcm8( const idList<unsigned char> &bytes, idFile &file, uint64_t outputLimit ) {
	const unsigned char *header	  = bytes.Ptr( );
	const unsigned char	 format[] = { 1, 0, 1, 0 };
	const unsigned char	 layout[] = { 1, 0, 8, 0 };
	if ( bytes.Num( ) < 44 || memcmp( header, "RIFF", 4 ) != 0 || memcmp( header + 8, "WAVEfmt ", 8 ) != 0 ||
		 ReadWaveU32( header + 16 ) != 16 || memcmp( header + 20, format, sizeof( format ) ) != 0 ||
		 memcmp( header + 32, layout, sizeof( layout ) ) != 0 || memcmp( header + 36, "data", 4 ) != 0 ) {
		return false;
	}
	const unsigned int rate	 = ReadWaveU32( header + 24 );
	const unsigned int count = ReadWaveU32( header + 40 );
	if ( rate == 0 || rate > 48000 || ReadWaveU32( header + 28 ) != rate ||
		 !Pcm8Extent( bytes.Num( ), ReadWaveU32( header + 4 ), count, header[ bytes.Num( ) - 1 ] ) ||
		 44u + uint64_t( count ) * 2 > outputLimit || !WritePcm16Header( file, count * 2, 1, int( rate ) ) ) {
		return false;
	}
	unsigned char pcm[ 2048 ];
	for ( unsigned int offset = 0; offset < count; ) {
		const unsigned int remaining = count - offset;
		const unsigned int block	 = remaining < sizeof( pcm ) / 2 ? remaining : sizeof( pcm ) / 2;
		for ( unsigned int i = 0; i < block; ++i ) {
			pcm[ i * 2 ]	 = 0;
			pcm[ i * 2 + 1 ] = header[ 44 + offset + i ] ^ 0x80;
		}
		if ( file.Write( pcm, block * 2 ) != int( block * 2 ) ) {
			return false;
		}
		offset += block;
	}
	return true;
}

// Both games ship unsigned PCM8 among the ordinary animation and equipment
// cues. Select by sample format, never by actor or position in a sound list.
// Keep native PCM16 files byte-identical, including their cue and loop chunks.
static bool WriteRetailWave( const idList<byte> &bytes, idFile &file, uint64_t limit ) {
	if ( bytes.Num( ) < 44 || memcmp( bytes.Ptr( ), "RIFF", 4 ) || memcmp( bytes.Ptr( ) + 8, "WAVE", 4 ) ) {
		return false;
	}
	if ( !memcmp( bytes.Ptr( ) + 12, "fmt ", 4 ) && bytes[ 34 ] == 8 ) {
		bool	   found;
		const bool success = ReuseSceneAudio( bytes, file, limit, false, found );
		if ( found ) {
			return success;
		}
		return WriteExpandedPcm8( bytes, file, limit );
	}
	return uint64_t( bytes.Num( ) ) <= limit && file.Write( bytes.Ptr( ), bytes.Num( ) ) == bytes.Num( );
}

bool BuildCampaignSound( assetSet_t &assets, const char *member, idFile_Memory &audio ) {
	assetReference_t source;
	idList<byte>	 bytes;
	const uint64_t	 limit = 16u * 1024u * 1024u;
	if ( !ResolveIcarusSound( assets, member, source ) || !assets.Read( source, bytes, limit ) ) {
		return false;
	}
	if ( idStr::CheckExtension( source.name, ".mp3" ) ) {
		return WriteDecodedMp3( bytes, audio, limit );
	}
	return bytes.Num( ) >= 44 && !memcmp( bytes.Ptr( ) + 12, "fmt ", 4 ) && ( bytes[ 34 ] == 8 || bytes[ 34 ] == 16 ) &&
		   WriteRetailWave( bytes, audio, limit );
}

static bool ExportResolvedSound( assetSet_t &assets, const assetReference_t &reference, const idStr &output,
								 uint64_t inputLimit, uint64_t *outputBudget, uint64_t *workBudget, bool refreshOwned,
								 bool compareExisting ) {
	idList<unsigned char> bytes;
	const uint64_t		  maxInput = 16u * 1024u * 1024u;
	if ( !assets.Read( reference, bytes, inputLimit < maxInput ? inputLimit : maxInput ) ) {
		common->Warning( "jkxQ3Convert: cannot read retail sound '%s'", reference.name );
		return false;
	}
	const uint64_t work = assets.Diagnostic( ).references + uint64_t( bytes.Num( ) );
	if ( workBudget != NULL ) {
		if ( work > *workBudget ) {
			return false;
		}
		*workBudget -= work;
	}
	if ( compareExisting ) {
		// A loose export may share a sample with another map. Never claim
		// another export's file for rollback, or accept a different override.
		// inputLimit bounds the archive member. The previously published PCM
		// can be larger and already accounts for its own output budget.
		idFileLocal existing( fileSystem->OpenFileRead( output ) );
		if ( !static_cast<idFile *>( existing ) || existing->Length( ) <= 0 ) {
			return false;
		}
		const uint64_t limit = uint64_t( existing->Length( ) );
		idFile_Memory  audio;
		const bool	   mp3 = idStr::CheckExtension( reference.name, ".mp3" );
		if ( !( mp3 ? WriteDecodedMp3( bytes, audio, limit ) : WriteRetailWave( bytes, audio, limit ) ) ||
			 existing->Length( ) != audio.Length( ) ) {
			return false;
		}
		byte buffer[ 8192 ];
		for ( int offset = 0; offset < audio.Length( ); ) {
			const int count = Min( int( sizeof( buffer ) ), audio.Length( ) - offset );
			if ( existing->Read( buffer, count ) != count || memcmp( buffer, audio.GetDataPtr( ) + offset, count ) ) {
				return false;
			}
			offset += count;
		}
		return true;
	}
	const idStr pending = output + ".pending";
	if ( ( !refreshOwned && fileSystem->ReadFile( output, NULL ) >= 0 ) ||
		 fileSystem->ReadFile( pending, NULL ) >= 0 ) {
		common->Warning( "jkxQ3Convert: sound output already exists: %s", output.c_str( ) );
		return false;
	}
	bool success;
	uint64_t written = 0;
	{
		idFileLocal file( fileSystem->OpenFileWrite( pending ) );
		const bool	mp3 = idStr::CheckExtension( reference.name, ".mp3" );
		const uint64_t outputLimit = outputBudget != NULL ? *outputBudget : 128u * 1024u * 1024u;
		success					   = static_cast<idFile *>( file ) != NULL &&
									 ( mp3 ? WriteDecodedMp3( bytes, *static_cast<idFile *>( file ), outputLimit )
										   : WriteRetailWave( bytes, *static_cast<idFile *>( file ), outputLimit ) ) &&
									 file->Sync( );
		if ( success ) {
			// The permanent file counts the rewritten WAV header a second time.
			written = uint64_t( file->Length( ) ) - ( mp3 ? 44 : 0 );
		}
	}
	if ( outputBudget != NULL ) {
		*outputBudget -= written;
	}
	if ( !success || !fileSystem->PromoteFile( pending, output ) ) {
		fileSystem->RemoveFileChecked( pending );
		common->Warning( "jkxQ3Convert: sound export failed for '%s'", reference.name );
		return false;
	}
	common->Printf( "jkxQ3Convert: exported sound '%s' -> %s\n", reference.name, output.c_str( ) );
	return true;
}

static bool PublishRetailSound( bool campaign, assetSet_t &assets, const assetReference_t &source, idStr &wave,
								idStrList &owned, uint64_t limit, uint64_t *outputBudget, uint64_t *workBudget ) {
	wave = RetailWavePath( source.name );
#ifdef JKX_SETUP
	bool found = false;
	if ( !InstalledSound( wave, found ) ) {
		common->Warning( "jkxQ3Convert: missing installed retail sample '%s'", wave.c_str( ) );
		return false;
	}
	if ( found ) {
		return true;
	}
#endif
	// Campaign outputs wait for the command's promotion. A prior command
	// may already have published this sample under its final name.
	const idStr destination = campaign && fileSystem->ReadFile( wave, NULL ) < 0 ? "q3campaign/" + wave : wave;
	const bool	exists		= fileSystem->ReadFile( destination, NULL ) >= 0;
	if ( !ExportResolvedSound( assets, source, destination, limit, outputBudget, workBudget, false, exists ) ) {
		common->Warning( "jkxQ3Convert: cannot bind retail sample '%s'", wave.c_str( ) );
		return false;
	}
	if ( !exists ) {
		owned.Append( destination );
		if ( campaign ) {
			common->Printf( "jkxQ3Convert: campaign output %s\n", wave.c_str( ) );
		}
	}
	return true;
}

static bool BindRetailSound( assetSet_t &assets, const assetReference_t &source, idStr &wave, idStrList &owned,
							 uint64_t limit, uint64_t *outputBudget, uint64_t *workBudget ) {
	return PublishRetailSound( false, assets, source, wave, owned, limit, outputBudget, workBudget );
}

// UI material names are stable. Only the image slot follows the winning PK3
// member. A standalone campaign still owns and writes its local image.
bool BindCampaignImage( const assetReference_t &source, const idList<byte> &bytes, idStr &path ) {
	if ( ReuseRetailImage( source, bytes, path ) ) {
		return true;
	}
	return WriteAsset( path, bytes.Ptr( ), bytes.Num( ) );
}

bool BindCampaignSound( assetSet_t &assets, const char *member, idStr &wave ) {
	assetReference_t source;
	idStrList		 owned;
	return ResolveIcarusSound( assets, member, source ) &&
		   PublishRetailSound( true, assets, source, wave, owned, 16u * 1024u * 1024u, NULL, NULL );
}

bool BindCrawlAudio( assetSet_t &assets, bool batch, idStr &wave, idStrList &owned ) {
	// Music lives outside sound/. Preserve the crawl's decoded size limit
	// while using the same title-relative member as the media pack.
	assetReference_t source;
	uint64_t		 budget = 64u * 1024u * 1024u;
	return assets.Find( "music/cinematic_1.mp3", source ) &&
		   PublishRetailSound( batch, assets, source, wave, owned, budget, &budget, NULL );
}

#include "Q3MediaOutput.inl"

static const char *const kejimObjectiveIds[] = { "KEJIM_POST_OBJ1", "KEJIM_POST_OBJ2", "KEJIM_BASE_OBJ1",
												 "KEJIM_BASE_OBJ2", "KEJIM_BASE_OBJ3", "KEJIM_POST_OBJ3",
												 "KEJIM_POST_OBJ4", "KEJIM_POST_OBJ5" };
static const int		 kejimObjectiveCount = sizeof( kejimObjectiveIds ) / sizeof( kejimObjectiveIds[ 0 ] );

static const struct {
	const char *field;
	const char *language;
} jk2ObjectiveLanguages[] = { { "TEXT_LANGUAGE1", "english" }, { "TEXT_LANGUAGE2", "french" },
							  { "TEXT_LANGUAGE3", "german" },  { "TEXT_LANGUAGE4", "british" },
							  { "TEXT_LANGUAGE7", "italian" }, { "TEXT_LANGUAGE8", "spanish" } };

static const int jk2ObjectiveLanguageCount = sizeof( jk2ObjectiveLanguages ) / sizeof( jk2ObjectiveLanguages[ 0 ] );

struct jk2ObjectiveText_t {
	int	  stringId = 0;
	idStr texts[ jk2ObjectiveLanguageCount ];
};

static bool ReadJK2ObjectiveText( assetSet_t &assets, const char *member, jk2ObjectiveText_t *objectives,
								  const char *const *ids = kejimObjectiveIds, int count = kejimObjectiveCount ) {
	assetReference_t	  reference;
	idList<unsigned char> bytes;
	if ( !assets.Find( member, reference ) || !assets.Read( reference, bytes, 1024u * 1024u ) || bytes.Num( ) == 0 ) {
		return false;
	}
	bytes.Append( 0 );
	int					version = 0;
	int					package = -1;
	int					index	= -1;
	jk2ObjectiveText_t *entry	= NULL;
	for ( int offset = 0; offset < bytes.Num( ) - 1; ) {
		const int start = offset;
		while ( offset < bytes.Num( ) - 1 && bytes[ offset ] != '\n' ) {
			++offset;
		}
		bytes[ offset ] = 0;
		idLexer lexer( LEXFL_NOSTRINGCONCAT | LEXFL_NOFATALERRORS );
		idToken key;
		if ( offset > start &&
			 !lexer.LoadMemory( reinterpret_cast<const char *>( bytes.Ptr( ) + start ), offset - start, member ) ) {
			return false;
		}
		++offset;
		if ( !lexer.IsLoaded( ) || !lexer.ReadToken( &key ) ) {
			continue;
		}
		if ( key == "VERSION" ) {
			version = lexer.ParseInt( );
		} else if ( key == "ID" ) {
			package = lexer.ParseInt( );
		} else if ( key == "INDEX" ) {
			index = lexer.ParseInt( );
			entry = NULL;
		} else if ( key == "}" ) {
			entry = NULL;
		} else if ( key == "REFERENCE" && index >= 0 ) {
			idToken id;
			if ( !lexer.ReadTokenOnLine( &id ) || package < 0 || package > 255 || index > 255 ) {
				return false;
			}
			for ( int i = 0; i < count; ++i ) {
				if ( id.Icmp( ids[ i ] ) == 0 ) {
					entry = &objectives[ i ];
					if ( entry->stringId != 0 ) {
						return false;
					}
					entry->stringId = 90000000 + package * 256 + index;
					break;
				}
			}
		} else if ( entry != NULL ) {
			for ( int i = 0; i < jk2ObjectiveLanguageCount; ++i ) {
				if ( key == jk2ObjectiveLanguages[ i ].field ) {
					idToken value;
					if ( !entry->texts[ i ].IsEmpty( ) || !lexer.ReadTokenOnLine( &value ) || value.type != TT_STRING ||
						 value.Length( ) > 4096 ) {
						return false;
					}
					entry->texts[ i ] = value;
					break;
				}
			}
		}
		if ( lexer.HadError( ) ) {
			return false;
		}
	}
	return version == 1 && package >= 0 && package <= 255;
}

static bool AppendCampaignText( idStr &decl, const char *language, const char *value ) {
	idStr	   converted;
	const bool legacy = LangDict_ConvertCodePageToUtf8( value, idStr::Length( value ), LANGCP_WESTERN, converted );
	return CampaignMessageKey( decl, language, legacy ? converted.c_str( ) : value );
}

static bool ReadCampaignPackage( assetSet_t &assets, const char *text, idStr &decl ) {
	idStr package;
	idStr reference;
	if ( !CampaignMessageReference( text, package, reference ) ) {
		return false;
	}
	// The package itself can contain underscores. Resolve it against
	// installed packages before looking up the remaining reference.
	for ( ;; ) {
		package.ToLower( );
		assetReference_t file;
		if ( outputNamespace.academy ) {
			if ( assets.Find( idStr( "strings/english/" ) + package + ".str", file ) &&
				 ReadAcademyLoading( assets, package, reference, decl ) ) {
				return true;
			}
		} else {
			const idStr		   member = idStr( "strip/" ) + package + ".sp";
			const char		  *ids[]  = { reference.c_str( ) };
			jk2ObjectiveText_t entry;
			if ( assets.Find( member, file ) && ReadJK2ObjectiveText( assets, member, &entry, ids, 1 ) &&
				 !entry.texts[ 0 ].IsEmpty( ) ) {
				if ( !AppendCampaignText( decl, "", entry.texts[ 0 ] ) ) {
					return false;
				}
				for ( int i = 0; i < jk2ObjectiveLanguageCount; ++i ) {
					if ( !entry.texts[ i ].IsEmpty( ) &&
						 !AppendCampaignText( decl, jk2ObjectiveLanguages[ i ].language, entry.texts[ i ] ) ) {
						return false;
					}
				}
				return true;
			}
		}
		decl.Clear( );
		const int split = reference.Find( '_' );
		if ( split < 0 || split + 1 >= reference.Length( ) ) {
			return false;
		}
		package += "_";
		package += reference.Left( split );
		reference = reference.Mid( split + 1, reference.Length( ) - split - 1 );
	}
}

static bool ReadCampaignLoading( assetSet_t &assets, const bspView_t &bsp, idStr &decl ) {
	entityView_t entities;
	if ( !entities.Open( bsp ) ) {
		return false;
	}
	const entityString_t *value = entities.Find( 0, "message" );
	if ( !value || !value->length ) {
		return true;
	}
	char text[ 1024 ];
	if ( !entities.CopyString( *value, text, sizeof( text ) ) ) {
		return false;
	}
	// CG_DrawInformation resolves only the leading @ form. Never show
	// an unavailable package key as a literal campaign title.
	if ( text[ 0 ] != '@' ) {
		return AppendCampaignText( decl, "", text );
	}
	if ( !ReadCampaignPackage( assets, text, decl ) ) {
		common->Warning( "jkxQ3Convert: unresolved campaign message %s", text );
		decl.Clear( );
	}
	return true;
}

static void AppendJK2ObjectiveString( idStr &table, int id, const idStr &value ) {
	table += va( "\"#str_%d\" \"", id );
	for ( int i = 0; i < value.Length( ); ++i ) {
		const char ch = value[ i ];
		switch ( ch ) {
			case '"':
				table += "\\\"";
				break;
			case '\\':
				table += "\\\\";
				break;
			case '\n':
				table += "\\n";
				break;
			case '\r':
				table += "\\r";
				break;
			case '\t':
				table += "\\t";
				break;
			default:
				table.Append( ch );
				break;
		}
	}
	table += "\"\n";
}

static bool PublishJK2ObjectiveFile( const idStr &path, const void *bytes, int length, idStrList &owned ) {
	if ( fileSystem->ReadFile( path, NULL ) >= 0 || !PublishGeneratedFile( path, bytes, length ) ) {
		common->Warning( "jkxQ3Convert: cannot publish objective asset '%s'", path.c_str( ) );
		return false;
	}
	owned.Append( path );
	return true;
}

static bool ExportJK2SceneCaptions( assetSet_t &assets, const char *sourceBsp, const char *stem,
									const idList<icarusSoundEntry_t> &sounds, idStrList &owned ) {
	idStr packageName = sourceBsp;
	packageName.BackSlashesToSlashes( );
	packageName.StripPath( );
	packageName.StripFileExtension( );
	const idStr		 member = idStr( "strip/" ) + packageName + ".sp";
	assetReference_t source;
	if ( !assets.Find( member, source ) ) {
		common->Printf( "jkxQ3Convert: no retail caption package '%s'\n", member.c_str( ) );
		return true;
	}
	idList<unsigned char> bytes;
	if ( !assets.Read( source, bytes, 1024u * 1024u ) || bytes.Num( ) == 0 ) {
		return false;
	}
	bytes.Append( 0 );
	jk2ObjectiveText_t captions[ 256 ];
	idStr			   references[ 256 ];
	int				   package = -1;
	int				   index   = -1;
	for ( int offset = 0; offset < bytes.Num( ) - 1; ) {
		const int start = offset;
		while ( offset < bytes.Num( ) - 1 && bytes[ offset ] != '\n' ) {
			++offset;
		}
		bytes[ offset ]	   = 0;
		const int	length = offset++ - start;
		const char *line   = reinterpret_cast<const char *>( bytes.Ptr( ) + start );
		if ( length == 0 ) {
			continue;
		}
		idLexer lexer( LEXFL_ONLYSTRINGS | LEXFL_NOFATALERRORS );
		idToken key;
		if ( !lexer.LoadMemory( line, length, member ) || !lexer.ReadToken( &key ) ) {
			continue;
		}
		if ( key == "ID" || key == "INDEX" ) {
			idToken value;
			if ( !lexer.ReadTokenOnLine( &value ) || !idStr::IsNumeric( value ) || value.Length( ) > 3 ||
				 atoi( value ) < 0 || atoi( value ) > 255 ) {
				return false;
			}
			if ( key == "ID" ) {
				package = atoi( value );
			} else {
				index = atoi( value );
			}
		} else if ( key == "REFERENCE" && index >= 0 ) {
			idToken reference;
			if ( !lexer.ReadTokenOnLine( &reference ) || !references[ index ].IsEmpty( ) ) {
				return false;
			}
			references[ index ] = reference;
		} else if ( index >= 0 ) {
			for ( int language = 0; language < jk2ObjectiveLanguageCount; ++language ) {
				if ( key != jk2ObjectiveLanguages[ language ].field ) {
					continue;
				}
				// StripEd includes literal quotation marks inside the outer quotes.
				const char *first = line + lexer.GetFileOffset( );
				while ( *first == ' ' || *first == '\t' ) {
					++first;
				}
				const char *last = strrchr( first, '"' );
				if ( *first != '"' || last == NULL || last <= first || last - first > 8192 ) {
					return false;
				}
				captions[ index ].texts[ language ] = idStr( first + 1, 0, int( last - first - 1 ) );
				break;
			}
		}
	}
	if ( package < 0 ) {
		return false;
	}

	idStr declarations;
	bool  used[ 256 ] = { };
	int	  count		  = 0;
	for ( int i = 0; i < sounds.Num( ); ++i ) {
		const icarusSoundEntry_t &sound = sounds[ i ];
		if ( sound.music || sound.looping ) {
			continue;
		}
		idStr reference = sound.reference.name;
		reference.StripPath( );
		reference.StripFileExtension( );
		for ( int j = 0; j < 256; ++j ) {
			if ( reference.Icmp( references[ j ] ) != 0 || captions[ j ].texts[ 0 ].IsEmpty( ) ) {
				continue;
			}
			idStr shader = sound.path;
			shader.StripFileExtension( );
			const int id = 90000000 + package * 256 + j;
			declarations += va( "lipSync %s\n{\ntext \"#str_%d\"\n}\n", shader.c_str( ), id );
			common->Printf( "jkxQ3Convert: caption %s -> %s (#str_%d)\n", reference.c_str( ), shader.c_str( ), id );
			used[ j ] = true;
			++count;
			break;
		}
	}
	if ( count > 0 ) {
		const idStr declPath = va( "lipsync/%s_captions.lipsync", stem );
		if ( !PublishJK2ObjectiveFile( declPath, declarations.c_str( ), declarations.Length( ), owned ) ) {
			return false;
		}
		for ( int language = 0; language < jk2ObjectiveLanguageCount; ++language ) {
			idStr table;
			for ( int j = 0; j < 256; ++j ) {
				if ( used[ j ] && !captions[ j ].texts[ language ].IsEmpty( ) ) {
					AppendJK2ObjectiveString( table, 90000000 + package * 256 + j, captions[ j ].texts[ language ] );
				}
			}
			if ( !table.IsEmpty( ) ) {
				table = idStr( "{\n" ) + table + "}\n";
				const idStr path =
					va( "strings/%s_%s_captions.lang", jk2ObjectiveLanguages[ language ].language, stem );
				if ( !PublishJK2ObjectiveFile( path, table.c_str( ), table.Length( ), owned ) ) {
					return false;
				}
			}
		}
	}
	common->Printf( "jkxQ3Convert: exported %d JK2 scene caption cues from '%s'\n", count, member.c_str( ) );
	return true;
}

static bool WriteJK2ObjectivePresentation( assetSet_t &assets, idStrList &owned, const idStr &prefix ) {
	// CG_PlayerLockedWeaponSpeech references Kyle's original recording IDs.
	// The Academy base archives do not include these Outcast lines.
	const char *const cues[] = { "09kyk015", "09kyk016", "16kyk007", "zoomstart", "zoomend" };
	idStr			  voices;
	for ( const char *line : cues ) {
		const char		*folder = !idStr::Icmpn( line, "zoom", 4 ) ? "interface" : "chars/kyle";
		assetReference_t source;
		idStr			 file;
		if ( !ResolveIcarusSound( assets, va( "sound/%s/%s.mp3", folder, line ), source ) ||
			 !PublishRetailSound( !prefix.IsEmpty( ), assets, source, file, owned, 16u * 1024u * 1024u, NULL, NULL ) ) {
			return false;
		}
		voices += va( "jk2/%s\n{\n%s\n}\n", line, file.c_str( ) );
	}
	if ( !PublishJK2ObjectiveFile( prefix + "sound/jk2_feedback.sndshd", voices.c_str( ), voices.Length( ), owned ) ) {
		return false;
	}
	jk2ObjectiveText_t pickup[ pickupTextCount ];
	if ( !ReadJK2ObjectiveText( assets, "strip/sp_ingame.sp", pickup, pickupTextKeys, pickupTextCount ) ) {
		return false;
	}
	const int		   total = kejimObjectiveCount + OUTCAST_FAILURE_COUNT;
	jk2ObjectiveText_t objectives[ total ];
	const char		  *ids[ total ];
	for ( int i = 0; i < total; ++i ) {
		ids[ i ] = i < kejimObjectiveCount ? kejimObjectiveIds[ i ] : CampaignFailureKey( i - kejimObjectiveCount );
	}
	if ( !ReadJK2ObjectiveText( assets, "strip/objectives.sp", objectives ) ||
		 !ReadJK2ObjectiveText( assets, "strip/sp_ingame.sp", objectives, ids, total ) ) {
		return false;
	}
	const char *const  prompts[] = { "EXIT_VIEW", "ALONGTIME" };
	jk2ObjectiveText_t prompt[ 2 ];
	if ( !ReadJK2ObjectiveText( assets, "strip/sp_ingame.sp", prompt, prompts, 2 ) ) {
		return false;
	}
	idStr definition = "entityDef jk2_presentation\n{\n";
	for ( int i = 0; i < 2; ++i ) {
		if ( prompt[ i ].texts[ 0 ].IsEmpty( ) ) {
			return false;
		}
		definition += va( "\"INGAME_%s\" \"#str_%d\"\n", prompts[ i ], 90067054 + i );
	}
	// CG_ItemPickup gets the prefix from INGAMETEXT, but the item from the SP package.
	assetReference_t   mpPackage;
	jk2ObjectiveText_t mpPickup;
	if ( assets.Find( "strip/mp_ingame.sp", mpPackage ) &&
		 ReadJK2ObjectiveText( assets, "strip/mp_ingame.sp", &mpPickup, pickupTextKeys, 1 ) &&
		 !mpPickup.texts[ 0 ].IsEmpty( ) ) {
		definition += "\"pickupMP_PICKUPLINE\" \"#str_90067099\"\n";
	}
	for ( int i = 0; i < pickupTextCount; ++i ) {
		if ( !pickup[ i ].texts[ 0 ].IsEmpty( ) ) {
			definition += va( "\"pickup_%s\" \"#str_%d\"\n", pickupTextKeys[ i ], 90067000 + i );
		}
	}
	for ( int i = 0; i < total; ++i ) {
		if ( objectives[ i ].stringId == 0 || objectives[ i ].texts[ 0 ].IsEmpty( ) ) {
			common->Warning( "jkxQ3Convert: missing retail objective text '%s'", ids[ i ] );
			return false;
		}
		definition += va( "\"%s_%s\" \"#str_%d\"\n", i >= kejimObjectiveCount ? "failure" : "objective", ids[ i ],
						  objectives[ i ].stringId );
	}
	idStr			  materials;
	const char *const colors[] = { "red", "green", "blue" };
	for ( int i = 0; i < int( sizeof( colors ) / sizeof( colors[ 0 ] ) ); ++i ) {
		const idStr			  source = va( "textures/system/securitycode_%s.jpg", colors[ i ] );
		const idStr			  image	 = va( "guis/assets/jkx/jk2/objectives/securitycode_%s", colors[ i ] );
		assetReference_t	  reference;
		idList<unsigned char> bytes;
		if ( !assets.Find( source, reference ) || !assets.Read( reference, bytes, 1024u * 1024u ) ) {
			return false;
		}
		idStr path		= image + ".jpg";
		bool  installed = false;
#ifdef JKX_SETUP
		installed = InstalledImage( reference.name, bytes, path );
#endif
		if ( !installed && !PublishJK2ObjectiveFile( prefix + path, bytes.Ptr( ), bytes.Num( ), owned ) ) {
			return false;
		}
		definition += va( "\"image_KEJIM_POST_OBJ%d\" \"%s\"\n", i + 3, image.c_str( ) );
		materials += image + "\n{\n{\nblend blend\nnopicmip\nmap " + path + "\n}\n}\n";
	}
	for ( int i = 0; i < jk2ObjectiveLanguageCount; ++i ) {
		idStr table;
		for ( int j = 0; j < 2; ++j ) {
			if ( !prompt[ j ].texts[ i ].IsEmpty( ) ) {
				AppendJK2ObjectiveString( table, 90067054 + j, prompt[ j ].texts[ i ] );
			}
		}
		if ( !mpPickup.texts[ i ].IsEmpty( ) ) {
			AppendJK2ObjectiveString( table, 90067099, mpPickup.texts[ i ] );
		}
		for ( int j = 0; j < pickupTextCount; ++j ) {
			if ( !pickup[ j ].texts[ i ].IsEmpty( ) ) {
				AppendJK2ObjectiveString( table, 90067000 + j, pickup[ j ].texts[ i ] );
			}
		}
		for ( int j = 0; j < total; ++j ) {
			if ( !objectives[ j ].texts[ i ].IsEmpty( ) ) {
				AppendJK2ObjectiveString( table, objectives[ j ].stringId, objectives[ j ].texts[ i ] );
			}
		}
		// The native language loader decodes legacy Western tables as Windows-1252.
		if ( !table.IsEmpty( ) ) {
			table			 = idStr( "{\n" ) + table + "}\n";
			const idStr path = va( "strings/%s_jkx_objectives.lang", jk2ObjectiveLanguages[ i ].language );
			if ( !PublishJK2ObjectiveFile( prefix + path, table.c_str( ), table.Length( ), owned ) ) {
				return false;
			}
		}
	}
	definition += "}\n";
	return PublishJK2ObjectiveFile( prefix + "materials/jk2_presentation.mtr", materials.c_str( ), materials.Length( ),
									owned ) &&
		   PublishJK2ObjectiveFile( prefix + "def/presentation.def", definition.c_str( ), definition.Length( ), owned );
}

static void ExportJK2ObjectivePresentation( const char *base, bool batch ) {
	const idStr prefix = batch ? "q3campaign/" : "";
	assetSet_t assets;
	idStrList  owned;
	if ( !OpenSources( base, assets ) || !WriteJK2ObjectivePresentation( assets, owned, prefix ) ) {
		for ( int i = owned.Num( ) - 1; i >= 0; --i ) {
			fileSystem->RemoveFileChecked( owned[ i ] );
		}
		common->Warning( "jkxQ3Convert: failed to export JK2 objective presentation" );
		return;
	}
	if ( batch ) {
		for ( int i = 0; i < owned.Num( ); ++i ) {
			// PublishRetailSound already reported each new batch WAV. Keep
			// it in owned for rollback without duplicating its receipt.
			if ( idStr::CheckExtension( owned[ i ], ".wav" ) ) {
				continue;
			}
			common->Printf( "jkxQ3Convert: campaign output %s\n", owned[ i ].c_str( ) + prefix.Length( ) );
		}
	}
	common->Printf( "jkxQ3Convert: exported JK2 objective presentation (%d text entries, three clearance images)\n",
					kejimObjectiveCount + OUTCAST_FAILURE_COUNT );
}

static bool ExportIcarusSoundShader( const idStr &key, const idStr &sample, idStr &output, uint64_t &outputBudget,
									 bool music, bool globalVoice, bool looping, bool arena ) {
	idStr shader = key;
	shader.StripFileExtension( );
	idStr basename = shader;
	basename.StripPath( );
	// Native sound declarations are discovered only at the top level of sound/.
	output = idStr( "sound/" ) + outputNamespace.assets + "_" + basename + ".sndshd";
	// Raven starts attenuation at 256 * 1.35 units and drops to zero after another 1 / 0.004 units.
	// The native sound curve uses the same endpoints with its own interpolation and occlusion.
	const char *parameters = arena	 ? ""
							 : music ? "\tglobal\n\tlooping\n\tnoRandomStart\n\tsoundClass 3\n"
									 : ( globalVoice ? "\tglobal\n" : "\tminDistance 345.6\n\tmaxDistance 595.6\n" );
	const char *loopParameters = looping && !music ? "\tlooping\n\tnoRandomStart\n" : "";
	const idStr decl		   = shader + "\n{\n" + parameters + loopParameters + "\t" + sample + "\n}\n";
	if ( uint64_t( decl.Length( ) ) > outputBudget || fileSystem->ReadFile( output, NULL ) >= 0 ||
		 fileSystem->ReadFile( output + ".pending", NULL ) >= 0 ||
		 !PublishGeneratedFile( output, decl.c_str( ), decl.Length( ) ) ) {
		common->Warning( "jkxQ3Convert: cannot publish ICARUS sound shader '%s'", output.c_str( ) );
		return false;
	}
	outputBudget -= uint64_t( decl.Length( ) );
	return true;
}

static bool PublishOwnedImage( const assetReference_t &source, const idList<byte> &bytes, idStr &path,
							   const idStr &prefix, idStrList &owned ) {
	if ( ReuseRetailImage( source, bytes, path ) ) {
		return true;
	}
	const idStr output = prefix + path;
	if ( !PublishGeneratedFile( output, bytes.Ptr( ), bytes.Num( ) ) ) {
		return false;
	}
	owned.Append( output );
	return true;
}

static void ExportJK2Crawl( const char *base, bool batch ) {
	const idStr				 prefix			= batch ? "q3campaign/" : "";
	static const char *const imageNames[]	= { "tc_engl", "tc_francais", "tc_deutsch", "tc_espanol", "tc_taiwanese" };
	static const char *const languages[]	= { "english", "french", "german", "spanish", "taiwanese" };
	static const char		 materialPath[] = "materials/jk2/jk2_crawl.mtr";
	static const char		 soundPath[]	= "sound/jk2_crawl.sndshd";
	static const char		 defPath[]		= "def/jk2_opening_movies.def";
	const int				 languageCount = int( sizeof( imageNames ) / sizeof( imageNames[ 0 ] ) );
	assetSet_t				 assets;
	idStr					 musicPath;
	if ( !OpenSources( base, assets ) ) {
		return;
	}
	idList<idStr> owned;
	idStr		  materials = "jkx/jk2/video/jk0101_sw\n{\n{\nvideoMap hold video/jk2/jk0101_sw.roq\ncolored\n}\n}\n"
							  "jkx/jk2/video/jk0101\n{\n{\nvideoMap video/jk2/jk0101.roq\ncolored\n}\n}\n";
	idStr		  definitions = "entityDef video_jk0101\n{\n\"video_material\" \"jkx/jk2/video/jk0101\"\n\"video_ms\" "
								"\"14534\"\n\"has_audio\" \"1\"\n}\n"
								"entityDef video_jk0101_sw\n{\n\"video_material\" \"jkx/jk2/video/jk0101_sw\"\n\"video_ms\" "
								"\"11367\"\n\"duration_ms\" \"81000\"\n"
								"\"has_audio\" \"1\"\n\"audio\" \"jk2/crawl_music\"\n\"crawl\" \"1\"\n\"crawl_start_ms\" "
								"\"9000\"\n\"crawl_fade_ms\" \"2480\"\n\"crawl_uv_per_ms\" \"0.000015\"\n";
	int duration = 0;
	if ( !CampaignMovieDuration( assets, "outcast", false, duration ) ) {
		common->Warning( "jkxQ3Convert: invalid Outcast closing movie" );
		return;
	}
	if ( !BindCrawlAudio( assets, batch, musicPath, owned ) ) {
		common->Warning( "jkxQ3Convert: missing JK2 opening crawl music" );
		return;
	}
	// PublishRetailSound already logged any newly generated campaign sample.
	const int firstArtwork = owned.Num( );
	materials += "jkx/jk2/video/outcast\n{\n{\nvideoMap video/jk2/outcast.roq\ncolored\n}\n}\n";
	bool success = true;
	for ( int i = 0; i < languageCount && success; ++i ) {
		const idStr		 member = idStr( "menu/video/" ) + imageNames[ i ] + ".tga";
		assetReference_t image;
		if ( !assets.Find( member, image ) ) {
			success = i != 0;
			continue;
		}
		idStr					path   = "textures/jk2/jk2_crawl/" + idStr( imageNames[ i ] ) + ".tga";
		const idStr				output = prefix + path;
		idList<byte>			bytes;
		idList<byte>			decoded;
		int						width;
		int						height;
		imageDecodeDiagnostic_t diagnostic;
		success = fileSystem->ReadFile( output, NULL ) < 0 && fileSystem->ReadFile( output + ".pending", NULL ) < 0 &&
				  assets.Read( image, bytes, 16u * 1024u * 1024u ) &&
				  R_DecodeTgaMemory( bytes.Ptr( ), bytes.Num( ), decoded, width, height, imageDecodeSettings_t( ),
									 diagnostic ) &&
				  PublishOwnedImage( image, bytes, path, prefix, owned );
		if ( success ) {
			char declaration[ 256 ];
			idStr::snPrintf(
				declaration, sizeof( declaration ),
				"jk2/crawl/%s\n{\nnoShadows\nnoOverlays\n{\nblend blend\nmap %s\nclamp\nvertexColor\n}\n}\n",
				languages[ i ], path.c_str( ) );
			materials += declaration;
			idStr::snPrintf( declaration, sizeof( declaration ), "\"crawl_%s\" \"jk2/crawl/%s\"\n", languages[ i ],
							 languages[ i ] );
			definitions += declaration;
			common->Printf( "jkxQ3Convert: crawl artwork %s (%dx%d)\n", languages[ i ], width, height );
		}
	}
	definitions += "}\n";
	definitions += va( "entityDef video_outcast\n{\n\"video_material\" \"jkx/jk2/video/outcast\"\n"
					   "\"video_ms\" \"%d\"\n\"has_audio\" \"1\"\n}\n",
					   duration );
	const idStr		  soundDecl = "jk2/crawl_music\n{\nglobal\n" + musicPath +
								  "\n}\njkx/jk2/video/jk0101\n{\nglobal\nvideo/jk2/jk0101.roq\n}\njkx/jk2/video/"
								  "outcast\n{\nglobal\nvideo/jk2/outcast.roq\n}\n";
	const char *const declarations[]	 = { materialPath, soundPath, defPath };
	const char *const declarationsText[] = { materials.c_str( ), soundDecl.c_str( ), definitions.c_str( ) };
	for ( int i = 0; i < 3 && success; ++i ) {
		const idStr output = prefix + declarations[ i ];
		success = fileSystem->ReadFile( output, NULL ) < 0 && fileSystem->ReadFile( output + ".pending", NULL ) < 0 &&
				  PublishGeneratedFile( output, declarationsText[ i ], int( strlen( declarationsText[ i ] ) ) );
		if ( success ) {
			owned.Append( output );
		}
	}
	if ( success ) {
		if ( batch ) {
			for ( int i = firstArtwork; i < owned.Num( ); ++i ) {
				common->Printf( "jkxQ3Convert: campaign output %s\n", owned[ i ].c_str( ) + prefix.Length( ) );
			}
		}
		common->Printf( "jkxQ3Convert: exported JK2 opening crawl artwork and music\n" );
		return;
	}
	for ( int i = 0; i < owned.Num( ); ++i ) {
		fileSystem->RemoveFileChecked( owned[ i ] );
	}
	common->Warning( "jkxQ3Convert: JK2 crawl export failed; incomplete owned outputs removed" );
}

#include "Q3IcarusCommands.inl"

static bool BindStaticMd3Materials( assetSet_t &assets, const idList<surfaceMesh_t> &meshes, const char *stem,
									uint64_t meshBytes, idList<idStr> &names, idList<const char *> &materials,
									idList<idStr> &owned, uint64_t &work, uint64_t &outputBudget,
									const char *entityModeShader, bool viewWeapon = false, bool shareMaterials = false,
									const shaderLibrary_t *batch = NULL ) {
	librarySettings_t options;
	const uint64_t bindingBytes = uint64_t( meshes.Num( ) ) * ( 2 * sizeof( idStr ) + sizeof( const char * ) + 1024 );
	if ( meshBytes + bindingBytes >= options.shaders.limits.memoryLimit ) {
		return false;
	}
	options.shaders.limits.memoryLimit -= size_t( meshBytes + bindingBytes );
	options.shaders.limits.maximumReferences = work;
	shaderLibrary_t local;
	if ( !batch ) {
		if ( !local.Open( assets, options ) || local.Diagnostic( ).references > work ) {
			common->Warning( "jkxQ3Convert: cannot index native MD3 material sources" );
			return false;
		}
		work -= local.Diagnostic( ).references;
		batch = &local;
	}
	const shaderLibrary_t	   &library = *batch;
	const shaderView_t			implicitSource;
	const idList<unsigned char> implicitBytes;
	uint64_t					imageWork = outputBudget;
	names.SetNum( meshes.Num( ) );
	materials.SetNum( meshes.Num( ) );
	idList<idStr> sourceNames;
	sourceNames.SetNum( meshes.Num( ) );
	for ( int surface = 0; surface < meshes.Num( ); ++surface ) {
		char normalized[ 512 ];
		if ( !archiveView_t::Normalize( meshes[ surface ].shader.name, normalized ) ) {
			return false;
		}
		const int				   definitionIndex = library.FindModelShader( normalized );
		const libraryDefinition_t *definition	   = library.Definition( definitionIndex );
		const libraryFile_t		  *source		   = definition != NULL ? library.File( definition->file ) : NULL;
		if ( definition != NULL && source == NULL ) {
			return false;
		}
		sourceNames[ surface ] = definition != NULL ? definition->name : normalized;
		int shared			   = 0;
		while ( shared < surface && sourceNames[ shared ] != sourceNames[ surface ] ) {
			++shared;
		}
		if ( shared < surface ) {
			materials[ surface ] = materials[ shared ];
			continue;
		}
		const idStr materialStem = idStr( stem ) + va( "_md3_%d", surface );
		if ( shareMaterials &&
			 fileSystem->ReadFile( outputNamespace.Assets( "materials" ) + materialStem + ".mtr", NULL ) > 0 ) {
			names[ surface ]	 = outputNamespace.Assets( "textures" ) + materialStem + "/material";
			materials[ surface ] = names[ surface ].c_str( );
			continue;
		}
		uint64_t	otherHeld	 = meshBytes + bindingBytes + library.MemoryBytes( );
		if ( source != NULL ) {
			otherHeld -= source->view.MemoryBytes( ) + uint64_t( source->bytes.NumAllocated( ) );
		}
		if ( !ExportMaterial( assets, source != NULL ? source->view : implicitSource,
							  source != NULL ? source->bytes : implicitBytes,
							  definition != NULL ? definition->shader : -1, otherHeld, materialStem, names[ surface ],
							  owned, work, outputBudget, imageWork, definition == NULL ? normalized : NULL, NULL, false,
							  NULL, entityModeShader != NULL && sourceNames[ surface ].Icmp( entityModeShader ) == 0,
							  false, false, viewWeapon, false, !viewWeapon ) ||
			 names[ surface ].IsEmpty( ) ) {
			common->Warning( "jkxQ3Convert: failed MD3 shader '%s' on surface %d", normalized, surface );
			return false;
		}
		materials[ surface ] = names[ surface ].c_str( );
	}
	if ( outputNamespace.modelRemaps && outputNamespace.modelRemaps->Num( ) ) {
		for ( int surface = 0; surface < materials.Num( ); ++surface ) {
			if ( !RecordModelRemaps( sourceNames[ surface ], materials[ surface ], work ) ) {
				return false;
			}
		}
	}
	return true;
}

#include "Q3ModelExport.inl"

bool staticItem_t::Export( const char *base, idList<idStr> &owned ) const {
	return ExportStaticMd3( base, member, NULL, &owned, NULL, NULL, true );
}

#include "Q3Orb.inl"

// WP_ATST_SIDE fires the same missile model as the rocket launcher.
// The Academy arsenal must not depend on Outcast's player-rocket batch.
static bool ExportAcademyWalkerRocket( const char *base, assetSet_t &assets ) {
	mapScriptRunner_t runner = { };
	for ( int i = 0; i < 3; ++i ) {
		runner.placedScale[ i ] = 1.0f;
	}
	uint64_t				work   = bspSettings_t( ).maximumReferences;
	uint64_t				output = 8u * 1024u * 1024u;
	const placedMd3Export_t placed = { runner, assets, 0, work, output };
	idList<idStr>			owned;
	if ( !ExportStaticMd3( base, "models/weapons2/merr_sonn/projectile.md3", NULL, &owned, NULL, &placed, true ) ) {
		return false;
	}
	// Only newly written files belong to this batch. Leave any matching
	// model or materials already published by a scene in their own receipt.
	for ( int i = 0; i < owned.Num( ); ++i ) {
		const idStr staged = "q3campaign/" + owned[ i ];
		if ( fileSystem->ReadFile( staged, NULL ) >= 0 || !fileSystem->PromoteFile( owned[ i ], staged ) ) {
			for ( int j = 0; j < owned.Num( ); ++j ) {
				const idStr path = j < i ? "q3campaign/" + owned[ j ] : owned[ j ];
				fileSystem->RemoveFileChecked( path );
			}
			return false;
		}
	}
	for ( int i = 0; i < owned.Num( ); ++i ) {
		common->Printf( "jkxQ3Convert: campaign output %s\n", owned[ i ].c_str( ) );
	}
	return true;
}

enum weaponView_t {
	JK2_VIEW_BRYAR,
	JK2_VIEW_E11,
	JK2_VIEW_BATON,
	JK2_VIEW_REPEATER,
	JK2_VIEW_FLECHETTE,
	JK2_VIEW_ROCKET,
	JK2_VIEW_DEMP2,
	JK2_VIEW_THERMAL,
	JK2_VIEW_BOWCASTER,
	JK2_VIEW_DISRUPTOR,
	JK2_VIEW_TRIPMINE,
	JK2_VIEW_DETPACK,
	JK3_VIEW_PISTOL,
	JK3_VIEW_CONCUSSION
};

// Outcast CG_RegisterWeapon reads barrelcount from ext_data/weapons.dat.
// CG_AddViewWeapon attaches each piece directly to its matching tag on the hand.
static bool ReadWeaponBarrelCount( assetSet_t &assets, const char *model, int maximum, int &count ) {
	const char		*path = "ext_data/weapons.dat";
	assetReference_t reference;
	idList<byte>	 definition;
	if ( !assets.Find( path, reference ) || !assets.Read( reference, definition, 256u * 1024u ) ) {
		return false;
	}
	definition.Append( 0 );
	idLexer lexer( LEXFL_ALLOWPATHNAMES | LEXFL_NOFATALERRORS );
	if ( !lexer.LoadMemory( reinterpret_cast<const char *>( definition.Ptr( ) ), definition.Num( ) - 1, path ) ) {
		return false;
	}
	idToken token;
	while ( lexer.ReadToken( &token ) ) {
		if ( token != "{" ) {
			continue;
		}
		idStr weaponModel;
		int	  barrels = 0;
		while ( lexer.ReadToken( &token ) && token != "}" ) {
			if ( token.Icmp( "weaponmodel" ) == 0 ) {
				if ( !lexer.ReadToken( &token ) ) {
					return false;
				}
				weaponModel = token;
			} else if ( token.Icmp( "barrelcount" ) == 0 ) {
				barrels = lexer.ParseInt( );
			}
		}
		if ( weaponModel.Icmp( model ) == 0 ) {
			count = barrels;
			return token == "}" && !lexer.HadError( ) && count >= 0 && count <= maximum;
		}
	}
	return false;
}

static bool ExportTaggedWeaponView( const char *base, weaponView_t profile, idList<idStr> *bundle = NULL ) {
	struct weaponViewSource_t {
		const char *stem;
		const char *model;
		const char *hand;
		int			surfaceCount;
	};

	const weaponViewSource_t sources[] = {
		{ "bryar_view", "models/weapons2/briar_pistol/briar_pistol.md3",
		  "models/weapons2/briar_pistol/briar_pistol_hand.md3", 1 },
		{ "e11_view", "models/weapons2/blaster_r/blaster.md3", "models/weapons2/blaster_r/blaster_hand.md3", 5 },
		{ "baton_view", "models/weapons2/stun_baton/baton.md3", "models/weapons2/stun_baton/baton_hand.md3", 1 },
		{ "repeater_view", "models/weapons2/heavy_repeater/heavy_repeater.md3",
		  "models/weapons2/heavy_repeater/heavy_repeater_hand.md3", 1 },
		{ "flechette_view", "models/weapons2/golan_arms/golan_arms.md3",
		  "models/weapons2/golan_arms/golan_arms_hand.md3", 3 },
		{ "rocket_view", "models/weapons2/merr_sonn/merr_sonn.md3", "models/weapons2/merr_sonn/merr_sonn_hand.md3", 2 },
		{ "demp2_view", "models/weapons2/demp2/demp2.md3", "models/weapons2/demp2/demp2_hand.md3", 7 },
		{ "thermal_view", "models/weapons2/thermal/thermal.md3", "models/weapons2/thermal/thermal_hand.md3", 2 },
		{ "bowcaster_view", "models/weapons2/bowcaster/bowcaster.md3", "models/weapons2/bowcaster/bowcaster_hand.md3",
		  2 },
		{ "disruptor_view", "models/weapons2/disruptor/disruptor.md3", "models/weapons2/disruptor/disruptor_hand.md3",
		  3 },
		{ "tripmine_view", "models/weapons2/laser_trap/laser_trap.md3",
		  "models/weapons2/laser_trap/laser_trap_hand.md3", 5 },
		{ "detpack_view", "models/weapons2/detpack/det_pack.md3", "models/weapons2/detpack/det_pack_hand.md3", 3 },
		{ "jk3_pistol_view", "models/weapons2/blaster_pistol/blaster_pistol.md3",
		  "models/weapons2/blaster_pistol/blaster_pistol_hand.md3", 2 },
		{ "jk3_concussion_view", "models/weapons2/concussion/c_rifle.md3",
		  "models/weapons2/concussion/c_rifle_hand.md3", 2 } };
	const weaponViewSource_t &source   = sources[ profile ];
	const char				 *stem	   = source.stem;
	const idStr				  meshPath = outputNamespace.Assets( "models" ) + va( "%s.md5mesh", stem );
	const idStr defPath	 = va( "def/%s.def", stem );

	struct clip_t {
		idStr		path;
		int			first;
		int			count;
	};

	// The Raven torso-to-weapon mapping uses frame 0 for ready, frames 1–6
	// for firing, 6–10 for dropping and 11–14 for raising.
	const clip_t clips[]   = { { outputNamespace.Assets( "models" ) + va( "%s_idle.md5anim", stem ), 0, 1 },
							   { outputNamespace.Assets( "models" ) + va( "%s_fire.md5anim", stem ), 1, 6 },
							   { outputNamespace.Assets( "models" ) + va( "%s_putaway.md5anim", stem ), 6, 5 },
							   { outputNamespace.Assets( "models" ) + va( "%s_raise.md5anim", stem ), 11, 4 } };
	const idStr outputs[] = { meshPath, clips[ 0 ].path, clips[ 1 ].path, clips[ 2 ].path, clips[ 3 ].path, defPath };
	for ( const idStr &output : outputs ) {
		if ( fileSystem->ReadFile( output, NULL ) >= 0 || fileSystem->ReadFile( output + ".pending", NULL ) >= 0 ) {
			common->Warning( "jkxQ3Convert: tagged weapon view asset already exists: %s", output.c_str( ) );
			return false;
		}
	}
	assetSet_t	  assets;
	bspSettings_t limits;
	if ( !OpenSources( base, assets, limits ) || assets.MemoryBytes( ) >= limits.memoryLimit ||
		 assets.Diagnostic( ).references > limits.maximumReferences ) {
		common->Warning( "jkxQ3Convert: cannot open bounded tagged weapon view source assets" );
		return false;
	}
	limits.memoryLimit -= size_t( assets.MemoryBytes( ) );
	limits.maximumReferences -= assets.Diagnostic( ).references;
	assetReference_t	  reference;
	idList<unsigned char> bytes;
	idList<surfaceMesh_t> meshes;
	idList<md3TagPose_t>  flash;
	idList<md3TagPose_t>  weapon;
	if ( !assets.Find( source.model, reference ) || !assets.Read( reference, bytes, 128u * 1024u ) ||
		 !ReadStaticMd3( bytes.Ptr( ), bytes.Num( ), limits, meshes ) || meshes.Num( ) != source.surfaceCount ||
		 !ReadMd3TagTrack( bytes.Ptr( ), bytes.Num( ), "tag_flash", false, limits, flash ) || flash.Num( ) != 1 ||
		 !assets.Find( source.hand, reference ) || !assets.Read( reference, bytes, 128u * 1024u ) ||
		 !ReadMd3TagTrack( bytes.Ptr( ), bytes.Num( ), "tag_weapon", true, limits, weapon ) || weapon.Num( ) != 15 ) {
		common->Warning( "jkxQ3Convert: invalid tagged weapon mesh, muzzle tag or 15-frame hand track" );
		return false;
	}
	static const char *const joints[] = { "tag_barrel", "tag_barrel2", "tag_barrel3" };
	constexpr int			 maxParts = sizeof( joints ) / sizeof( joints[ 0 ] );
	int						 partCount;
	if ( !ReadWeaponBarrelCount( assets, source.model, maxParts, partCount ) ) {
		common->Warning( "jkxQ3Convert: invalid or missing weapon definition for '%s'", source.model );
		return false;
	}
	idList<md3TagPose_t> partPoses[ maxParts ];
	md3WeaponPart_t		 parts[ maxParts ];
	for ( int part = 0; part < partCount; ++part ) {
		if ( !ReadMd3TagTrack( bytes.Ptr( ), bytes.Num( ), joints[ part ], true, limits, partPoses[ part ] ) ||
			 partPoses[ part ].Num( ) != weapon.Num( ) ) {
			common->Warning( "jkxQ3Convert: missing or invalid hand track '%s' in '%s'", joints[ part ], source.hand );
			return false;
		}
		parts[ part ] = { joints[ part ], partPoses[ part ].Ptr( ) };
	}
	for ( int part = 0; part < partCount; ++part ) {
		idStr model = source.model;
		model.StripFileExtension( );
		model += part == 0 ? "_barrel.md3" : va( "_barrel%d.md3", part + 1 );
		idList<surfaceMesh_t> partMesh;
		if ( !assets.Find( model, reference ) || !assets.Read( reference, bytes, 128u * 1024u ) ||
			 !ReadStaticMd3( bytes.Ptr( ), bytes.Num( ), limits, partMesh ) || partMesh.Num( ) != 1 ) {
			common->Warning( "jkxQ3Convert: invalid view weapon part '%s'", model.c_str( ) );
			return false;
		}
		meshes.Append( partMesh[ 0 ] );
	}
	uint64_t held = uint64_t( meshes.NumAllocated( ) ) * sizeof( surfaceMesh_t ) + uint64_t( bytes.NumAllocated( ) ) +
					uint64_t( flash.NumAllocated( ) + weapon.NumAllocated( ) ) * sizeof( md3TagPose_t );
	for ( int part = 0; part < partCount; ++part ) {
		held += uint64_t( partPoses[ part ].NumAllocated( ) ) * sizeof( md3TagPose_t );
	}
	for ( int i = 0; i < meshes.Num( ); ++i ) {
		const surfaceMesh_t &mesh = meshes[ i ];
		held += uint64_t( mesh.vertices.NumAllocated( ) ) * sizeof( meshVertex_t ) +
				uint64_t( mesh.indices.NumAllocated( ) ) * sizeof( int );
	}
	uint64_t			 work = limits.maximumReferences;
	// Retail view images can exceed 1 MiB individually (for example laser_trap.tga).
	// Keep aggregate image/declaration output bounded and charge it to the memory limit below.
	uint64_t			 outputBudget = 4u * 1024u * 1024u;
	idList<idStr>		 native;
	idList<const char *> materials;
	idList<idStr>		 owned;
	idFile_Memory		 generated;
	bool success = held + outputBudget <= limits.memoryLimit &&
				   BindStaticMd3Materials( assets, meshes, stem, held, native, materials, owned, work, outputBudget,
										   NULL, true ) &&
				   materials.Num( ) == meshes.Num( ) &&
				   WriteMd5TaggedWeaponMesh( generated, meshes.Ptr( ), meshes.Num( ), materials.Ptr( ), weapon[ 0 ],
											 flash[ 0 ], limits, parts, partCount ) &&
				   PublishGeneratedFile( meshPath, generated.GetDataPtr( ), generated.Length( ) );
	if ( success ) {
		owned.Append( meshPath );
	}
	for ( const clip_t &clip : clips ) {
		if ( !success ) {
			break;
		}
		generated.Clear( false );
		for ( int part = 0; part < partCount; ++part ) {
			parts[ part ].poses = partPoses[ part ].Ptr( ) + clip.first;
		}
		success = WriteMd5TaggedWeaponAnim( generated, meshes.Ptr( ), meshes.Num( ), weapon.Ptr( ) + clip.first,
											clip.count, flash[ 0 ], 20, limits, parts, partCount ) &&
				  PublishGeneratedFile( clip.path, generated.GetDataPtr( ), generated.Length( ) );
		if ( success ) {
			owned.Append( clip.path );
		}
	}
	idStr definition = va( "model %s_model\n{\nmesh %s\n", stem, meshPath.c_str( ) );
	definition += va( "anim idle %s\nanim fire %s\nanim altfire %s\nanim putaway %s\nanim raise %s\n}\n",
					  clips[ 0 ].path.c_str( ), clips[ 1 ].path.c_str( ), clips[ 1 ].path.c_str( ),
					  clips[ 2 ].path.c_str( ), clips[ 3 ].path.c_str( ) );
	if ( success && PublishGeneratedFile( defPath, definition.c_str( ), definition.Length( ) ) ) {
		if ( bundle != NULL ) {
			for ( int index = 0; index < owned.Num( ); ++index ) {
				bundle->Append( owned[ index ] );
			}
			bundle->Append( defPath );
		}
		common->Printf(
			"jkxQ3Convert: exported %s mesh, 15 retail hand poses, tag_flash and %d independently animated pieces\n",
			stem, partCount );
		return true;
	}
	for ( int index = owned.Num( ) - 1; index >= 0; --index ) {
		if ( !fileSystem->RemoveFileChecked( owned[ index ].c_str( ) ) ) {
			common->Warning( "jkxQ3Convert: cannot remove failed tagged weapon view asset '%s'",
							 owned[ index ].c_str( ) );
		}
	}
	common->Warning( "jkxQ3Convert: tagged weapon view export failed" );
	return false;
}

#include "Q3CharacterMaterials.inl"

static bool BindSkeletalMaterials( assetSet_t &assets, const glmView_t &mesh, const char *skinMember, const char *stem,
								   uint64_t held, idList<idStr> &native, idList<const char *> &materials,
								   idList<idStr> &owned, bool actorFill, const char *hiddenSurface,
								   const char *entityModeShader, bool reuseMaterials, idList<ravenSkinEntry_t> &skin ) {
	shaderLibrary_t library;
	if ( strcmp( skinMember, "-" ) != 0 && !ReadSkeletalSkin( assets, skinMember, skin ) ) {
		common->Warning( "jkxQ3Convert: invalid skeletal skin '%s'", skinMember );
		return false;
	}
	if ( !library.Open( assets ) ) {
		common->Warning( "jkxQ3Convert: invalid skeletal shader library" );
		return false;
	}
	const shaderView_t			implicitSource;
	const idList<unsigned char> implicitBytes;
	const uint64_t				budget = bspSettings_t( ).maximumReferences;
	if ( library.Diagnostic( ).references > budget ) {
		return false;
	}
	uint64_t work	   = budget - library.Diagnostic( ).references;
	uint64_t output	   = 512u * 1024u * 1024u;
	uint64_t imageWork = output;
	held += uint64_t( skin.NumAllocated( ) ) * sizeof( ravenSkinEntry_t );
	native.SetNum( mesh.SurfaceCount( ) );
	materials.SetNum( mesh.SurfaceCount( ) );
	idList<idStr> sourceNames;
	sourceNames.SetNum( mesh.SurfaceCount( ) );
	const bool walker = !outputNamespace.academy && !idStr::Icmp( stem, "legacy_atst_default" ) &&
						!idStr::Icmp( skinMember, "models/players/atst/model_default.skin" );
	for ( int i = 0; i < mesh.SurfaceCount( ); ++i ) {
		glmSurface_t surface;
		if ( !mesh.ReadSurface( i, surface ) ) {
			return false;
		}
		materials[ i ] = NULL;
		if ( hiddenSurface != NULL && idStr::Icmp( surface.name, hiddenSurface ) == 0 ) {
			continue;
		}
		const char *shader = ActorSurfaceShader( surface, skin, walker );
		if ( shader == NULL ) {
			continue;
		}
		char normalized[ 512 ];
		if ( !archiveView_t::Normalize( shader, normalized ) ) {
			return false;
		}
		int						   definitionIndex	  = library.FindModelShader( normalized );
		const libraryDefinition_t *authoredDefinition = library.Definition( definitionIndex );
		idStr					   authoredName = authoredDefinition != NULL ? authoredDefinition->name : normalized;
		if ( authoredName.Icmp( "models/map_objects/imp_mine/turret_chair" ) == 0 ||
			 authoredName.Icmp( "models/map_objects/imp_mine/turret_chair.tga" ) == 0 ) {
			authoredName	= "models/map_objects/imp_mine/turret_chair_on";
			definitionIndex = library.Find( authoredName );
			if ( definitionIndex < 0 ) {
				common->Warning( "jkxQ3Convert: missing active mounted chair shader '%s'", authoredName.c_str( ) );
				return false;
			}
		}
		if ( entityModeShader != NULL && definitionIndex < 0 && idStr::CheckExtension( normalized, ".tga" ) ) {
			idStr withoutExtension = normalized;
			withoutExtension.StripFileExtension( );
			if ( withoutExtension.Icmp( entityModeShader ) == 0 ) {
				definitionIndex = library.Find( withoutExtension );
				authoredName	= withoutExtension;
			}
		}
		const bool entityModeFrames = entityModeShader != NULL && authoredName.Icmp( entityModeShader ) == 0;
		if ( entityModeFrames && definitionIndex < 0 ) {
			common->Warning( "jkxQ3Convert: missing entity-controlled shader '%s'", authoredName.c_str( ) );
			return false;
		}
		sourceNames[ i ] = authoredName;
		// The two Marks share a texture across independently destructible surfaces.
		// Native surface masks use material identity to address them.
		int shared = ( !idStr::Icmp( stem, "mark1" ) || !idStr::Icmp( stem, "mark2" ) ) ? i : 0;
		while ( shared < i && sourceNames[ shared ].Icmp( authoredName ) != 0 ) {
			++shared;
		}
		if ( shared < i ) {
			materials[ i ] = materials[ shared ];
			continue;
		}
		const idStr				   materialStem = idStr( stem ) + "_skin_" + va( "%d", i );
		if ( reuseMaterials ) {
			if ( fileSystem->ReadFile( outputNamespace.Assets( "materials" ) + materialStem + ".mtr", NULL ) <= 0 ) {
				common->Warning( "jkxQ3Convert: missing converted skin material %s", materialStem.c_str( ) );
				return false;
			}
			native[ i ]	   = outputNamespace.Assets( "textures" ) + materialStem + "/material";
			materials[ i ] = native[ i ].c_str( );
			continue;
		}
		const libraryDefinition_t *definition	= library.Definition( definitionIndex );
		const libraryFile_t		  *source		= definition != NULL ? library.File( definition->file ) : NULL;
		const uint64_t			   extra = source == NULL ? library.MemoryBytes( )
														  : library.MemoryBytes( ) - source->view.MemoryBytes( ) -
																uint64_t( source->bytes.NumAllocated( ) );
		if ( !ExportMaterial(
				 assets, source != NULL ? source->view : implicitSource, source != NULL ? source->bytes : implicitBytes,
				 definition != NULL ? definition->shader : -1, held + extra, materialStem, native[ i ], owned, work,
				 output, imageWork, source == NULL ? normalized : NULL, NULL, actorFill, NULL, entityModeFrames ) ) {
			common->Warning( "jkxQ3Convert: failed skeletal shader '%s' on '%s'", normalized, surface.name );
			return false;
		}
		materials[ i ] = native[ i ].c_str( );
	}
	if ( outputNamespace.modelRemaps && outputNamespace.modelRemaps->Num( ) ) {
		for ( int i = 0; i < materials.Num( ); ++i ) {
			if ( !materials[ i ] ) {
				continue;
			}
			// The chair's active material is a conversion-time substitution. Both
			// the original skin and the resolved name address the visible surface.
			glmSurface_t surface;
			char		 normalized[ 512 ];
			if ( !mesh.ReadSurface( i, surface ) ) {
				return false;
			}
			const char *shader = ActorSurfaceShader( surface, skin, walker );
			if ( !shader || !archiveView_t::Normalize( shader, normalized ) ||
				 !RecordModelRemaps( sourceNames[ i ], materials[ i ], work ) ||
				 ( !SameRemapShader( normalized, sourceNames[ i ] ) &&
				   !RecordModelRemaps( normalized, materials[ i ], work ) ) ) {
				return false;
			}
		}
	}
	return true;
}

#include "Q3SkeletalExport.inl"

static bool EnsureKyleGameplayRig( const char *base ) {
	if ( fileSystem->ReadFile( "models/jk2/kyle_gameplay.md5mesh", NULL ) <= 0 ) {
		ExportSkeletal( base, "models/players/kyle/model.glm", "models/players/_humanoid/_humanoid.gla",
						"kyle_gameplay", NULL, NULL, "models/players/kyle/model_default.skin", 0.0f, false, NULL, NULL,
						NULL, NULL, 1, false, NULL, true );
	}
	return fileSystem->ReadFile( "models/jk2/kyle_gameplay.q3anims", NULL ) > 0;
}

// Explicit aliases carry frame events. Point them at the same authored frames on the gameplay hierarchy.
static bool ReadGameplayClipLibrary( const idStr &source, idDict &clips, idDict *counts = NULL, idDict *first = NULL ) {
	idLexer binding( LEXFL_NOFATALERRORS );
	idLexer library( LEXFL_NOSTRINGCONCAT | LEXFL_NOFATALERRORS );
	idToken token;
	if ( !binding.LoadFile( source ) || !binding.ReadToken( &token ) || !library.LoadFile( token ) ) {
		return false;
	}
	while ( library.ReadToken( &token ) ) {
		if ( token == "clip" ) {
			idToken clip;
			idToken path;
			if ( !library.ReadToken( &clip ) || !library.ReadToken( &path ) ) {
				return false;
			}
			clips.Set( clip, path );
			if ( counts ) {
				const int start = library.ParseInt( );
				if ( first ) {
					first->SetInt( clip, start );
				}
				counts->SetInt( clip, library.ParseInt( ) );
			}
		}
		library.SkipRestOfLine( );
	}
	return !library.HadError( ) && clips.GetNumKeyVals( ) > 0;
}

static bool ReadJK2GameplayClips( const char *stem, idDict &clips, idDict *counts = NULL ) {
	return ReadGameplayClipLibrary( va( "models/jk2/%s.q3anims", stem ), clips, counts );
}

static bool ReadKyleGameplayClips( const char *base, idDict &clips, idDict *counts = NULL ) {
	return EnsureKyleGameplayRig( base ) && ReadJK2GameplayClips( "kyle_gameplay", clips, counts );
}

static const char *const jk2FaceClips[] = { "FACE_TALK1", "FACE_TALK2", "FACE_TALK3", "FACE_TALK4", "FACE_DEAD" };

static idStr JK2FaceClipStem( const char *pose, bool anatomical ) {
	idStr stem = idStr( anatomical ? "anatomical_" : "" ) + pose;
	stem.ToLower( );
	return stem;
}

// All enabled models use the same validated retail _humanoid skeleton.
static void AppendJK2ActorChannels( idStr &definition, bool anatomical = false ) {
	bool hasFaceClips = true;
	for ( const char *pose : jk2FaceClips ) {
		const idStr animation = "models/jk2/" + JK2FaceClipStem( pose, anatomical ) + ".md5anim";
		if ( fileSystem->ReadFile( animation, NULL ) <= 0 ) {
			hasFaceClips = false;
			break;
		}
	}
	// Retail drives Motion with lower_lumbar; it is the spine compensation reference.
	if ( !hasFaceClips ) {
		definition += "channel torso ( *lower_lumbar *Motion )\nchannel legs ( *origin -*lower_lumbar -*Motion )\n";
		return;
	}
	// The native decl assigns each joint to its first channel, including descendants.
	definition +=
		"channel torso ( *lower_lumbar *Motion -*face )\nchannel legs ( *origin -*lower_lumbar -*Motion -*face )\n";
	definition += "channel head ( *face )\n";
	for ( const char *pose : jk2FaceClips ) {
		const idStr stem = JK2FaceClipStem( pose, anatomical );
		definition += va( "anim %s models/jk2/%s.md5anim\n", pose, stem.c_str( ) );
	}
}

// Keep the original standalone speech/death exports and their alias order.
// CG facial expressions use the actor's own humanoid animation set. In
// particular, the cinematic and anatomical hierarchies are not interchangeable.
static bool BindJK2ActorFaces( idStr &definition, int actorCount = 1 ) {
	idLexer declarations( LEXFL_ALLOWPATHNAMES | LEXFL_NOFATALERRORS );
	if ( !declarations.LoadMemory( definition, definition.Length( ), "Outcast facial bindings" ) ) {
		return false;
	}
	idStr	updated;
	int		cursor = 0;
	idToken type;
	idToken name;
	while ( actorCount > 0 && declarations.ReadToken( &type ) ) {
		if ( !declarations.ReadToken( &name ) || !declarations.ExpectTokenString( "{" ) ) {
			return false;
		}
		const int start = declarations.GetFileOffset( );
		if ( !declarations.SkipBracedSection( false ) ) {
			return false;
		}
		if ( type != "model" ) {
			continue;
		}
		const int end  = declarations.GetFileOffset( ) - 1;
		idStr	  body = definition.Mid( start, end - start );
		idLexer	  model( LEXFL_ALLOWPATHNAMES | LEXFL_NOFATALERRORS );
		idToken	  mesh;
		if ( !model.LoadMemory( body, body.Length( ), name ) || !model.SkipUntilString( "mesh" ) ||
			 !model.ReadToken( &mesh ) || mesh.Icmpn( "models/jk2/", 11 ) ) {
			return false;
		}
		idStr stem;
		mesh.ExtractFileBase( stem );
		idDict paths;
		if ( !ReadJK2GameplayClips( stem, paths ) ) {
			return false;
		}
		// Older officer declarations claimed the face with the torso first.
		body.Replace( "channel torso ( *lower_lumbar *Motion )\nchannel legs ( *origin -*lower_lumbar -*Motion )\n",
					  playerChannels );
		if ( body.Find( playerChannels ) < 0 ) {
			return false;
		}
		const char *const poses[] = { "FACE_TALK1", "FACE_TALK2", "FACE_TALK3", "FACE_TALK4",
									  "FACE_DEAD",	"FACE_ALERT", "FACE_FROWN", "FACE_SMILE" };
		for ( const char *pose : poses ) {
			if ( body.Find( va( "\nanim %s ", pose ) ) >= 0 ) {
				continue;
			}
			const char *path = paths.GetString( pose );
			if ( !*path || fileSystem->ReadFile( path, NULL ) <= 0 ) {
				common->Warning( "jkxQ3Convert: missing %s animation %s", stem.c_str( ), pose );
				return false;
			}
			body += va( "anim %s \"%s\"\n", pose, path );
		}
		updated.Append( definition.c_str( ) + cursor, start - cursor );
		updated += body;
		cursor = end;
		--actorCount;
	}
	if ( actorCount || declarations.HadError( ) ) {
		return false;
	}
	updated += definition.c_str( ) + cursor;
	definition = updated;
	return true;
}

static void ExportJK2FacePoses( const char *base, bool anatomical = false ) {
	const char *const mesh	   = "models/players/kyle/model.glm";
	const char *const skeleton = "models/players/_humanoid/_humanoid.gla";
	idList<idStr>	  owned;
	for ( const char *pose : jk2FaceClips ) {
		const idStr stem   = JK2FaceClipStem( pose, anatomical );
		const int	before = owned.Num( );
		ExportSkeletal( base, mesh, skeleton, stem, NULL, pose, NULL, 0.0f, false, &owned, NULL, NULL, NULL, 1, false,
						NULL, anatomical );
		if ( owned.Num( ) != before + 1 ) {
			for ( int index = owned.Num( ) - 1; index >= 0; --index ) {
				fileSystem->RemoveFileChecked( owned[ index ] );
			}
			common->Warning( "jkxQ3Convert: facial pose export failed for '%s'", pose );
			return;
		}
	}
	common->Printf( "jkxQ3Convert: exported the five authored JK2 facial poses\n" );
}

static void ExportJK2BridgeActors( const char *base ) {
	static const char *const janClips[]	  = { "CONSOLE1",		  "CONSOLE2_PARTIAL",
											  "HEADNOD",		  "HEADTILTLSTART",
											  "HEADTILTLSTOP",	  "SIT",
											  "TALKL1",			  "TALKL1MIDTOSTART",
											  "TALKL1MIDTOSTOP",  "TALKL1START",
											  "TALKL1STARTTOMID", "TALKL1STOP",
											  "TALKL1STOPTOMID",  NULL };
	static const char *const kyleClips[]  = { "CONSOLE1",	 "HEADSHAKE",		 "HEADTILTRSTART",	 "HEADTILTRSTOP",
											  "SIT",		 "TALKR1",			 "TALKR1MIDTOSTART", "TALKR1MIDTOSTOP",
											  "TALKR1START", "TALKR1STARTTOMID", "TALKR1STOP",		 "TALKR1STOPTOMID",
											  NULL };
	static const char *const actorNames[] = { "jan", "kyle" };
	static const char *const *const actorClips[] = { janClips, kyleClips };
	const char					   *skeleton	 = "models/players/_humanoid/_humanoid.gla";
	const idStr						output		 = "def/cinematic_actors.def";
	if ( fileSystem->ReadFile( output, NULL ) >= 0 || fileSystem->ReadFile( output + ".pending", NULL ) >= 0 ) {
		common->Warning( "jkxQ3Convert: JK2 bridge actor bundle already exists" );
		return;
	}

	idList<idStr> owned;
	idStr		  definitions;
	bool		  success = true;
	for ( int actor = 0; actor < 2 && success; ++actor ) {
		const idStr stem	   = idStr( "cinematic_" ) + actorNames[ actor ];
		const idStr modelPath  = idStr( "models/players/" ) + actorNames[ actor ];
		const idStr mesh	   = modelPath + "/model.glm";
		const idStr skin	   = modelPath + "/model_default.skin";
		const int	beforeMesh = owned.Num( );
		ExportSkeletal( base, mesh, skeleton, stem, NULL, NULL, skin, 0.0f, true, &owned );
		success = owned.Num( ) > beforeMesh;
		char declaration[ 512 ];
		idStr::snPrintf( declaration, sizeof( declaration ),
						 "model %s_model\n{\nmesh models/jk2/%s.md5mesh\n"
						 "anim idle models/jk2/%s_both_cockpit_sit.md5anim\n",
						 stem.c_str( ), stem.c_str( ), stem.c_str( ) );
		definitions += declaration;
		AppendJK2ActorChannels( definitions );
		for ( int i = 0; actorClips[ actor ][ i ] != NULL && success; ++i ) {
			const idStr clip	 = idStr( "BOTH_COCKPIT_" ) + actorClips[ actor ][ i ];
			idStr		clipStem = stem + "_" + clip;
			clipStem.ToLower( );
			const int beforeClip = owned.Num( );
			ExportSkeletal( base, mesh, skeleton, clipStem, NULL, clip, NULL, 0.0f, false, &owned );
			success = owned.Num( ) > beforeClip;
			idStr::snPrintf( declaration, sizeof( declaration ), "anim %s models/jk2/%s.md5anim\n", clip.c_str( ),
							 clipStem.c_str( ) );
			definitions += declaration;
		}
		idStr::snPrintf( declaration, sizeof( declaration ),
						 "}\nentityDef %s\n{\n\"inherit\" \"jan\"\n\"model\" \"%s_model\"\n%s"
						 "\"cinematic\" \"1\"\n\"static\" \"1\"\n\"passive\" \"1\"\n\"big_monster\" \"1\"\n"
						 "\"actor_fill_material\" \"1\"\n}\n",
						 stem.c_str( ), stem.c_str( ),
						 !idStr::Icmp( actorNames[ actor ], "kyle" ) ? "\"npc_type\" \"kyle\"\n" : "" );
		definitions += declaration;
	}
	if ( success && BindJK2ActorFaces( definitions, 2 ) &&
		 PublishGeneratedFile( output, definitions.c_str( ), definitions.Length( ) ) ) {
		common->Printf( "jkxQ3Convert: exported JK2 bridge actors and cockpit clips\n" );
		return;
	}
	for ( int i = 0; i < owned.Num( ); ++i ) {
		fileSystem->RemoveFileChecked( owned[ i ] );
	}
	common->Warning( "jkxQ3Convert: JK2 bridge actor export failed; incomplete owned outputs removed" );
}

static void ExportJK2CinematicHandProps( const char *base ) {
	const idStr output = CINEMATIC_HAND_DEFS;
	if ( fileSystem->ReadFile( output, NULL ) >= 0 || fileSystem->ReadFile( output + ".pending", NULL ) >= 0 ) {
		common->Warning( "jkxQ3Convert: JK2 cinematic hand prop bundle already exists" );
		return;
	}

	struct handPropBinding_t {
		const char *actor;
		const char *mesh;
		const char *tag;
		const char *joint;
		const char *hand;
		const char *prop;
		const char *model;
	};

	const handPropBinding_t bindings[] = {
		{ "cinematic2_kyle", "models/players/kyle/model.glm", "*l_hand", "lhand", "left", "comlink",
		  "cinematic_comlink_prop_model" },
		{ "cinematic3_kyle", "models/players/kyle/model.glm", "*r_hand", "rhang_tag_bone", "right", "crystal",
		  "cinematic_crystal_prop_model" },
		{ "cinematic3_mon_mothma", "models/players/monmothma/model.glm", "*r_hand", "rhang_tag_bone", "right",
		  "crystal", "cinematic_crystal_prop_model" },
	};
	const char *const skeleton = "models/players/_humanoid/_humanoid.gla";
	idStr definitions		   = "model cinematic_comlink_prop_model\n{\nmesh models/jk2/cinematic_comlink.md5mesh\n}\n"
								 "model cinematic_crystal_prop_model\n{\nmesh models/jk2/cinematic_crystal.md5mesh\n}\n";
	for ( int i = 0; i < int( sizeof( bindings ) / sizeof( bindings[ 0 ] ) ); ++i ) {
		const handPropBinding_t &binding	= bindings[ i ];
		skeletalAttachment_t	 attachment = { binding.tag, idStr( ), vec3_origin, ang_zero };
		ExportSkeletal( base, binding.mesh, skeleton, NULL, NULL, NULL, NULL, 0.0f, false, NULL, &attachment );
		if ( attachment.joint.Icmp( binding.joint ) != 0 ) {
			common->Warning( "jkxQ3Convert: missing or mismatched Raven hand tag %s on %s", binding.tag, binding.mesh );
			return;
		}
		char declaration[ 1024 ];
		idStr::snPrintf( declaration, sizeof( declaration ),
						 "entityDef %s_with_props\n{\n\"inherit\" \"%s\"\n\"cinematic_hand_props\" \"1\"\n"
						 "\"cinematic_hand_%s_joint\" \"%s\"\n"
						 "\"cinematic_hand_%s_offset\" \"%s\"\n"
						 "\"cinematic_hand_%s_angles\" \"%s\"\n"
						 "\"cinematic_%s_model\" \"%s\"\n}\n",
						 binding.actor, binding.actor, binding.hand, attachment.joint.c_str( ), binding.hand,
						 attachment.offset.ToString( 9 ), binding.hand, attachment.angles.ToString( 9 ), binding.prop,
						 binding.model );
		definitions += declaration;
	}
	idList<idStr> owned;
	ExportSkeletal( base, "models/map_objects/cinematics/comlink.glm", "*default", "cinematic_comlink", NULL, NULL, "-",
					0.0f, false, &owned );
	if ( owned.Num( ) > 0 ) {
		const int previous = owned.Num( );
		ExportSkeletal( base, "models/map_objects/cinematics/crystal.glm", "*default", "cinematic_crystal", NULL, NULL,
						"-", 0.0f, false, &owned );
		if ( owned.Num( ) > previous && PublishGeneratedFile( output, definitions.c_str( ), definitions.Length( ) ) ) {
			common->Printf( "jkxQ3Convert: exported JK2 cinematic hand props and three authored hand bindings\n" );
			return;
		}
	}
	for ( int i = 0; i < owned.Num( ); ++i ) {
		fileSystem->RemoveFileChecked( owned[ i ] );
	}
	common->Warning( "jkxQ3Convert: cinematic hand prop export failed; incomplete owned outputs removed" );
}

static bool BindJK2CinematicWalks( const char *base, idStr &definitions );

static void ExportJK2Cinematic2Actors( const char *base ) {
	static const char *const kyle[]	 = { "STAND5", "TALKCOMM1", "TALKCOMM1START", "TALKCOMM1STOP", "WALK1", NULL };
	static const char *const galak[] = { "STAND5",		 "BUTTON1", "STAND1", "TALKGESTURE11START", "TALKGESTURE11STOP",
										 "TALKGESTURE2", NULL };
	static const char *const imperial[]		 = { "STAND5", "STAND1", "STAND4", "CONSOLE1", "WALK1", NULL };
	static const char *const names[]		 = { "kyle", "galak", "imperial" };
	static const char *const *const clips[]	 = { kyle, galak, imperial };
	const float						walkSpeeds[]	= { 80.0f, 0.0f, 50.0f };
	const char *const				skeleton = "models/players/_humanoid/_humanoid.gla";
	const idStr						output			= "def/cinematic2_actors.def";
	if ( fileSystem->ReadFile( output, NULL ) >= 0 || fileSystem->ReadFile( output + ".pending", NULL ) >= 0 ) {
		common->Warning( "jkxQ3Convert: JK2 cinematic2 actor bundle already exists" );
		return;
	}
	idList<idStr> owned;
	idStr		  definitions;
	bool		  success = true;
	for ( int actor = 0; actor < 3 && success; ++actor ) {
		const idStr stem		  = idStr( "cinematic2_" ) + names[ actor ];
		const idStr source		  = idStr( "models/players/" ) + names[ actor ];
		const idStr mesh		  = source + "/model.glm";
		const idStr skin		  = source + "/model_default.skin";
		const char *hiddenSurface = actor == 2 ? "l_arm_key" : NULL;
		const int	beforeMesh	  = owned.Num( );
		ExportSkeletal( base, mesh, skeleton, stem, NULL, NULL, skin, 0.0f, true, &owned, NULL, hiddenSurface );
		success = owned.Num( ) > beforeMesh;
		char declaration[ 512 ];
		idStr::snPrintf( declaration, sizeof( declaration ),
						 "model %s_model\n{\nmesh models/jk2/%s.md5mesh\n"
						 "anim idle models/jk2/%s_both_stand5.md5anim\n",
						 stem.c_str( ), stem.c_str( ), stem.c_str( ) );
		definitions += declaration;
		AppendJK2ActorChannels( definitions );
		for ( int i = 0; clips[ actor ][ i ] != NULL && success; ++i ) {
			const idStr clip	 = idStr( "BOTH_" ) + clips[ actor ][ i ];
			idStr		clipStem = stem + "_" + clip;
			clipStem.ToLower( );
			const int beforeClip = owned.Num( );
			ExportSkeletal( base, mesh, skeleton, clipStem, NULL, clip, NULL, 0.0f, false, &owned );
			success = owned.Num( ) > beforeClip;
			idStr::snPrintf( declaration, sizeof( declaration ), "anim %s models/jk2/%s.md5anim\n", clip.c_str( ),
							 clipStem.c_str( ) );
			definitions += declaration;
		}
		if ( success && walkSpeeds[ actor ] > 0.0f ) {
			// Keep the scripted BOTH_WALK1 pose clip in place. Native AAS uses
			// a separate locomotion alias with the rate authored for this actor.
			const idStr walkStem   = stem + "_walk";
			const int	beforeWalk = owned.Num( );
			ExportSkeletal( base, mesh, skeleton, walkStem, NULL, "BOTH_WALK1", NULL, walkSpeeds[ actor ], false,
							&owned );
			success = owned.Num( ) > beforeWalk;
			definitions += va( "anim walk models/jk2/%s.md5anim\n", walkStem.c_str( ) );
		}
		idStr::snPrintf( declaration, sizeof( declaration ),
						 "}\nentityDef %s\n{\n\"inherit\" \"jan\"\n\"model\" \"%s_model\"\n%s"
						 "\"cinematic\" \"1\"\n\"passive\" \"1\"\n\"big_monster\" \"1\"\n"
						 "\"actor_fill_material\" \"1\"\n}\n",
						 stem.c_str( ), stem.c_str( ),
						 !idStr::Icmp( names[ actor ], "kyle" ) ? "\"npc_type\" \"kyle\"\n" : "" );
		definitions += declaration;
	}
	if ( success && BindJK2CinematicWalks( base, definitions ) && BindJK2ActorFaces( definitions, 3 ) &&
		 PublishGeneratedFile( output, definitions.c_str( ), definitions.Length( ) ) ) {
		common->Printf( "jkxQ3Convert: exported JK2 cinematic2 Kyle, Galak and Imperial actors\n" );
		return;
	}
	for ( int i = 0; i < owned.Num( ); ++i ) {
		fileSystem->RemoveFileChecked( owned[ i ] );
	}
	common->Warning( "jkxQ3Convert: JK2 cinematic2 actor export failed; incomplete owned outputs removed" );
}

static void ExportJK2Cinematic3Actors( const char *base ) {
	static const char *const kyle[]	  = { "SIT1",
										  "COCKPIT_HEADSHAKE",
										  "COCKPIT_HEADTILTRSTART",
										  "COCKPIT_HEADTILTRSTOP",
										  "COCKPIT_SIT",
										  "COCKPIT_TALKR1START",
										  "EXAMINE2",
										  "EXAMINE2START",
										  "EXAMINE2STOP",
										  "STAND1",
										  NULL };
	static const char *const jan[]	  = { "COCKPIT_SIT",
										  "COCKPIT_HEADSHAKE",
										  "COCKPIT_HEADTILTLSTART",
										  "COCKPIT_HEADTILTLSTOP",
										  "LEANLEFT2START",
										  "STAND1",
										  NULL };
	static const char *const mothma[] = {
		"STAND5",		  "EXAMINE1START", "EXAMINE1STOP", "HEADNOD",	 "HEADSHAKE",
		"HEADTILTLSTART", "HEADTILTLSTOP", "REACH1START",  "REACH1STOP", "TALKGESTURE1",
		"TALKGESTURE10",  "TALKGESTURE9",  "STAND1",	   NULL };
	static const char *const names[] = { "kyle", "jan", "monmothma" };
	static const char *const		stems[]	 = { "cinematic3_kyle", "cinematic3_jan", "cinematic3_mon_mothma" };
	static const char *const *const clips[]	 = { kyle, jan, mothma };
	const char *const				skeleton = "models/players/_humanoid/_humanoid.gla";
	const idStr						output	 = "def/cinematic3_actors.def";
	if ( fileSystem->ReadFile( output, NULL ) >= 0 || fileSystem->ReadFile( output + ".pending", NULL ) >= 0 ) {
		common->Warning( "jkxQ3Convert: JK2 cinematic3 actor bundle already exists" );
		return;
	}
	idList<idStr> owned;
	idStr		  definitions;
	bool		  success = true;
	for ( int actor = 0; actor < 3 && success; ++actor ) {
		const char *stem	   = stems[ actor ];
		const idStr source	   = idStr( "models/players/" ) + names[ actor ];
		const idStr mesh	   = source + "/model.glm";
		const idStr skin	   = source + "/model_default.skin";
		const int	beforeMesh = owned.Num( );
		ExportSkeletal( base, mesh, skeleton, stem, NULL, NULL, skin, 0.0f, true, &owned );
		success		   = owned.Num( ) > beforeMesh;
		idStr idle	   = idStr( "BOTH_" ) + clips[ actor ][ 0 ];
		idStr idleStem = idStr( stem ) + "_" + idle;
		idleStem.ToLower( );
		char declaration[ 512 ];
		idStr::snPrintf( declaration, sizeof( declaration ),
						 "model %s_model\n{\nmesh models/jk2/%s.md5mesh\n"
						 "anim idle models/jk2/%s.md5anim\n",
						 stem, stem, idleStem.c_str( ) );
		definitions += declaration;
		AppendJK2ActorChannels( definitions );
		for ( int i = 0; clips[ actor ][ i ] != NULL && success; ++i ) {
			const idStr clip	 = idStr( "BOTH_" ) + clips[ actor ][ i ];
			idStr		clipStem = idStr( stem ) + "_" + clip;
			clipStem.ToLower( );
			const int beforeClip = owned.Num( );
			ExportSkeletal( base, mesh, skeleton, clipStem, NULL, clip, NULL, 0.0f, false, &owned );
			success = owned.Num( ) > beforeClip;
			idStr::snPrintf( declaration, sizeof( declaration ), "anim %s models/jk2/%s.md5anim\n", clip.c_str( ),
							 clipStem.c_str( ) );
			definitions += declaration;
		}
		idStr::snPrintf( declaration, sizeof( declaration ),
						 "}\nentityDef %s\n{\n\"inherit\" \"jan\"\n\"model\" \"%s_model\"\n%s"
						 "\"cinematic\" \"1\"\n\"static\" \"1\"\n\"passive\" \"1\"\n\"big_monster\" \"1\"\n"
						 "\"actor_fill_material\" \"1\"\n}\n",
						 stem, stem, !idStr::Icmp( names[ actor ], "kyle" ) ? "\"npc_type\" \"kyle\"\n" : "" );
		definitions += declaration;
	}
	if ( success && BindJK2ActorFaces( definitions, 3 ) &&
		 PublishGeneratedFile( output, definitions.c_str( ), definitions.Length( ) ) ) {
		common->Printf( "jkxQ3Convert: exported JK2 cinematic3 Kyle, Jan and Mon Mothma actors\n" );
		return;
	}
	for ( int i = 0; i < owned.Num( ); ++i ) {
		fileSystem->RemoveFileChecked( owned[ i ] );
	}
	common->Warning( "jkxQ3Convert: JK2 cinematic3 actor export failed; incomplete owned outputs removed" );
}

// CG_ParseAnimationSounds resolves fixed model samples, including the character
// directory in a death cue. Unlike Academy's * sounds these do not follow later
// voice changes. Keep each variant range distinct even on a shared sample stem.
static bool JK2AnimationSample( assetSet_t &assets, const char *actor, const idStr &sample, int first, int last,
								int probability, idStr &shader, idDict *banks, idDict *sources ) {
	char logical[ 512 ];
	if ( !archiveView_t::Normalize( sample, logical ) || idStr::Cmpn( logical, "sound/", 6 ) ||
		 ( !idStr::CheckExtension( logical, ".wav" ) && !idStr::CheckExtension( logical, ".mp3" ) ) ) {
		return false;
	}
	idStr stem = logical + 6;
	stem.StripFileExtension( );
	idStr samples;
	for ( int i = first; i <= last; ++i ) {
		idStr source = logical;
		if ( first ) {
			const idStr number = va( "%d", i );
			source.Insert( number, source.Length( ) - 4 );
		}
		assetReference_t entry;
		if ( !assets.Find( source, entry ) ) {
			source.SetFileExtension( source.Right( 4 ) == ".wav" ? ".mp3" : ".wav" );
			if ( !assets.Find( source, entry ) ) {
				// Stormpilot, stormtrooper and swamptrooper all reference the
				// same absent hand-loss bank. CG_PlayerAnimSounds skips it.
				if ( ( stem == "chars/stormtrooper/bodyfall" && first == 1 && last == 2 ) ||
					 ( !idStr::Icmp( actor, "shadowtrooper" ) && stem == "chars/shadowtrooper/misc/death" ) ) {
					if ( banks ) {
						common->Printf( "jkxQ3Convert: omitted missing JK2 %s gesture bank %s (%d..%d)\n", actor,
										stem.c_str( ), first, last );
					}
					return true;
				}
				common->Warning( "jkxQ3Convert: missing %s animation sample %s", actor, source.c_str( ) );
				return false;
			}
		}
		const idStr path = RetailWavePath( entry.name );
		if ( sources ) {
			if ( sources->FindKey( path ) && source != sources->GetString( path ) ) {
				return false;
			}
			sources->Set( path, source );
		}
		samples += path + "\n";
	}
	shader = va( "jk2/anim/%d/%s_%d_%d", probability, stem.c_str( ), first, last );
	if ( banks ) {
		if ( banks->FindKey( shader ) && samples != banks->GetString( shader ) ) {
			return false;
		}
		banks->Set( shader, samples );
	}
	return true;
}

// The same parser drives the shader inventory and all model declarations.
// Raven key frames are zero-based offsets. Native frame commands start at one.
static bool ReadJK2AnimationSounds( const char *base, const char *actor, const char *cue, idDict &steps,
									idDict *banks = NULL, idDict *sources = NULL ) {
	const idStr			  metadataPath = va( "models/players/%s/animsounds.cfg", actor );
	const idStr			  samplePrefix = va( "sound/player/footsteps/%s", cue );
	assetSet_t			  assets;
	assetReference_t	  reference;
	idList<unsigned char> metadata;
	idList<unsigned char> configuration;
	if ( !OpenSources( base, assets ) || !assets.Find( metadataPath, reference ) ||
		 !assets.Read( reference, metadata, 1024u * 1024u ) || metadata.Num( ) == 0 ||
		 memchr( metadata.Ptr( ), 0, metadata.Num( ) ) != NULL ||
		 !assets.Find( "models/players/_humanoid/animation.cfg", reference ) ||
		 !assets.Read( reference, configuration, 1024u * 1024u ) ) {
		common->Warning( "jkxQ3Convert: cannot read retail movement cues for '%s'", actor );
		return false;
	}
	idList<ravenNamedClip_t> clips;
	idStr					 invalid;
	if ( !ReadRavenAnimationTable( configuration.Ptr( ), configuration.Num( ), idMath::INT_MAX, clips, invalid ) ) {
		common->Warning( "jkxQ3Convert: invalid movement clip '%s' for '%s'", invalid.c_str( ), actor );
		return false;
	}
	metadata.Append( 0 );
	idLexer lexer;
	lexer.SetFlags( LEXFL_ALLOWPATHNAMES | LEXFL_NOERRORS | LEXFL_NOWARNINGS | LEXFL_NOSTRINGCONCAT );
	if ( !lexer.LoadMemory( reinterpret_cast<const char *>( metadata.Ptr( ) ), metadata.Num( ) - 1, metadataPath ) ) {
		return false;
	}
	idToken token;
	bool	foundLower = false;
	bool	upper	   = false;
	bool	inSection  = false;
	while ( lexer.ReadToken( &token ) ) {
		if ( !inSection ) {
			upper = !token.Icmp( "UPPERSOUNDS" );
			if ( ( !upper && token.Icmp( "LOWERSOUNDS" ) ) || !lexer.ExpectTokenString( "{" ) ) {
				return false;
			}
			foundLower |= !upper;
			inSection = true;
			continue;
		}
		if ( token == "}" ) {
			inSection = false;
			continue;
		}
		idToken offset;
		idToken sample;
		if ( !lexer.ReadTokenOnLine( &offset ) || !lexer.ReadTokenOnLine( &sample ) ) {
			return false;
		}
		const bool step		= !sample.Icmpn( "sound/player/footsteps/", 23 );
		const bool numbered = lexer.CheckTokenString( "%" );
		if ( numbered ) {
			idToken suffix;
			if ( !lexer.ReadTokenOnLine( &suffix ) || ( suffix.Icmp( "d.wav" ) && suffix.Icmp( "d.mp3" ) ) ) {
				return false;
			}
			sample += suffix.c_str( ) + 1;
		}
		const int first		  = lexer.ParseInt( );
		const int last		  = lexer.ParseInt( );
		const int probability = lexer.ParseInt( );
		lexer.SkipRestOfLine( );
		char	  *end	 = NULL;
		const long frame = strtol( offset.c_str( ), &end, 10 );
		int		   index = 0;
		while ( index < clips.Num( ) && clips[ index ].name.Icmp( token ) != 0 ) {
			++index;
		}
		if ( index == clips.Num( ) || end == offset.c_str( ) || *end != '\0' || frame < 0 ||
			 frame >= clips[ index ].clip.count || lexer.HadError( ) ||
			 ( numbered ? first < 1 || last < first || last > 9 : first != 0 || last != 0 ) ||
			 ( probability != 0 && probability != 100 && ( step || probability != 30 ) ) ) {
			common->Warning( "jkxQ3Convert: unsupported animation sound for '%s' clip '%s'", actor, token.c_str( ) );
			return false;
		}
		const ravenClip_t &clip		   = clips[ index ].clip;
		const int		   nativeFrame = clip.frameRate < 0 ? clip.count - int( frame ) : int( frame ) + 1;
		idStr			   command;
		if ( step ) {
			if ( upper || sample.Icmp( samplePrefix + ".wav" ) || first != 1 || last != 4 ) {
				return false;
			}
			command = va( "frame %d footstep\n", nativeFrame );
		} else {
			idStr shader;
			if ( !JK2AnimationSample( assets, actor, sample, first, last, probability, shader, banks, sources ) ) {
				return false;
			}
			if ( shader.IsEmpty( ) ) {
				continue;
			}
			command = va( "frame %d sound_%s %s\n", nativeFrame, upper ? "upper" : "lower", shader.c_str( ) );
		}
		token.ToUpper( );
		idStr commands = steps.GetString( token );
		if ( commands.Find( command ) >= 0 || commands.Length( ) >= 4096 ) {
			common->Warning( "jkxQ3Convert: duplicate or excessive sounds for '%s' clip '%s'", actor, token.c_str( ) );
			return false;
		}
		commands += command;
		steps.Set( token, commands );
	}
	if ( !foundLower || inSection || lexer.HadError( ) || !steps.FindKey( "BOTH_WALK1" ) ||
		 !steps.FindKey( "BOTH_RUN1" ) ) {
		common->Warning( "jkxQ3Convert: incomplete animation sounds in '%s'", metadataPath.c_str( ) );
		return false;
	}
	return true;
}

// The cinematic actors have a small, explicit clip set, not the gameplay
// library. Both the held pose and the rate-adjusted navigation alias use
// BOTH_WALK1's original contacts. Leave the distinct Galak poses untouched.
static bool BindJK2CinematicWalks( const char *base, idStr &definitions ) {
	const char *const actors[]	= { "kyle", "imperial" };
	const char *const aliases[] = { "BOTH_WALK1", "walk" };
	for ( const char *actor : actors ) {
		idDict cues;
		if ( !ReadJK2AnimationSounds( base, actor, "boot", cues ) ) {
			return false;
		}
		const idStr block = idStr( "{\n" ) + cues.GetString( "BOTH_WALK1" ) + "}\n";
		for ( const char *alias : aliases ) {
			idStr stem = alias;
			stem.ToLower( );
			const idStr declaration =
				va( "\nanim %s models/jk2/cinematic2_%s_%s.md5anim\n", alias, actor, stem.c_str( ) );
			const int pos = definitions.Find( declaration );
			if ( pos < 0 || definitions.Find( declaration, true, pos + 1 ) >= 0 ) {
				return false;
			}
			const int end = pos + declaration.Length( );
			if ( definitions[ end ] == '{' ) {
				if ( definitions.Mid( end, block.Length( ) ) != block ) {
					return false;
				}
			} else {
				definitions.Insert( block, end );
			}
		}
	}
	return true;
}

static void ExportJK2AnimationSounds( const char *base, bool victory ) {
	const idStr output = victory ? "sound/jk2_victory.sndshd" : "sound/jk2_animation.sndshd";
	assetSet_t	assets;
	if ( fileSystem->ReadFile( output, NULL ) >= 0 || fileSystem->ReadFile( output + ".pending", NULL ) >= 0 ||
		 !OpenSources( base, assets ) ) {
		common->Warning( "jkxQ3Convert: cannot create JK2 animation sound bank" );
		return;
	}
	idDict			  banks;
	idDict			  sources;
	if ( victory ) {
		// G_Victory addresses Kyle's voice directly, outside animsounds.cfg.
		idStr shader;
		if ( !JK2AnimationSample( assets, "kyle", "sound/chars/kyle/misc/taunt1.wav", 0, 0, 0, shader, &banks,
								  &sources ) ) {
			return;
		}
	} else {
		const char *const actors[] = { "kyle",	 "jan",	   "imperial", "stormtrooper", "luke",
									   "tavion", "desann", "reborn",   "shadowtrooper" };
		for ( const char *actor : actors ) {
			idDict	   steps;
			const bool armored = !idStr::Icmp( actor, "stormtrooper" ) || !idStr::Icmp( actor, "swamptrooper" ) ||
								 !idStr::Icmp( actor, "shadowtrooper" );
			if ( !ReadJK2AnimationSounds( base, actor, armored ? "clank" : "boot", steps, &banks, &sources ) ) {
				common->Warning( "jkxQ3Convert: cannot bind animation sounds for %s", actor );
				return;
			}
		}
	}
	idStr declaration;
	for ( int i = 0; i < banks.GetNumKeyVals( ); ++i ) {
		const idKeyValue *entry = banks.GetKeyVal( i );
		declaration += entry->GetKey( ) + "\n{\nminDistance 40\nmaxDistance 600\n" + entry->GetValue( ) + "}\n";
	}
	// Animation ranges can reuse the same numbered voice or saber clip.
	idStrList owned;
	uint64_t budget = 32u * 1024u * 1024u;
	uint64_t work	= bspSettings_t( ).maximumReferences;
	int		 index	= 0;
	for ( ; index < sources.GetNumKeyVals( ); ++index ) {
		const idKeyValue *sound = sources.GetKeyVal( index );
		assetReference_t  entry;
		idStr			  wave;
		if ( !assets.Find( sound->GetValue( ), entry ) ||
			 !BindRetailSound( assets, entry, wave, owned, 1024u * 1024u, &budget, &work ) ) {
			break;
		}
	}
	if ( index == sources.GetNumKeyVals( ) &&
		 PublishGeneratedFile( output, declaration.c_str( ), declaration.Length( ) ) ) {
		if ( DeclManager_RegisterFile( output, DECL_SOUND ) ) {
			common->Printf( "jkxQ3Convert: exported %d JK2 animation shaders and %d samples\n", banks.GetNumKeyVals( ),
							index );
			return;
		}
		fileSystem->RemoveFileChecked( output );
	}
	for ( int i = owned.Num( ) - 1; i >= 0; --i ) {
		fileSystem->RemoveFileChecked( owned[ i ] );
	}
	common->Warning( "jkxQ3Convert: incomplete JK2 animation sound export" );
}

static void AppendJK2FootstepAnimation( idStr &definition, const char *alias, const char *path, const char *commands ) {
	definition += va( "anim %s %s\n", alias, path );
	if ( commands[ 0 ] ) {
		definition += "{\n";
		definition += commands;
		definition += "}\n";
	}
}

// Native AI can request a root-motion alias or the original animation name.
// Bind both names without replacing the authored movement of either clip.
static bool AppendJK2FootstepClips( idStr &definition, const idDict &paths, const idDict &steps ) {
	for ( int i = 0; i < steps.GetNumKeyVals( ); ++i ) {
		const idKeyValue *entry = steps.GetKeyVal( i );
		const char		 *path	= paths.GetString( entry->GetKey( ) );
		if ( !path[ 0 ] ) {
			common->Warning( "jkxQ3Convert: no animation for footstep clip '%s'", entry->GetKey( ).c_str( ) );
			return false;
		}
		AppendJK2FootstepAnimation( definition, entry->GetKey( ), va( "\"%s\"", path ), entry->GetValue( ) );
	}
	return true;
}

// The same pass handles newly generated and staged declarations. Only the first
// (gameplay) model owns these footsteps. Leave the IK and equipment decls alone.
static bool BindJK2ActorFootsteps( const char *base, const char *actor, const char *stem, idStr &definition,
								   bool duelist = false ) {
	const bool armored = !idStr::Icmp( actor, "stormtrooper" ) || !idStr::Icmp( actor, "swamptrooper" ) ||
						 !idStr::Icmp( actor, "shadowtrooper" );
	idDict	   steps;
	idDict	   paths;
	if ( !ReadJK2AnimationSounds( base, actor, armored ? "clank" : "boot", steps ) ||
		 !ReadJK2GameplayClips( stem, paths ) ) {
		return false;
	}
	idLexer model( LEXFL_ALLOWPATHNAMES | LEXFL_NOFATALERRORS );
	idToken token;
	if ( !model.LoadMemory( definition, definition.Length( ), stem ) || !model.ExpectTokenString( "model" ) ||
		 !model.ReadToken( &token ) || !model.ExpectTokenString( "{" ) ) {
		return false;
	}
	idStr	  updated;
	int		  cursor = 0;
	idStrList existing;
	while ( model.ReadToken( &token ) ) {
		if ( token == "}" ) {
			const int end = model.GetFileOffset( ) - 1;
			updated.Append( definition.c_str( ) + cursor, end - cursor );
			for ( int i = 0; i < existing.Num( ); ++i ) {
				steps.Delete( existing[ i ] );
			}
			if ( model.HadError( ) || !AppendJK2FootstepClips( updated, paths, steps ) ||
				 !BindCombatPoses( updated, 0, paths ) ) {
				return false;
			}
			// BeginWeaponCharge needs the interruptible thermal throw. Append after existing combat clips.
			if ( armored && updated.Find( "\nanim BOTH_ATTACK10 ", false ) < 0 ) {
				const char *pose = paths.GetString( "BOTH_ATTACK10" );
				if ( !*pose || fileSystem->ReadFile( pose, NULL ) <= 0 ) {
					common->Warning( "jkxQ3Convert: missing BOTH_ATTACK10 for %s", stem );
					return false;
				}
				updated += va( "anim BOTH_ATTACK10 \"%s\"\n", pose );
			}
			if ( !BindJediReactions( updated, 0, paths, duelist ) ) {
				return false;
			}
			updated += definition.c_str( ) + end;
			definition = updated;
			return true;
		}
		if ( token == "{" ) {
			if ( !model.SkipBracedSection( false ) ) {
				return false;
			}
			continue;
		}
		if ( token != "anim" ) {
			continue;
		}
		idToken alias;
		idToken path;
		if ( !model.ReadToken( &alias ) || !model.ReadToken( &path ) ) {
			return false;
		}
		idStr source = alias;
		if ( alias == "walk" ) {
			source = duelist ? "BOTH_WALK2" : "BOTH_WALK1";
		} else if ( alias == "run" ) {
			source = duelist ? "BOTH_RUN2" : "BOTH_RUN1";
		} else if ( duelist && alias == "death" ) {
			source = "BOTH_DEATH1";
		} else if ( !alias.Icmpn( "death", 5 ) ) {
			source = idStr( "BOTH_" ) + alias;
		} else {
			existing.Append( alias );
		}
		const char *commands = steps.GetString( source );
		if ( !commands[ 0 ] ) {
			continue;
		}
		const int end = model.GetFileOffset( );
		const bool jan	= !idStr::Icmp( actor, "jan" );
		const bool gait = alias == "walk" || alias == "run";
		// A staged death may already have clank commands. Merge just the new
		// commands so re-export preserves sync_cycle and never doubles footsteps.
		if ( model.CheckTokenString( "{" ) ) {
			if ( !model.SkipBracedSection( false ) ) {
				return false;
			}
			const int close = model.GetFileOffset( ) - 1;
			idStr	  body	= definition.Mid( end, close - end );
			body.Replace( "\r\n", "\n" );
			// Only Jan's walk and run should share cycle phase. A death
			// starts at frame zero even if the previous clip was a gait.
			if ( jan && !alias.Icmpn( "death", 5 ) ) {
				body.Replace( "\nsync_cycle\n", "\n" );
			}
			updated.Append( definition.c_str( ) + cursor, end - cursor );
			// A refresh can read mixed line endings from previously staged files.
			// Replace only complete generated lines, keeping unrelated frame commands.
			const char *cue = commands;
			while ( *cue ) {
				const char *line = strchr( cue, '\n' );
				if ( !line ) {
					return false;
				}
				const idStr command = idStr( "\n" ) + idStr( cue, 0, int( line - cue + 1 ) );
				while ( body.Find( command ) >= 0 ) {
					body.Replace( command, "\n" );
				}
				cue = line + 1;
			}
			updated += body;
			if ( body.Length( ) && body[ body.Length( ) - 1 ] != '\n' ) {
				updated += "\n";
			}
			updated += commands;
			cursor = close;
			continue;
		}
		updated.Append( definition.c_str( ) + cursor, end - cursor );
		updated += jan && gait ? "\n{\nsync_cycle\n" : "\n{\n";
		updated += commands;
		updated += "}";
		cursor = end;
	}
	return false;
}

static void ExportJK2Footsteps( const char *base, bool splash ) {
	const idStr output = splash ? "sound/jk2_mp_splash.sndshd" : "sound/footsteps.sndshd";
	if ( fileSystem->ReadFile( output, NULL ) >= 0 || fileSystem->ReadFile( output + ".pending", NULL ) >= 0 ) {
		common->Warning( "jkxQ3Convert: JK2 footstep shader already exists" );
		return;
	}
	assetSet_t assets;
	if ( !OpenSources( base, assets ) ) {
		return;
	}
	const char *const cues[] = { "boot", "clank", "splash" };
	idStr			  declaration;
	idList<idStr>	  owned;
	uint64_t		  outputBudget = 8u * 1024u * 1024u;
	uint64_t		  workBudget   = bspSettings_t( ).maximumReferences;
	bool			  success	   = true;
	for ( const char *cue : cues ) {
		if ( splash != ( idStr::Icmp( cue, "splash" ) == 0 ) ) {
			continue;
		}
		declaration += va( "footstep_%s\n{\nminDistance 40\nmaxDistance 600\n", cue );
		for ( int sample = 1; sample <= 4; ++sample ) {
			assetReference_t reference;
			const idStr		 source = va( "sound/player/footsteps/%s%d.wav", cue, sample );
			idStr			 path;
			if ( !assets.Find( source, reference ) ||
				 !BindRetailSound( assets, reference, path, owned, 1024u * 1024u, &outputBudget, &workBudget ) ) {
				success = false;
				break;
			}
			declaration += path + "\n";
		}
		declaration += "}\n";
		if ( !success ) {
			break;
		}
	}
	if ( success && PublishGeneratedFile( output, declaration.c_str( ), declaration.Length( ) ) ) {
		if ( DeclManager_RegisterFile( output, DECL_SOUND ) ) {
			common->Printf( "jkxQ3Convert: exported JK2 %s footstep samples\n",
							splash ? "MP splash" : "NPC boot and clank" );
			return;
		}
		fileSystem->RemoveFileChecked( output );
	}
	for ( int index = owned.Num( ) - 1; index >= 0; --index ) {
		fileSystem->RemoveFileChecked( owned[ index ] );
	}
	common->Warning( "jkxQ3Convert: JK2 footstep export failed; incomplete owned outputs removed" );
}

static const char *const jk2JanMesh			 = "models/players/jan/model.glm";
static const char *const jk2HumanoidSkeleton = "models/players/_humanoid/_humanoid.gla";

static void ExportJK2JanGameplay( const char *base ) {
	const char *const skin		 = "models/players/jan/model_default.skin";
	const char *const descriptor = "def/jan_gameplay_media.def";
	if ( fileSystem->ReadFile( descriptor, NULL ) >= 0 ) {
		common->Warning( "jkxQ3Convert: JK2 gameplay Jan media already exists" );
		return;
	}
	idList<idStr> owned;
	ExportSkeletal( base, jk2JanMesh, jk2HumanoidSkeleton, "jan", NULL, NULL, skin, 0.0f, false, &owned, NULL, NULL,
					NULL, 1, false, NULL, true );
	const char *const clips[]	= { "BOTH_STAND1", "BOTH_WALK1",  "BOTH_RUN1",			 "BOTH_DEATH1",
									"BOTH_DEATH2", "BOTH_DEATH3", "BOTH_DEATH_CROUCHED", "BOTH_FALLDEATH1INAIR" };
	const char *const aliases[] = {
		"idle", "walk", "run", "death1", "death2", "death3", "death_crouched", "BOTH_FALLDEATH1INAIR" };
	const float		  speeds[]	 = { 0.0f, 55.0f, 200.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f };
	idStr			  definition = "model jan_gameplay_media\n{\nmesh models/jk2/jan.md5mesh\n"
								   "offset ( 0 0 24 )\n";
	AppendJK2ActorChannels( definition, true );
	const int count	  = int( sizeof( clips ) / sizeof( clips[ 0 ] ) );
	bool	  success = owned.Num( ) > 0;
	for ( int i = 0; i < count && success; ++i ) {
		const idStr stem   = idStr( "jan_" ) + aliases[ i ];
		const int	before = owned.Num( );
		ExportSkeletal( base, jk2JanMesh, jk2HumanoidSkeleton, stem, NULL, clips[ i ], NULL, speeds[ i ], false, &owned,
						NULL, NULL, NULL, 1, false, NULL, true );
		success = owned.Num( ) == before + 1;
		definition += va( "anim %s models/jk2/%s.md5anim\n", aliases[ i ], stem.c_str( ) );
	}
	definition += "}\n";
	if ( success && BindJK2ActorFootsteps( base, "jan", "jan", definition ) && BindJK2ActorFaces( definition ) &&
		 PublishWalkIKDefinition( descriptor, definition ) ) {
		common->Printf( "jkxQ3Convert: exported JK2 gameplay Jan and authored death clips\n" );
		return;
	}
	for ( int i = owned.Num( ) - 1; i >= 0; --i ) {
		fileSystem->RemoveFileChecked( owned[ i ] );
	}
	common->Warning( "jkxQ3Convert: JK2 gameplay Jan export failed; incomplete owned outputs removed" );
}

static void ExportJK2JanCrouch( const char *base ) {
	const idStr output = "def/jan_crouch.def";
	if ( fileSystem->ReadFile( output, NULL ) >= 0 || fileSystem->ReadFile( output + ".pending", NULL ) >= 0 ) {
		common->Warning( "jkxQ3Convert: JK2 Jan crouch declaration already exists" );
		return;
	}
	const char *const clips[]	   = { "BOTH_CROUCH1IDLE", "BOTH_CROUCH1WALK", "BOTH_CROUCH1WALKBACK" };
	const char *const aliases[]	   = { "crouch_idle", "crouch_walk", "crouch_walk_backwards" };
	const float		  rootSpeeds[] = { 0.0f, 35.0f, 0.0f };
	idList<idStr>	  owned;
	idStr			  definition = "model jan_crouch_model\n{\ninherit jan_model\n";
	for ( int i = 0; i < 3; ++i ) {
		const idStr stem   = idStr( "jan_" ) + aliases[ i ];
		const int	before = owned.Num( );
		ExportSkeletal( base, jk2JanMesh, jk2HumanoidSkeleton, stem, NULL, clips[ i ], NULL, rootSpeeds[ i ], false,
						&owned, NULL, NULL, NULL, 1, false, NULL, true );
		if ( owned.Num( ) == before ) {
			break;
		}
		definition += va( "anim %s models/jk2/%s.md5anim\n", aliases[ i ], stem.c_str( ) );
	}
	definition += "}\n";
	if ( owned.Num( ) == 3 && PublishGeneratedFile( output, definition.c_str( ), definition.Length( ) ) ) {
		common->Printf( "jkxQ3Convert: exported three JK2 Jan crouch clips\n" );
		return;
	}
	for ( int i = 0; i < owned.Num( ); ++i ) {
		fileSystem->RemoveFileChecked( owned[ i ] );
	}
	common->Warning( "jkxQ3Convert: JK2 Jan crouch export failed; incomplete owned outputs removed" );
}

static void ExportJK2JanLift( const char *base ) {
	const idStr output = "def/jan_lift.def";
	if ( fileSystem->ReadFile( "def/jan_crouch.def", NULL ) <= 0 ) {
		common->Warning( "jkxQ3Convert: export the JK2 Jan crouch bundle before the lift clip" );
		return;
	}
	if ( fileSystem->ReadFile( output, NULL ) >= 0 || fileSystem->ReadFile( output + ".pending", NULL ) >= 0 ) {
		common->Warning( "jkxQ3Convert: JK2 Jan lift declaration already exists" );
		return;
	}
	idList<idStr> owned;
	ExportSkeletal( base, jk2JanMesh, jk2HumanoidSkeleton, "jan_both_headnod", NULL, "BOTH_HEADNOD", NULL, 0.0f, false,
					&owned, NULL, NULL, NULL, 1, false, NULL, true );
	// The split-channel model needs the same center-to-feet offset as base Jan.
	idStr	   definition = "model jan_lift_model\n{\ninherit jan_gameplay_media\n"
							"anim crouch_idle models/jk2/jan_crouch_idle.md5anim\n"
							"anim crouch_walk models/jk2/jan_crouch_walk.md5anim\n"
							"anim crouch_walk_backwards models/jk2/jan_crouch_walk_backwards.md5anim\n"
							"anim BOTH_HEADNOD models/jk2/jan_both_headnod.md5anim\n";
	definition += "}\n";
	if ( owned.Num( ) == 1 && PublishGeneratedFile( output, definition.c_str( ), definition.Length( ) ) ) {
		if ( DeclManager_RegisterFile( output, DECL_ENTITYDEF ) ) {
			common->Printf( "jkxQ3Convert: exported the JK2 Jan lift head nod\n" );
			return;
		}
		fileSystem->RemoveFileChecked( output );
	}
	for ( int i = 0; i < owned.Num( ); ++i ) {
		fileSystem->RemoveFileChecked( owned[ i ] );
	}
	common->Warning( "jkxQ3Convert: JK2 Jan lift export failed; incomplete owned outputs removed" );
}

static void ExportJK2JanArmed( const char *base ) {
	const idStr output = "def/jan_armed.def";
	if ( fileSystem->ReadFile( "def/jan_lift.def", NULL ) <= 0 ||
		 fileSystem->ReadFile( "def/shuttle_guards.def", NULL ) <= 0 ) {
		common->Warning( "jkxQ3Convert: export the Jan lift and shuttle guard bundles before arming Jan" );
		return;
	}
	if ( fileSystem->ReadFile( output, NULL ) >= 0 || fileSystem->ReadFile( output + ".pending", NULL ) >= 0 ) {
		common->Warning( "jkxQ3Convert: JK2 armed Jan declaration already exists" );
		return;
	}
	skeletalAttachment_t hand = { "*r_hand", idStr( ), vec3_origin, ang_zero };
	ExportSkeletal( base, jk2JanMesh, jk2HumanoidSkeleton, NULL, NULL, NULL, NULL, 0.0f, false, NULL, &hand );
	if ( hand.joint.Icmp( "rhang_tag_bone" ) != 0 ) {
		common->Warning( "jkxQ3Convert: Jan's retail right-hand weapon tag is missing" );
		return;
	}
	idList<idStr> owned;
	ExportSkeletal( base, jk2JanMesh, jk2HumanoidSkeleton, "jan_ranged_attack", NULL, "BOTH_ATTACK3", NULL, 0.0f, false,
					&owned, NULL, NULL, NULL, 1, false, NULL, true );
	idStr definition = "model jan_armed_model\n{\ninherit jan_lift_model\n"
					   "anim ranged_attack models/jk2/jan_ranged_attack.md5anim\n"
					   "{\nframe 2 ai_attack weapon rhand\n}\n}\n"
					   "entityDef jan_e11_held\n{\n\"inherit\" \"e11_held\"\n";
	definition += va( "\"joint\" \"%s\"\n\"joint_local_offset\" \"%.9g %.9g %.9g\"\n\"angles\" \"%.9g %.9g %.9g\"\n}\n",
					  hand.joint.c_str( ), double( hand.offset.x ), double( hand.offset.y ), double( hand.offset.z ),
					  double( hand.angles.pitch ), double( hand.angles.yaw ), double( hand.angles.roll ) );
	if ( owned.Num( ) == 1 && PublishGeneratedFile( output, definition.c_str( ), definition.Length( ) ) ) {
		if ( DeclManager_RegisterFile( output, DECL_ENTITYDEF ) ) {
			common->Printf( "jkxQ3Convert: exported the JK2 armed Jan model declaration\n" );
			return;
		}
		fileSystem->RemoveFileChecked( output );
	}
	for ( int i = owned.Num( ) - 1; i >= 0; --i ) {
		fileSystem->RemoveFileChecked( owned[ i ] );
	}
	common->Warning( "jkxQ3Convert: JK2 armed Jan export failed; incomplete owned outputs removed" );
}

static void ExportJK2JanBooth( const char *base ) {
	const idStr output = "def/jan_booth.def";
	if ( fileSystem->ReadFile( "def/jan_armed.def", NULL ) <= 0 ) {
		common->Warning( "jkxQ3Convert: export the armed Jan bundle before the booth animations" );
		return;
	}
	if ( fileSystem->ReadFile( output, NULL ) >= 0 || fileSystem->ReadFile( output + ".pending", NULL ) >= 0 ) {
		common->Warning( "jkxQ3Convert: JK2 Jan booth declaration already exists" );
		return;
	}
	mapRules_t			   rules;
	idList<janBoothClip_t> clips;
	if ( !ReadMapRules( "jk2/kejim_post", rules ) || !CollectBoothClips( rules, clips ) ) {
		return;
	}
	idList<idStr> owned;
	idStr		  definition = "model jan_booth_model\n{\ninherit jan_armed_model\n";
	for ( int i = 0; i < clips.Num( ); ++i ) {
		const janBoothClip_t &clip	 = clips[ i ];
		const int before = owned.Num( );
		ExportSkeletal( base, jk2JanMesh, jk2HumanoidSkeleton, clip.stem, NULL, clip.clip, NULL, 0.0f, false, &owned,
						NULL, NULL, NULL, 1, false, NULL, true );
		if ( owned.Num( ) == before ) {
			break;
		}
		definition += va( "anim %s models/jk2/%s.md5anim\n", clip.clip, clip.stem );
	}
	definition += "}\n";
	if ( owned.Num( ) == clips.Num( ) && PublishGeneratedFile( output, definition.c_str( ), definition.Length( ) ) ) {
		if ( DeclManager_RegisterFile( output, DECL_ENTITYDEF ) ) {
			common->Printf( "jkxQ3Convert: exported %d JK2 Jan booth animations\n", clips.Num( ) );
			return;
		}
		fileSystem->RemoveFileChecked( output );
	}
	for ( int i = 0; i < owned.Num( ); ++i ) {
		fileSystem->RemoveFileChecked( owned[ i ] );
	}
	common->Warning( "jkxQ3Convert: JK2 Jan booth export failed; incomplete owned outputs removed" );
}

static bool ExportJK2ShuttleGuardVoices( const char *base, idList<idStr> &owned ) {
	static const char *const clips[]	= { "pain25", "pain50", "pain75", "pain100", "death1", "death2", "death3" };
	const idStr				 descriptor = "sound/shuttle_guard.sndshd";
	if ( fileSystem->ReadFile( descriptor, NULL ) >= 0 || fileSystem->ReadFile( descriptor + ".pending", NULL ) >= 0 ) {
		return false;
	}
	assetSet_t assets;
	if ( !OpenSources( base, assets ) ) {
		return false;
	}
	uint64_t outputBudget = 8u * 1024u * 1024u;
	uint64_t workBudget	  = bspSettings_t( ).maximumReferences;
	idStr	 declarations;
	for ( int i = 0; i < int( sizeof( clips ) / sizeof( clips[ 0 ] ) ); ++i ) {
		const idStr		 source = idStr( "sound/chars/st1/misc/" ) + clips[ i ] + ".mp3";
		idStr			 sample;
		assetReference_t reference;
		if ( !ResolveIcarusSound( assets, source.c_str( ), reference ) ||
			 !BindRetailSound( assets, reference, sample, owned, 1024u * 1024u, &outputBudget, &workBudget ) ) {
			common->Warning( "jkxQ3Convert: cannot export shuttle guard voice '%s'", source.c_str( ) );
			return false;
		}
		// Match the distance endpoints of Raven's normal voice channel.
		if ( i < 4 ) {
			declarations +=
				va( "shuttle_guard_%s\n{\nminDistance 768\nmaxDistance 2018\n%s\n}\n", clips[ i ], sample.c_str( ) );
		} else {
			if ( i == 4 ) {
				declarations += "shuttle_guard_death\n{\nminDistance 768\nmaxDistance 2018\n";
			}
			declarations += sample + "\n";
		}
	}
	declarations += "}\n";
	if ( uint64_t( declarations.Length( ) ) > outputBudget ||
		 !PublishGeneratedFile( descriptor, declarations.c_str( ), declarations.Length( ) ) ) {
		return false;
	}
	owned.Append( descriptor );
	return true;
}

static void ExportJK2LabMiners( const char *base ) {
	const idStr descriptor = "def/base_lab_miners.def";
	if ( fileSystem->ReadFile( "def/shuttle_guards.def", NULL ) <= 0 || fileSystem->ReadFile( descriptor, NULL ) >= 0 ||
		 fileSystem->ReadFile( descriptor + ".pending", NULL ) >= 0 ) {
		common->Warning( "jkxQ3Convert: lab miners require the existing shuttle guard bundle and unowned outputs" );
		return;
	}
	idList<idStr> owned;
	ExportSkeletal( base, "models/players/stormtrooper/model.glm", "models/players/_humanoid/_humanoid.gla",
					"base_miner_grip", NULL, "BOTH_FORCEGRIP1", NULL, 0.0f, false, &owned );
	const char definition[] = "model base_lab_miner_model\n{\ninherit stormtrooper_model\n"
							  "anim BOTH_FORCEGRIP1 models/jk2/base_miner_grip.md5anim\n}\n"
							  "entityDef base_lab_miner\n{\n\"inherit\" \"stormtrooper\"\n"
							  "\"model\" \"base_lab_miner_model\"\n\"cinematic\" \"1\"\n\"passive\" \"1\"\n}\n";
	if ( owned.Num( ) == 1 && PublishGeneratedFile( descriptor, definition, sizeof( definition ) - 1 ) ) {
		common->Printf( "jkxQ3Convert: exported JK2 lab miner guard overlay and authored grip clip\n" );
		return;
	}
	for ( int i = 0; i < owned.Num( ); ++i ) {
		fileSystem->RemoveFileChecked( owned[ i ] );
	}
	common->Warning( "jkxQ3Convert: lab miner overlay export failed" );
}

static void ExportJK2E11Effects( const char *base );
static void ExportJK2HumanoidAF( const char *base );

static bool ExportJK2StormtrooperClips( const char *base, const char *mesh, const char *skeleton, const char *stem,
										bool anatomicalHumanoid, idList<idStr> &owned, idStr &definitions,
										bool definitionOnly = false, float scale = 1.0f ) {
	const char *const clips[]	   = { "BOTH_STAND3",	   "BOTH_WALK1",		   "BOTH_RUN1",
									   "BOTH_PAIN1",	   "BOTH_ATTACK3",		   "BOTH_CROUCH1IDLE",
									   "BOTH_CROUCH1WALK", "BOTH_CROUCH1WALKBACK", "BOTH_FALLDEATH1INAIR" };
	const float		  rootSpeeds[] = { 0.0f, 55.0f, 200.0f, 0.0f, 0.0f, 0.0f, 35.0f, 35.0f, 0.0f };
	const char *const aliases[]	   = { "idle",
									   "walk",
									   "run",
									   "pain",
									   "ranged_attack",
									   "crouch_idle",
									   "crouch_walk",
									   "crouch_walk_backwards",
									   "BOTH_FALLDEATH1INAIR" };
	const int		  clipCount	   = int( sizeof( clips ) / sizeof( clips[ 0 ] ) );
	for ( int i = 0; i < clipCount; ++i ) {
		const idStr clipStem   = idStr( stem ) + "_" + aliases[ i ];
		const int	beforeClip = owned.Num( );
		if ( definitionOnly ) {
			if ( fileSystem->ReadFile( va( "models/jk2/%s.md5anim", clipStem.c_str( ) ), NULL ) <= 0 ) {
				return false;
			}
		} else {
			ExportSkeletal( base, mesh, skeleton, clipStem, NULL, clips[ i ], NULL, rootSpeeds[ i ], false, &owned,
							NULL, NULL, NULL, 1, false, NULL, anatomicalHumanoid, false, false, false, false, false,
							scale );
			if ( owned.Num( ) == beforeClip ) {
				return false;
			}
		}
		if ( i != 1 && i != 2 ) {
			definitions += va( "anim %s models/jk2/%s.md5anim\n", aliases[ i ], clipStem.c_str( ) );
		}
		if ( idStr::Icmp( aliases[ i ], "ranged_attack" ) == 0 ) {
			definitions += "{\nframe 2 ai_attack weapon rhand\n}\n";
		}
	}
	// Raven's standing deaths and its dedicated crouched death share the same skeleton.
	const int deathCount = anatomicalHumanoid ? 26 : 3;
	for ( int death = 1; death <= deathCount; ++death ) {
		const idStr clipName = death <= 25 ? va( "BOTH_DEATH%d", death ) : "BOTH_DEATH_CROUCHED";
		const idStr alias	 = death <= 25 ? va( "death%d", death ) : "death_crouched";
		const idStr clipStem = idStr( stem ) + "_" + alias;
		const int	before	 = owned.Num( );
		if ( definitionOnly ) {
			if ( fileSystem->ReadFile( va( "models/jk2/%s.md5anim", clipStem.c_str( ) ), NULL ) <= 0 ) {
				return false;
			}
		} else {
			ExportSkeletal( base, mesh, skeleton, clipStem, NULL, clipName, NULL, 0.0f, false, &owned, NULL, NULL, NULL,
							1, false, NULL, anatomicalHumanoid, false, false, false, false, false, scale );
			if ( owned.Num( ) != before + 1 ) {
				return false;
			}
		}
		definitions += va( "anim %s models/jk2/%s.md5anim\n", alias.c_str( ), clipStem.c_str( ) );
	}
	definitions += va( "anim walk models/jk2/%s_walk.md5anim\nanim run models/jk2/%s_run.md5anim\n", stem, stem );
	return true;
}

static void ExportJK2AnatomicalStormtrooper( const char *base ) {
	const char *const stem	 = "stormtrooper_af";
	const idStr		  output = "def/stormtrooper_af_model.def";
	if ( fileSystem->ReadFile( output, NULL ) >= 0 || fileSystem->ReadFile( output + ".pending", NULL ) >= 0 ) {
		common->Warning( "jkxQ3Convert: experimental anatomical stormtrooper already exists" );
		return;
	}
	idList<idStr> owned;
	const char	 *mesh	   = "models/players/stormtrooper/model.glm";
	const char	 *skeleton = "models/players/_humanoid/_humanoid.gla";
	const char	 *skin	   = "models/players/stormtrooper/model_default.skin";
	idStr		  definitions = "// JKX anatomical guard profile 2\nmodel stormtrooper_af_model\n{\nmesh "
								"models/jk2/stormtrooper_af.md5mesh\noffset ( 0 0 24 )\n"
								"channel torso ( *lower_lumbar *Motion )\nchannel legs ( *origin -*lower_lumbar -*Motion )\n";
	ExportSkeletal( base, mesh, skeleton, stem, NULL, NULL, skin, 0.0f, true, &owned, NULL, NULL, NULL, 1, false, NULL,
					true );
	if ( owned.Num( ) > 0 && ExportJK2StormtrooperClips( base, mesh, skeleton, stem, true, owned, definitions ) ) {
		definitions += "}\n";
		if ( BindJK2ActorFootsteps( base, "stormtrooper", stem, definitions ) &&
			 PublishWalkIKDefinition( output, definitions ) ) {
			common->Printf( "jkxQ3Convert: exported unbound anatomical stormtrooper model and all guard clips\n" );
			return;
		}
	}
	for ( int i = owned.Num( ) - 1; i >= 0; --i ) {
		fileSystem->RemoveFileChecked( owned[ i ] );
	}
	common->Warning( "jkxQ3Convert: anatomical stormtrooper failed; incomplete owned outputs removed" );
}

static bool JK2AnatomicalGuardReady( ) {
	const char *path = "def/stormtrooper_af_model.def";
	idFileLocal file( fileSystem->OpenFileRead( path ) );
	// The full death set plus walking IK exceeds 16 KiB on a clean export.
	if ( static_cast<idFile *>( file ) == NULL || file->Length( ) <= 0 || file->Length( ) > 64 * 1024 ) {
		return false;
	}
	idList<char> bytes;
	bytes.SetNum( file->Length( ) + 1 );
	if ( file->Read( bytes.Ptr( ), bytes.Num( ) - 1 ) != bytes.Num( ) - 1 ) {
		return false;
	}
	bytes[ bytes.Num( ) - 1 ] = '\0';
	const idStr definition( bytes.Ptr( ) );
	if ( definition.Find( "// JKX anatomical guard profile 2" ) < 0 ) {
		return false;
	}
	idLexer lexer( bytes.Ptr( ), bytes.Num( ) - 1, path,
				   LEXFL_ALLOWPATHNAMES | LEXFL_NOSTRINGCONCAT | LEXFL_NOFATALERRORS );
	idToken token;
	if ( !lexer.ExpectTokenString( "model" ) || !lexer.ReadToken( &token ) || token != "stormtrooper_af_model" ||
		 !lexer.ExpectTokenString( "{" ) ) {
		return false;
	}
	bool hasOffset	  = false;
	bool hasMesh	  = false;
	bool deaths[ 26 ] = { };
	int	 depth		  = 1;
	while ( depth > 0 && lexer.ReadToken( &token ) ) {
		if ( token == "{" ) {
			++depth;
		} else if ( token == "}" ) {
			--depth;
		} else if ( depth == 1 && token == "offset" ) {
			idVec3 offset;
			if ( hasOffset || !lexer.Parse1DMatrix( 3, offset.ToFloatPtr( ) ) ||
				 !offset.Compare( idVec3( 0.0f, 0.0f, 24.0f ), 0.0001f ) ) {
				return false;
			}
			hasOffset = true;
		} else if ( depth == 1 && token == "mesh" ) {
			if ( hasMesh || !lexer.ReadToken( &token ) || token != "models/jk2/stormtrooper_af.md5mesh" ) {
				return false;
			}
			hasMesh = true;
		} else if ( depth == 1 && token == "anim" ) {
			idToken alias;
			idToken animationPath;
			if ( !lexer.ReadToken( &alias ) || !lexer.ReadToken( &animationPath ) ) {
				return false;
			}
			for ( int number = 1; number <= 26; ++number ) {
				const idStr expected = number <= 25 ? va( "death%d", number ) : "death_crouched";
				if ( alias != expected ) {
					continue;
				}
				const idStr output = idStr( "models/jk2/stormtrooper_af_" ) + expected + ".md5anim";
				if ( deaths[ number - 1 ] || animationPath != output ) {
					return false;
				}
				deaths[ number - 1 ] = true;
				break;
			}
		}
	}
	if ( depth != 0 || !hasOffset || !hasMesh || lexer.HadError( ) ) {
		return false;
	}
	// PublishWalkIKDefinition can append the mesh's native walking IK declaration.
	if ( lexer.ReadToken( &token ) &&
		 ( token != "entityDef" || !lexer.ExpectTokenString( "walk_ik/models/jk2/stormtrooper_af.md5mesh" ) ||
		   !lexer.SkipBracedSection( true ) || lexer.ReadToken( &token ) || lexer.HadError( ) ) ) {
		return false;
	}
	for ( int number = 1; number <= 26; ++number ) {
		const idStr alias  = number <= 25 ? va( "death%d", number ) : "death_crouched";
		const idStr output = idStr( "models/jk2/stormtrooper_af_" ) + alias + ".md5anim";
		if ( !deaths[ number - 1 ] || fileSystem->ReadFile( output, NULL ) <= 0 ) {
			return false;
		}
	}
	return fileSystem->ReadFile( "models/jk2/stormtrooper_af.md5mesh", NULL ) > 0;
}

static bool ReadNpcDefinition( assetSet_t &assets, const char *actor, idDict &definition ) {
	assetReference_t	  reference;
	idList<unsigned char> bytes;
	if ( !assets.Find( "ext_data/npcs.cfg", reference ) || !assets.Read( reference, bytes, 512u * 1024u ) ) {
		return false;
	}
	bytes.Append( 0 );
	idLexer lexer;
	lexer.SetFlags( LEXFL_NOERRORS | LEXFL_NOWARNINGS | LEXFL_NOSTRINGCONCAT | LEXFL_NOSTRINGESCAPECHARS );
	if ( !lexer.LoadMemory( reinterpret_cast<const char *>( bytes.Ptr( ) ), bytes.Num( ) - 1, "ext_data/npcs.cfg" ) ) {
		return false;
	}
	idToken name;
	while ( lexer.ReadToken( &name ) && lexer.ExpectTokenString( "{" ) ) {
		if ( name.Icmp( actor ) != 0 ) {
			if ( !lexer.SkipBracedSection( false ) ) {
				return false;
			}
			continue;
		}
		idToken key;
		idVec3	axes = vec3_origin;
		while ( lexer.ReadToken( &key ) && key != "}" ) {
			idToken value;
			if ( !lexer.ReadTokenOnLine( &value ) ) {
				return false;
			}
			NPCScaleFieldSP( axes, key, value );
			if ( NPCStatValid( key, value ) ) {
				definition.Set( key, value );
			}
		}
		definition.SetVector( "profileAxes", axes );
		return key == "}" && !lexer.HadError( ) && definition.GetInt( "health" ) > 0;
	}
	return false;
}

// NPC_ParseParms starts each region at 100 and rejects negative authored probabilities.
static void AppendDismemberProbabilities( idStr &fields, const idDict &npc ) {
	const char *const regions[] = { "dismemberProbHead", "dismemberProbArms", "dismemberProbHands",
									"dismemberProbWaist", "dismemberProbLegs" };
	for ( const char *region : regions ) {
		const int probability = npc.GetInt( region, "100" );
		fields += va( "\"%s\" \"%d\"\n", region, probability >= 0 ? probability : 100 );
	}
}

// Raven's rank_t order determines which squad member becomes commander.
static bool ReadTrooperRank( const char *base, const char *profile, idStr &field ) {
	assetSet_t assets;
	idDict	   npc;
	if ( !OpenSources( base, assets ) || !ReadNpcDefinition( assets, profile, npc ) ) {
		common->Warning( "jkxQ3Convert: could not read trooper profile %s", profile );
		return false;
	}
	const char *npcClass = npc.GetString( "class" );
	if ( idStr::Icmp( npcClass, "stormtrooper" ) && idStr::Icmp( npcClass, "imperial" ) ) {
		return false;
	}
	field = va( "\"npc_type\" \"%s\"\n\"npc_class\" \"%s\"\n", profile, npcClass );
	NPCProfileFields( npc, field, false );
	AppendDismemberProbabilities( field, npc );
	const char *const pitchFields[] = { "headPitchRangeUp", "headPitchRangeDown" };
	for ( const char *key : pitchFields ) {
		if ( npc.FindKey( key ) ) {
			field += va( "\"%s\" \"%d\"\n", key, npc.GetInt( key ) );
		}
	}
	return true;
}

static bool ExportOutcastInfantry( const char *base, bool definitionOnly, idList<idStr> &owned, idStr &definitions ) {
	assetSet_t assets;
	if ( !OpenSources( base, assets ) ) {
		return false;
	}
	idDict models;
	for ( const char *profile : outcastInfantry ) {
		idDict npc;
		if ( !ReadNpcDefinition( assets, profile, npc ) ) {
			common->Warning( "jkxQ3Convert: missing Outcast infantry %s", profile );
			return false;
		}
		const char *actor = npc.GetString( "playerModel" );
		const int	scale = npc.GetInt( "scale", "100" );
		const char *skin  = npc.GetString( "customSkin", "default" );
		const idStr key	  = va( "%s/%s/%d", actor, skin, scale );
		if ( !models.FindKey( key ) ) {
			if ( !idStr::Icmp( key, "stormtrooper/default/100" ) ) {
				models.Set( key, "stormtrooper_af_model" );
			} else {
				const idStr stem	 = idStr( "outcast_" ) + profile;
				const idStr dir		 = idStr( "models/players/" ) + actor;
				const idStr mesh	 = dir + "/model.glm";
				const idStr material = dir + "/model_" + skin + ".skin";
				const char *skeleton = "models/players/_humanoid/_humanoid.gla";
				const idStr path	 = "models/jk2/" + stem + ".md5mesh";
				const float factor	 = scale * 0.01f;
				if ( !definitionOnly ) {
					ExportSkeletal( base, mesh, skeleton, stem, NULL, NULL, material, 0.0f, true, &owned, NULL, NULL,
									NULL, 1, false, NULL, true, false, false, false, false, false, factor );
				}
				idStr model = va( "model %s_model\n{\nmesh %s\noffset ( 0 0 24 )\nchannel torso ( *lower_lumbar "
								  "*Motion )\nchannel legs ( *origin -*lower_lumbar -*Motion )\n",
								  stem.c_str( ), path.c_str( ) );
				if ( ( definitionOnly ? fileSystem->ReadFile( path, NULL ) <= 0 : owned.FindIndex( path ) < 0 ) ||
					 !ExportJK2StormtrooperClips( base, mesh, skeleton, stem, true, owned, model, definitionOnly,
												  factor ) ) {
					return false;
				}
				model += "}\n";
				if ( !BindJK2ActorFootsteps( base, actor, stem, model ) ) {
					return false;
				}
				definitions += model;
				models.Set( key, stem + "_model" );
			}
		}
		const char *model = models.GetString( key );
		definitions += va(
			"entityDef outcast_%s\n{\n\"inherit\" \"stormtrooper\"\n\"npc_type\" \"%s\"\n\"npc_class\" "
			"\"%s\"\n\"model\" \"%s\"\n\"death_af_model\" \"%s\"\n\"health\" \"%d\"\n\"voice_profile\" \"%s\"\n",
			profile, profile, npc.GetString( "class" ), model, model, npc.GetInt( "health" ), npc.GetString( "snd" ) );
		NPCProfileFields( npc, definitions, false );
		AppendDismemberProbabilities( definitions, npc );
		definitions += "}\n";
	}
	definitions += "entityDef outcast_storm_pair\n{\n\"title\" \"jk2\"\n\"spawn_variants\" \"2\"\n}\n"
				   "entityDef outcast_storm_pair_1\n{\n\"inherit\" \"outcast_stormtrooper2\"\n}\n"
				   "entityDef outcast_storm_pair_2\n{\n\"inherit\" \"outcast_stormtrooper\"\n}\n";
	return true;
}

static void ExportJK2ShuttleGuards( const char *base, bool definitionOnly ) {
	idStr rankField;
	if ( !ReadTrooperRank( base, "StormTrooper", rankField ) ) {
		return;
	}

	const char *mesh	 = "models/players/stormtrooper/model.glm";
	const char *skin	 = "models/players/stormtrooper/model_default.skin";
	const char *skeleton = "models/players/_humanoid/_humanoid.gla";
	const char *stem	 = "stormtrooper";
	const idStr output	 = "def/shuttle_guards.def";
	if ( definitionOnly && ( fileSystem->ReadFile( output, NULL ) <= 0 ||
							 fileSystem->ReadFile( "models/jk2/stormtrooper.md5mesh", NULL ) <= 0 ||
							 fileSystem->ReadFile( "models/jk2/e11_world.md5mesh", NULL ) <= 0 ) ) {
		common->Warning( "jkxQ3Convert: missing shuttle guard bundle for declaration refresh" );
		return;
	}
	if ( ( !definitionOnly && fileSystem->ReadFile( output, NULL ) >= 0 ) ||
		 fileSystem->ReadFile( output + ".pending", NULL ) >= 0 ) {
		common->Warning( "jkxQ3Convert: JK2 shuttle guard bundle already exists" );
		return;
	}

	if ( fileSystem->ReadFile( "def/e11_effects.def", NULL ) <= 0 ) {
		ExportJK2E11Effects( base );
		if ( fileSystem->ReadFile( "def/e11_effects.def", NULL ) <= 0 ) {
			return;
		}
	}
	if ( fileSystem->ReadFile( "af/jk2_humanoid.af", NULL ) <= 0 ) {
		ExportJK2HumanoidAF( base );
		if ( fileSystem->ReadFile( "af/jk2_humanoid.af", NULL ) <= 0 ) {
			return;
		}
	}
	if ( fileSystem->ReadFile( "def/stormtrooper_af_model.def", NULL ) <= 0 ) {
		ExportJK2AnatomicalStormtrooper( base );
	}
	if ( !JK2AnatomicalGuardReady( ) ) {
		common->Warning(
			"jkxQ3Convert: anatomical guard bundle is stale or incomplete; refresh its owned outputs first" );
		return;
	}
	idList<idStr> owned;
	idVec3				 muzzle = vec3_origin;
	skeletalAttachment_t rifle = { "*r_hand", idStr( ), vec3_origin, ang_zero };
	ExportSkeletal( base, mesh, skeleton, definitionOnly ? NULL : stem, NULL, NULL, skin, 0.0f, true, &owned, &rifle );
	bool success = definitionOnly ? rifle.joint.Length( ) != 0 : owned.Num( ) > 0;
	if ( success ) {
		const int beforeRifle = owned.Num( );
		muzzle.x			  = idMath::INFINITY;
		ExportSkeletal( base, "models/weapons2/blaster_r/blaster_w.glm", "*default",
						definitionOnly ? NULL : "e11_world", NULL, NULL, "-", 0.0f, false, &owned, NULL, NULL, NULL, 1,
						false, &muzzle );
		success = definitionOnly ? muzzle.x != idMath::INFINITY : owned.Num( ) > beforeRifle;
	}
	idStr definitions = "model stormtrooper_model\n{\nmesh models/jk2/stormtrooper.md5mesh\n"
						"channel torso ( *lower_lumbar *Motion )\nchannel legs ( *origin -*lower_lumbar -*Motion )\n";
	success =
		success && ExportJK2StormtrooperClips( base, mesh, skeleton, stem, false, owned, definitions, definitionOnly );
	// Raven's default hfov is 90 degrees on each side. The SDK takes the full angle.
	definitions += "}\nentityDef stormtrooper\n{\n\"inherit\" \"humanoid_death\"\n";
	definitions += rankField;
	definitions +=
		"\"spawnclass\" \"jkxStormtrooper\"\n\"voice_profile\" \"stormtrooper\"\n"
		"\"snd_footstep\" \"footstep_clank\"\n"
		"\"model\" \"stormtrooper_af_model\"\n\"health\" \"30\"\n\"team\" \"1\"\n"
		"\"fov\" \"180\"\n"
		"\"use_aas\" \"aas32\"\n\"mins\" \"-16 -16 0\"\n\"maxs\" \"16 16 64\"\n"
		"\"action_rangedAttack\" \"1\"\n\"action_rangedAttack_anim\" \"ranged_attack\"\n"
		"\"action_rangedAttack_rate\" \"0.8\"\n\"action_rangedAttack_overrideLegs\" \"0\"\n"
		"\"def_attack_e11\" \"projectile_e11_guard\"\n\"attack_e11_accuracy\" \"1\"\n"
		"\"painThreshold\" \"1\"\n\"def_attach_e11\" \"e11_held\"\n"
		"\"crouch_weapon_spine\" \"1\"\n"
		"\"e11_drop\" \"1\"\n"
		"\"death_af_model\" \"stormtrooper_af_model\"\n"
		"\"snd_pain_small\" \"shuttle_guard_pain25\"\n"
		"\"snd_pain_medium\" \"shuttle_guard_pain50\"\n"
		"\"snd_pain_large\" \"shuttle_guard_pain75\"\n"
		"\"snd_pain_huge\" \"shuttle_guard_pain100\"\n"
		"\"snd_death\" \"shuttle_guard_death\"\n}\n"
		"entityDef projectile_e11_guard\n{\n\"inherit\" \"e11_player_projectile\"\n"
		"\"snd_attack\" \"e11_player_fire\"\n\"snd_attack_alt\" \"e11_player_alt_fire\"\n"
		"\"death_only_player_impulse\" \"1\"\n"
		"\"def_damage\" \"damage_e11_guard\"\n\"velocity\" \"1150 0 0\"\n"
		"\"impact_gib\" \"0\"\n"
		"\"push\" \"300\"\n}\n"
		"entityDef damage_e11_guard\n{\n\"inherit\" \"damage_blaster\"\n"
		"\"damage\" \"12\"\n\"knockback\" \"0\"\n\"noDifficultyScale\" \"1\"\n\"noDynamicProtection\" \"1\"\n}\n";
	definitions += "model e11_world_model\n{\nmesh models/jk2/e11_world.md5mesh\n}\n"
				   "entityDef e11_held\n{\n\"spawnclass\" \"idAnimatedEntity\"\n"
				   "\"model\" \"e11_world_model\"\n"
				   "\"noclipmodel\" \"1\"\n\"remove\" \"1\"\n\"weapon_attachment\" \"1\"\n";
	definitions += va( "\"joint\" \"%s\"\n\"joint_local_offset\" \"%.9g %.9g %.9g\"\n"
					   "\"angles\" \"%.9g %.9g %.9g\"\n"
					   "\"muzzle_attack\" \"e11\"\n\"muzzle_offset\" \"%.9g %.9g %.9g\"\n}\n",
					   rifle.joint.c_str( ), double( rifle.offset.x ), double( rifle.offset.y ),
					   double( rifle.offset.z ), double( rifle.angles.pitch ), double( rifle.angles.yaw ),
					   double( rifle.angles.roll ), double( muzzle.x ), double( muzzle.y ), double( muzzle.z ) );
	if ( success && BindJK2ActorFootsteps( base, "stormtrooper", stem, definitions ) &&
		 ( ( definitionOnly && fileSystem->ReadFile( "models/jk2/outcast_swamptrooper.md5mesh", NULL ) <= 0 ) ||
		   ExportOutcastInfantry( base, definitionOnly, owned, definitions ) ) &&
		 ( definitionOnly || ExportJK2ShuttleGuardVoices( base, owned ) ) &&
		 PublishWalkIKDefinition( output, definitions ) ) {
		common->Printf( "jkxQ3Convert: exported JK2 shuttle guard skeletal assets and voice cues\n" );
		return;
	}
	for ( int i = 0; i < owned.Num( ); ++i ) {
		fileSystem->RemoveFileChecked( owned[ i ] );
	}
	common->Warning( "jkxQ3Convert: JK2 shuttle guard export failed; incomplete owned outputs removed" );
}

static void ExportJK2TurretEffects( const char *base );

static idStr CeilingTurretDefinition( const skeletalAttachment_t &muzzle ) {
	idStr		 definition = "model base_ceiling_turret_model\n{\nmesh models/jk2/base_ceiling_turret.md5mesh\n"
							  "anim idle models/jk2/base_ceiling_turret_idle.md5anim\n}\n"
							  "entityDef ceiling_turret\n{\n\"spawnclass\" \"jkxCeilingTurret\"\n"
							  "\"model\" \"base_ceiling_turret_model\"\n\"mins\" \"-10 -10 -30\"\n\"maxs\" \"10 10 0\"\n"
							  "\"def_projectile\" \"ceiling_turret_projectile\"\n\"health\" \"100\"\n"
							  "\"turret_damaged_model\" \"models/jk2/base_ceiling_turret_damage.lwo\"\n"
							  "\"snd_startup\" \"ceiling_turret_startup\"\n\"snd_shutdown\" \"ceiling_turret_shutdown\"\n"
							  "\"snd_ping\" \"ceiling_turret_ping\"\n\"snd_move\" \"ceiling_turret_move\"\n"
							  "\"def_turret_splash\" \"ceiling_turret_splash\"\n";
	const idVec3 forward	= -muzzle.angles.ToMat3( )[ 0 ];
	char		 tag[ 512 ];
	idStr::snPrintf( tag, sizeof( tag ),
					 "\"turret_muzzle_joint\" \"%s\"\n\"turret_muzzle_offset\" \"%.9g %.9g "
					 "%.9g\"\n\"turret_muzzle_direction\" \"%s\"\n}\n",
					 muzzle.joint.c_str( ), muzzle.offset.x, muzzle.offset.y, muzzle.offset.z, forward.ToString( 9 ) );
	definition += tag;
	definition += "entityDef ceiling_turret_projectile\n{\n\"inherit\" "
				  "\"ceiling_retail_projectile\"\n\"shield_reflectable\" \"1\"\n"
				  "\"def_damage\" \"ceiling_turret_damage\"\n\"velocity\" \"1100 0 0\"\n"
				  "\"mins\" \"-1.5 -1.5 -1.5\"\n\"maxs\" \"1.5 1.5 1.5\"\n"
				  "\"fuse\" \"10\"\n\"detonate_on_fuse\" \"0\"\n\"clipmask_rendermodel\" \"0\"\n\"impact_gib\" "
				  "\"0\"\n\"push\" \"0\"\n}\n"
				  "entityDef ceiling_turret_damage\n{\n\"inherit\" \"damage_blaster\"\n"
				  "\"damage\" \"5\"\n\"knockback\" \"0\"\n\"noDifficultyScale\" \"1\"\n\"noDynamicProtection\" "
				  "\"1\"\n\"scaleEntityDamage\" \"1\"\n\"filter_heavy\" \"1\"\n}\n"
				  "entityDef ceiling_turret_splash\n{\n\"damage\" \"10\"\n\"radius\" \"25\"\n"
				  "\"push\" \"0\"\n\"knockback\" \"0\"\n\"noDifficultyScale\" \"1\"\n"
				  "\"noDynamicProtection\" \"1\"\n\"scaleEntityDamage\" \"1\"\n}\n";
	return definition;
}

static void ExportJK2BaseCeilingTurret( const char *base, bool definitionOnly ) {
	if ( fileSystem->ReadFile( "def/turret_effects.def", NULL ) <= 0 ) {
		ExportJK2TurretEffects( base );
		if ( fileSystem->ReadFile( "def/turret_effects.def", NULL ) <= 0 ) {
			return;
		}
	}
	const char *const mesh		 = "models/map_objects/imp_mine/turret_canon.glm";
	const char *const skeleton	 = "models/map_objects/imp_mine/turret_cannon.gla";
	const char *const stem		 = "base_ceiling_turret";
	const char *const damaged	 = "base_ceiling_turret_damage";
	const char *const glowShader = "models/map_objects/imp_mine/turret_cannon_base";
	const idStr		  descriptor = "def/base_ceiling_turret.def";
	assetSet_t		  assets;
	if ( !OpenSources( base, assets ) ) {
		return;
	}
	const bool			 installed = InstalledCampaignEffects( assets );
	skeletalAttachment_t muzzle	   = { };
	muzzle.tagName				   = "*flash03";
	if ( definitionOnly || installed ) {
		assetReference_t	 reference;
		idList<byte>		 meshBytes;
		idList<byte>		 skeletonBytes;
		glmView_t			 meshView;
		glaView_t			 skeletonView;
		if ( !assets.Find( mesh, reference ) || !assets.Read( reference, meshBytes, 32u * 1024u * 1024u ) ||
			 !assets.Find( skeleton, reference ) || !assets.Read( reference, skeletonBytes, 32u * 1024u * 1024u ) ||
			 !skeletonView.Open( skeletonBytes.Ptr( ), skeletonBytes.Num( ) ) ||
			 !meshView.Open( meshBytes.Ptr( ), meshBytes.Num( ), skeletonView ) ||
			 !ReadSkeletalAttachment( meshView, skeletonView, muzzle ) ) {
			common->Warning( "jkxQ3Convert: could not resolve ceiling turret muzzle" );
			return;
		}
	}
	if ( definitionOnly ) {
		const idStr definition = CeilingTurretDefinition( muzzle );
		if ( PublishGeneratedFile( descriptor, definition.c_str( ), definition.Length( ) ) ) {
			common->Printf( "jkxQ3Convert: refreshed ceiling turret definition\n" );
		}
		return;
	}
	if ( fileSystem->ReadFile( descriptor, NULL ) >= 0 || fileSystem->ReadFile( descriptor + ".pending", NULL ) >= 0 ) {
		common->Warning( "jkxQ3Convert: JK2 ceiling turret bundle already exists" );
		return;
	}
	idList<idStr>		 owned;
	if ( !installed ) {
		ExportSkeletal( base, mesh, skeleton, stem, NULL, NULL, "-", 0.0f, false, &owned, &muzzle, NULL, glowShader );
	}
	bool success = installed || owned.Num( ) > 0;
	// The legacy entity requests 24 Hz, while the map turret uses Ghoul2's 20 Hz pose.
	const int idle[ 3 ] = { 0, 1, 24 };
	if ( success ) {
		const int before = owned.Num( );
		ExportSkeletal( base, mesh, skeleton, "base_ceiling_turret_idle", idle, NULL, NULL, 0.0f, false, &owned );
		success = owned.Num( ) > before;
	}
	if ( success && !installed ) {
		success = ExportStaticMd3( base, "models/map_objects/imp_mine/turret_damage.md3", damaged, &owned, glowShader );
	}
	const char *const sourceSounds[] = { "sound/chars/turret/startup.mp3", "sound/chars/turret/shutdown.mp3",
										 "sound/chars/turret/ping.mp3", "sound/chars/turret/move.wav" };
	idStr			  outputSounds[ 4 ];
	uint64_t outputBudget = 4u * 1024u * 1024u;
	uint64_t workBudget	  = bspSettings_t( ).maximumReferences;
	for ( int i = 0; i < 4 && success; ++i ) {
		assetReference_t reference;
		success =
			ResolveIcarusSound( assets, sourceSounds[ i ], reference ) &&
			BindRetailSound( assets, reference, outputSounds[ i ], owned, 1024u * 1024u, &outputBudget, &workBudget );
	}
	if ( success ) {
		const idStr definition = CeilingTurretDefinition( muzzle );
		const idStr soundShader = "ceiling_turret_startup\n{\n" + outputSounds[ 0 ] +
								  "\n}\n"
								  "ceiling_turret_shutdown\n{\n" +
								  outputSounds[ 1 ] +
								  "\n}\n"
								  "ceiling_turret_ping\n{\n" +
								  outputSounds[ 2 ] +
								  "\n}\n"
								  "ceiling_turret_move\n{\nlooping\nnoRandomStart\n" +
								  outputSounds[ 3 ] + "\n}\n";
		const idStr soundDecl = "sound/ceiling_turret.sndshd";
		if ( PublishGeneratedFile( soundDecl, soundShader.c_str( ), soundShader.Length( ) ) ) {
			owned.Append( soundDecl );
			if ( PublishGeneratedFile( descriptor, definition.c_str( ), definition.Length( ) ) ) {
				common->Printf(
					"jkxQ3Convert: exported JK2 Base ceiling turret mesh, muzzle, damage model and sounds\n" );
				return;
			}
		}
	}
	for ( int i = 0; i < owned.Num( ); ++i ) {
		fileSystem->RemoveFileChecked( owned[ i ] );
	}
	common->Warning( "jkxQ3Convert: JK2 Base ceiling turret export failed; incomplete owned outputs removed" );
}

#include "Q3ArenaNPC.inl"
#include "Q3Turret.inl"
#include "Q3RackMedia.inl"

// The encounter plays the same graph as a map dustFall runner, even on a
// map with no placed runner. Leave file ownership with the campaign export.
bool BobaDustGraph( assetSet_t &assets, idStr &output ) {
	uint64_t	  work = bspSettings_t( ).maximumReferences;
	runnerStage_t stages[ 6 ];
	int			  count = 0;
	if ( !ReadRunnerGraph( assets, "effects/chunks/dustFall.efx", stages, count, work ) || count != 3 ) {
		return false;
	}
	const char *const source[] = { "gfx/effects/alpha_smoke", "gfx/misc/dotfill_a", "sound/effects/fallingrocks.mp3" };
	const char *const material[] = { "jk3/env/alpha_smoke", "jk3/env/dotfill_a", "jk3/boba_dust" };
	output						 = "effect effects/jk3/chunks/dustfall\n{\nsize 256\n";
	for ( int i = 0; i < count; ++i ) {
		const runnerStage_t &stage = stages[ i ];
		if ( stage.refCount != 1 || stage.refs[ 0 ].Icmp( source[ i ] ) || stage.sound != ( i == 2 ) ) {
			return false;
		}
		RunnerParticle( output, stage, i, material[ i ], false );
	}
	output += "}\n";
	return true;
}

#include "Q3Deployables.inl"
#include "Q3WeatherMedia.inl"

static void ExportJK2CrystalBreak( const char *base ) {
	const idStr effectPath = "effects/jk2/base_crystal_break.fx";
	if ( fileSystem->ReadFile( effectPath, NULL ) >= 0 ) {
		common->Warning( "jkxQ3Convert: JK2 crystal break bundle already exists" );
		return;
	}
	assetSet_t assets;
	if ( !OpenSources( base, assets ) ) {
		return;
	}
	idList<idStr>	  owned;
	const char *const soundInputs[]	 = { "sound/weapons/explosions/glassbreak1.wav",
										 "sound/weapons/explosions/cargoexplode.wav" };
	idStr			  soundOutputs[ 2 ];
	uint64_t		  outputBudget	 = 512u * 1024u;
	uint64_t		  workBudget	 = bspSettings_t( ).maximumReferences;
	bool			  success		 = true;
	for ( int i = 0; i < 2 && success; ++i ) {
		assetReference_t reference;
		success =
			assets.Find( soundInputs[ i ], reference ) &&
			BindRetailSound( assets, reference, soundOutputs[ i ], owned, 128u * 1024u, &outputBudget, &workBudget );
	}
	const char *const imageInputs[]	 = { "gfx/misc/small_glass1.jpg", "gfx/misc/small_glass2.jpg" };
	idStr			  imageOutputs[] = { "textures/jk2/crystal_glass1.jpg", "textures/jk2/crystal_glass2.jpg" };
	for ( int i = 0; i < 2 && success; ++i ) {
		idStr				 &output = imageOutputs[ i ];
		assetReference_t	  reference;
		idList<byte>		  bytes;
		idList<byte>		  pixels;
		int					  width;
		int					  height;
		imageDecodeSettings_t limits;
		limits.memoryLimit		= 256u * 1024u;
		limits.maximumDimension = 128;
		limits.maximumPixels	= 128u * 128u;
		imageDecodeDiagnostic_t diagnostic;
		success = fileSystem->ReadFile( output, NULL ) < 0 && fileSystem->ReadFile( output + ".pending", NULL ) < 0 &&
				  assets.Find( imageInputs[ i ], reference ) && assets.Read( reference, bytes, 16u * 1024u ) &&
				  R_DecodeJpegMemory( bytes.Ptr( ), bytes.Num( ), pixels, width, height, limits, diagnostic ) &&
				  PublishOwnedImage( reference, bytes, output, "", owned );
	}
	const idStr materialPath = "materials/jk2/base_crystal_break.mtr";
	const idStr materials	 = "jkx/crystal/glass1\n{\ntranslucent\nnoShadows\ntwoSided\n{\nblend add\n"
							   "map " +
							   imageOutputs[ 0 ] +
							   "\nclamp\nvertexColor\n}\n}\n"
							   "jkx/crystal/glass2\n{\ntranslucent\nnoShadows\ntwoSided\n{\nblend add\n"
							   "map " +
							   imageOutputs[ 1 ] + "\nclamp\nvertexColor\n}\n}\n";
	const idStr effect = "effect effects/jk2/base_crystal_break\n{\n"
						 "sound \"glass\"\n{\nsoundShader \"" +
						 soundOutputs[ 0 ] +
						 "\"\n}\n"
						 "sound \"cargo\"\n{\nsoundShader \"" +
						 soundOutputs[ 1 ] +
						 "\"\n}\n"
						 "spawner \"glass1\"\n{\ncount 1,1\nsprite\n{\nduration 0.25,0.40\nblend add\n"
						 "material \"jkx/crystal/glass1\"\nstart { size { point 12,12 } fade { point 0.5 } }\n"
						 "motion { size { envelope linear } fade { envelope linear } }\n"
						 "end { size { point 27,27 } fade { point 0 } }\n}\n}\n"
						 "spawner \"glass2\"\n{\ncount 1,1\nsprite\n{\nduration 0.35,0.55\nblend add\n"
						 "material \"jkx/crystal/glass2\"\nstart { size { point 6,6 } fade { point 0.5 } }\n"
						 "motion { size { envelope linear } fade { envelope linear } }\n"
						 "end { size { point 20,20 } fade { point 0 } }\n}\n}\n}\n";
	if ( success && fileSystem->ReadFile( materialPath, NULL ) < 0 &&
		 fileSystem->ReadFile( materialPath + ".pending", NULL ) < 0 &&
		 fileSystem->ReadFile( effectPath + ".pending", NULL ) < 0 &&
		 PublishGeneratedFile( materialPath, materials.c_str( ), materials.Length( ) ) ) {
		owned.Append( materialPath );
		if ( PublishGeneratedFile( effectPath, effect.c_str( ), effect.Length( ) ) ) {
			common->Printf( "jkxQ3Convert: exported authored JK2 crystal break audio and native glass sprites\n" );
			return;
		}
	}
	for ( int i = 0; i < owned.Num( ); ++i ) {
		fileSystem->RemoveFileChecked( owned[ i ] );
	}
	common->Warning( "jkxQ3Convert: JK2 crystal break effect export failed" );
}

static void ExportJK2BaseTubeEffects( const char *base ) {
	const idStr image		= "textures/jk2/base_tube_flare.jpg";
	const idStr material	= "materials/jk2/base_tubes.mtr";
	const idStr outputs[]	= { image,
								material,
								"effects/jk2/base_tube1.fx",
								"effects/jk2/base_tube2.fx",
								"effects/jk2/base_tube3.fx",
								"effects/jk2/base_tube_burst.fx" };
	const int	outputCount = sizeof( outputs ) / sizeof( outputs[ 0 ] );
	for ( int i = 0; i < outputCount; ++i ) {
		if ( fileSystem->ReadFile( outputs[ i ], NULL ) >= 0 ||
			 fileSystem->ReadFile( outputs[ i ] + ".pending", NULL ) >= 0 ) {
			common->Warning( "jkxQ3Convert: tube effect bundle output already exists" );
			return;
		}
	}
	assetSet_t			  assets;
	assetReference_t	  source;
	idList<unsigned char> bytes;
	if ( !OpenSources( base, assets ) || !assets.Find( "gfx/effects/whiteflare.jpg", source ) ||
		 !assets.Read( source, bytes, 1024u * 1024u ) ) {
		common->Warning( "jkxQ3Convert: missing retail tube flare image" );
		return;
	}
	idStr		binding		 = image;
	const int	firstOutput	 = ReuseRetailImage( source, bytes, binding ) ? 1 : 0;
	const idStr materialText = "jkx/tubes/flare\n{\ntranslucent\nnoShadows\ntwoSided\n"
							   "{\nblend add\nmap " +
							   binding + "\nclamp\nvertexColor\n}\n}\n";
	// Retain the authored line extents and four offsets. Native linear envelopes
	// approximate Raven's wave animation.
	const int starts[]			= { 0, -8, -18 };
	const int lengths[]			= { 50, 66, 86 };
	const int offsets[ 4 ][ 2 ] = { { 8, 0 }, { -8, 0 }, { 0, -8 }, { 0, 8 } };
	idStr	  effectTexts[ 3 ];
	for ( int i = 0; i < 3; ++i ) {
		idStr	   &effectText = effectTexts[ i ];
		const char *tint = i == 0 ? "1,1,1" : "0.35,0.8,1";
		effectText += va( "effect effects/jk2/base_tube%d\n{\nsize 128\n", i + 1 );
		for ( int j = 0; j < 4; ++j ) {
			const int y = offsets[ j ][ 0 ];
			const int z = offsets[ j ][ 1 ];
			effectText += va( "spawner \"line%d\" { count 1,1\n"
							  "line { duration 0.5,0.5 blend add material \"jkx/tubes/flare\"\n"
							  "start { position { point %d,%d,%d } length { point %d,0,0 } size { point %d }"
							  " tint { point %s } fade { point 0.8 } }\n"
							  "motion { fade { envelope linear } } end { fade { point 0.25 } }\n}\n}\n",
							  j, starts[ i ], y, z, lengths[ i ], i + 2, tint );
			const int center = starts[ i ] + lengths[ i ] / 2;
			effectText +=
				va( "spawner \"flare%d\" { count 1,1\n"
					"sprite { duration 0.5,0.5 blend add material \"jkx/tubes/flare\"\n"
					"start { position { point %d,%d,%d } size { point %d,%d } tint { point %s } fade { point 0.8 } }\n"
					"motion { fade { envelope linear } } end { fade { point 0.25 } }\n}\n}\n",
					j, center, y, z, 6 + i * 4, 6 + i * 4, tint );
		}
		effectText += "}\n";
	}
	static const char burstText[] =
		"effect effects/jk2/base_tube_burst\n{\nsize 448\n"
		"spawner \"trails\" { count 30,30\n"
		"line { duration 1,1.5 blend add material \"jkx/tubes/flare\" gravity 0.19,0.57\n"
		"start { velocity { box 180,-80,-80,350,80,80 } length { box 9,0,0,14,0,0 }"
		" size { box 0.5,1 } tint { point 0.5,0.65,1 } fade { point 0.8 } }\n"
		"motion { size { envelope linear } length { envelope linear } fade { envelope linear } }\n"
		"end { length { point 1,0,0 } size { point 0.2 } fade { point 0 } }\n}\n}\n"
		"spawner \"flare\" { count 6,6\n"
		"sprite { duration 0.15,0.3 blend add material \"jkx/tubes/flare\"\n"
		"start { velocity { box 40,-35,-35,100,35,35 } size { box 4,4,8,8 }"
		" tint { point 0.35,0.8,1 } fade { point 0.8 } }\n"
		"motion { fade { envelope linear } } end { fade { point 0 } }\n}\n}\n}\n";
	const void *data[]	= { bytes.Ptr( ),
							materialText.c_str( ),
							effectTexts[ 0 ].c_str( ),
							effectTexts[ 1 ].c_str( ),
							effectTexts[ 2 ].c_str( ),
							burstText };
	const int	sizes[] = { bytes.Num( ),
							materialText.Length( ),
							effectTexts[ 0 ].Length( ),
							effectTexts[ 1 ].Length( ),
							effectTexts[ 2 ].Length( ),
							sizeof( burstText ) - 1 };
	int			written = firstOutput;
	while ( written < outputCount && PublishGeneratedFile( outputs[ written ], data[ written ], sizes[ written ] ) ) {
		++written;
	}
	bool valid = written == outputCount && DeclManager_RegisterFile( material, DECL_MATERIAL );
	for ( int i = 2; valid && i < outputCount; ++i ) {
		idStr name = outputs[ i ];
		name.StripFileExtension( );
		const idDecl *decl = DeclManager_RegisterFile( outputs[ i ], DECL_EFFECT )
								 ? declManager->FindType( DECL_EFFECT, name, false )
								 : NULL;
		valid = decl != NULL && decl->GetState( ) != DS_DEFAULTED;
	}
	if ( !valid ) {
		for ( int i = firstOutput; i < written; ++i ) {
			fileSystem->RemoveFileChecked( outputs[ i ] );
		}
		common->Warning( "jkxQ3Convert: cannot publish native tube effect bundle" );
		return;
	}
	common->Printf( "jkxQ3Convert: exported three native JK2 Base tube stages and spark burst\n" );
}

static void ExportJK2PostFuelJets( const char *base ) {
	const idStr material	= "materials/jk2/post_fuel_jet.mtr";
	const idStr effect		= "effects/jk2/post_fuel_jet.fx";
	const idStr largeEffect = "effects/jk2/post_fuel_jet_large.fx";
	const idStr outputs[]	= { "textures/jk2/post_fire2.jpg",
								"textures/jk2/post_fire3.jpg",
								"textures/jk2/post_fire4.jpg",
								material,
								effect,
								largeEffect };
	for ( int i = 0; i < 6; ++i ) {
		if ( fileSystem->ReadFile( outputs[ i ], NULL ) >= 0 ||
			 fileSystem->ReadFile( outputs[ i ] + ".pending", NULL ) >= 0 ) {
			common->Warning( "jkxQ3Convert: fuel jet bundle output already exists" );
			return;
		}
	}
	assetSet_t assets;
	if ( !OpenSources( base, assets ) ) {
		return;
	}
	idStr materialText;
	idStr effectText[ 2 ] = {
		"effect effects/jk2/post_fuel_jet\n{\nsize 96\n",
		"effect effects/jk2/post_fuel_jet_large\n{\nsize 128\n",
	};
	idStrList owned;
	int written = 0;
	for ( ; written < 3; ++written ) {
		const int			  frame = written + 2;
		assetReference_t	  source;
		idList<unsigned char> bytes;
		idStr				  image = outputs[ written ];
		if ( !assets.Find( va( "gfx/effects/fire%d.jpg", frame ), source ) ||
			 !assets.Read( source, bytes, 1024u * 1024u ) || !PublishOwnedImage( source, bytes, image, "", owned ) ) {
			break;
		}
		materialText += va( "jkx/fuel/fire%d\n{\ntranslucent\nnoShadows\ntwoSided\n"
							"{\nblend add\nmap %s\nclamp\nvertexColor\n}\n}\n",
							frame, image.c_str( ) );
		for ( int profile = 0; profile < 2; ++profile ) {
			const bool	large	= profile == 1;
			const int	count	= large ? ( written == 0 ? 34 : 33 ) : ( written == 0 ? 29 : 28 );
			const char *life	= large ? "0.4,0.4" : "0.1,0.15";
			const char *endSize = large ? "8,8,20,20" : "6,6,10,10";
			effectText[ profile ] +=
				va( "emitter \"jet%d\" { duration 0.6,0.6 count %d,%d\n"
					"sprite { duration %s blend add material \"jkx/fuel/fire%d\"\n"
					"start { position { box -1,-1,-1,1,1,1 } velocity { box 120,-10,-10,190,10,10 } "
					"size { box 2,2,3,3 } tint { line 0,0,0.7333,0.1255,0.1255,1 } fade { point 1 } }\n"
					"motion { size { envelope linear } tint { envelope linear } fade { envelope linear } }\n"
					"end { size { box %s } tint { line 1,1,1,0.9569,0.702,0.4667 } fade { point 0 } }\n"
					"}\n}\n",
					frame, count, count, life, frame, endSize );
		}
	}
	if ( written == 3 && PublishGeneratedFile( material, materialText.c_str( ), materialText.Length( ) ) ) {
		++written;
		for ( int profile = 0; profile < 2; ++profile ) {
			effectText[ profile ] += "}\n";
			if ( !PublishGeneratedFile( outputs[ written ], effectText[ profile ].c_str( ),
										effectText[ profile ].Length( ) ) ) {
				break;
			}
			++written;
		}
	}
	if ( written == 6 && DeclManager_RegisterFile( material, DECL_MATERIAL ) &&
		 DeclManager_RegisterFile( effect, DECL_EFFECT ) && DeclManager_RegisterFile( largeEffect, DECL_EFFECT ) &&
		 declManager->FindType( DECL_EFFECT, "effects/jk2/post_fuel_jet", false ) != NULL &&
		 declManager->FindType( DECL_EFFECT, "effects/jk2/post_fuel_jet_large", false ) != NULL ) {
		common->Printf( "jkxQ3Convert: exported native small and large Post fuel jet effects\n" );
		return;
	}
	for ( int i = 0; i < owned.Num( ); ++i ) {
		fileSystem->RemoveFileChecked( owned[ i ] );
	}
	for ( int i = 3; i < written; ++i ) {
		fileSystem->RemoveFileChecked( outputs[ i ] );
	}
	common->Warning( "jkxQ3Convert: cannot publish Post fuel jet bundle" );
}

static void ExportJK2PostFuelSmoke( const char *base ) {
	const idStr				 material  = "materials/jk2/post_fuel_smoke.mtr";
	const idStr				 effect	   = "effects/jk2/post_fuel_smoke.fx";
	const idStr				 outputs[] = { "textures/jk2/post_fuel_smoke_1.tga", "textures/jk2/post_fuel_smoke_2.tga",
										   "textures/jk2/post_fuel_smoke_3.tga", material, effect };
	static const char *const sourceImages[] = { "gfx/effects/alpha_smoke.tga", "gfx/effects/alpha_smoke2.tga",
												"gfx/effects/black_smoke2.tga" };
	constexpr int			 imageCount		= 3;
	constexpr int			 outputCount	= imageCount + 2;
	for ( int i = 0; i < outputCount; ++i ) {
		if ( fileSystem->ReadFile( outputs[ i ], NULL ) >= 0 ||
			 fileSystem->ReadFile( outputs[ i ] + ".pending", NULL ) >= 0 ) {
			common->Warning( "jkxQ3Convert: Post fuel smoke bundle output already exists" );
			return;
		}
	}
	assetSet_t			  assets;
	idList<byte>		  images[ imageCount ];
	idStr				  bindings[ imageCount ];
	bool				  borrowed[ imageCount ];
	if ( !OpenSources( base, assets ) ) {
		common->Warning( "jkxQ3Convert: cannot open retail Post fuel smoke sources" );
		return;
	}
	for ( int i = 0; i < imageCount; ++i ) {
		assetReference_t source;
		if ( !assets.Find( sourceImages[ i ], source ) || !assets.Read( source, images[ i ], 1024u * 1024u ) ) {
			common->Warning( "jkxQ3Convert: missing retail Post fuel smoke image '%s'", sourceImages[ i ] );
			return;
		}
		bindings[ i ] = outputs[ i ];
		borrowed[ i ] = ReuseRetailImage( source, images[ i ], bindings[ i ] );
	}
	idStr materialText;
	idStr effectText = "effect effects/jk2/post_fuel_smoke\n{\nsize 512\n";
	for ( int i = 0; i < imageCount; ++i ) {
		const idStr name = va( "jkx/post/fuel_smoke_%d", i + 1 );
		materialText += va( "%s\n{\ntranslucent\nnoShadows\ntwoSided\n"
							"{\nblend blend\nmap %s\nclamp\nvertexColor\n}\n}\n",
							name.c_str( ), bindings[ i ].c_str( ) );
		// Both source aim vectors are (4,-28,-4). Approximate world-up drift in that local basis.
		// Separate emitters use each source texture. Lower alpha offsets three fixed sprites per pulse.
		effectText += va( "emitter \"smoke_%d\" { duration 0.2,0.2 count 1,1\n"
						  "sprite { duration 5,6.5 material \"%s\"\n"
						  "start { position { box 0,-32,-32,8,32,32 } velocity { box -19,-12,40,5,12,64 } "
						  "acceleration { box -4,-2,10,0,2,18 } rotate { box 0,1 } "
						  "size { box 2,2,3,3 } fade { point 0.67 } "
						  "tint { box 0.1529,0.1529,0.1529,0.4667,0.4706,0.3804 } }\n"
						  "motion { size { envelope linear } fade { envelope linear } tint { envelope linear } }\n"
						  "end { size { box 80,80,90,90 } fade { point 0 } "
						  "tint { box 0.8549,0.8902,0.9137,1,1,1 } }\n}\n}\n",
						  i + 1, name.c_str( ) );
	}
	effectText += "}\n";
	const void *data[]	  = { images[ 0 ].Ptr( ), images[ 1 ].Ptr( ), images[ 2 ].Ptr( ), materialText.c_str( ),
							  effectText.c_str( ) };
	const int	lengths[] = { images[ 0 ].Num( ), images[ 1 ].Num( ), images[ 2 ].Num( ), materialText.Length( ),
							  effectText.Length( ) };
	int			written	  = 0;
	for ( ; written < outputCount; ++written ) {
		if ( written < imageCount && borrowed[ written ] ) {
			continue;
		}
		if ( !PublishGeneratedFile( outputs[ written ], data[ written ], lengths[ written ] ) ) {
			break;
		}
	}
	if ( written == outputCount && DeclManager_RegisterFile( material, DECL_MATERIAL ) &&
		 DeclManager_RegisterFile( effect, DECL_EFFECT ) &&
		 declManager->FindType( DECL_EFFECT, "effects/jk2/post_fuel_smoke", false ) != NULL ) {
		common->Printf( "jkxQ3Convert: exported native Post fuel smoke effect\n" );
		return;
	}
	for ( int i = 0; i < written; ++i ) {
		if ( i >= imageCount || !borrowed[ i ] ) {
			fileSystem->RemoveFileChecked( outputs[ i ] );
		}
	}
	common->Warning( "jkxQ3Convert: cannot publish Post fuel smoke bundle" );
}

static void ExportJK2PostGeneratorTrail( const char *base ) {
	const idStr effect = "effects/jk2/post_generator_trail.fx";
	const char	payload[] = "effect effects/jk2/post_generator_trail\n{\nsize 512\n"
							"spawner \"fireball\" { count 1,1 sprite { duration 0.8,1.4 blend add "
							"material \"jkx/post/hall_trail_1\" "
							"start { position { box -10,-10,-10,10,10,10 } velocity { box 0,0,0,20,0,0 } "
							"rotate { box 0,1 } size { line 25,25,30,30 } fade { line 0.7,1 } } "
							"motion { size { envelope fast_in_slow_out } fade { envelope linear } } "
							"end { size { line 85,85,100,100 } fade { point 0 } } } }\n"
							"spawner \"smoke\" { start 0.8,1 count 1,1 sprite { duration 1,3 blend add "
							"material \"jkx/post/hall_trail_3\" gravity -0.014,-0.001 "
							"start { position { box -20,-25,-25,0,25,25 } rotate { box 0,1 } "
							"size { line 15,15,20,20 } fade { point 0.4 } } "
							"motion { size { envelope linear } fade { envelope fast_in_slow_out } } "
							"end { size { line 60,60,90,90 } fade { point 0 } } } }\n"
							"light \"flash\" { light { duration 0.001,0.02 material \"lights/defaultPointLight\" "
							"start { size { line 60,60,60,140,140,140 } tint { point 1,1,1 } } } }\n"
							"shake \"local_shake\" { duration 0.05,0.05 ravenShake ( 2 2 800 800 ) }\n}\n";
	if ( fileSystem->ReadFile( effect, NULL ) < 0 && PublishGeneratedFile( effect, payload, sizeof( payload ) - 1 ) ) {
		DeclManager_RegisterFile( effect, DECL_EFFECT );
	}
}

static void ExportJK2PostHallTrail( const char *base ) {
	ExportJK2PostGeneratorTrail( base );
	static const char *const sourceImages[] = { "gfx/misc/exp02_2.jpg", "gfx/misc/exp02_3.jpg", "gfx/misc/steam.jpg" };
	const idStr				 material		= "materials/jk2/post_hall_trail.mtr";
	const idStr				 effect			= "effects/jk2/post_hall_trail.fx";
	const idStr outputs[] = { "textures/jk2/post_hall_trail_glow_1.jpg", "textures/jk2/post_hall_trail_glow_2.jpg",
							  "textures/jk2/post_hall_trail_steam.jpg", material, effect };
	constexpr int			 imageCount		= 3;
	constexpr int			 outputCount	= imageCount + 2;
	for ( int i = 0; i < outputCount; ++i ) {
		if ( fileSystem->ReadFile( outputs[ i ], NULL ) >= 0 ||
			 fileSystem->ReadFile( outputs[ i ] + ".pending", NULL ) >= 0 ) {
			common->Warning( "jkxQ3Convert: Post hall trail bundle output already exists" );
			return;
		}
	}
	assetSet_t			  assets;
	idList<byte>		  images[ imageCount ];
	idStr				  bindings[ imageCount ];
	bool				  borrowed[ imageCount ];
	if ( !OpenSources( base, assets ) ) {
		common->Warning( "jkxQ3Convert: cannot open retail Post hall trail sources" );
		return;
	}
	// Raven's default env/exp_trail_comp has two glow shaders, steam, light and camera shake.
	// The effect and #1770 have no sound component or sound set.
	for ( int i = 0; i < imageCount; ++i ) {
		assetReference_t source;
		if ( !assets.Find( sourceImages[ i ], source ) || !assets.Read( source, images[ i ], 1024u * 1024u ) ) {
			common->Warning( "jkxQ3Convert: missing retail Post hall trail image '%s'", sourceImages[ i ] );
			return;
		}
		bindings[ i ] = outputs[ i ];
		borrowed[ i ] = ReuseRetailImage( source, images[ i ], bindings[ i ] );
	}
	idStr materialText;
	idStr effectText = "effect effects/jk2/post_hall_trail\n{\nsize 512\n";
	for ( int i = 0; i < imageCount; ++i ) {
		const idStr name = va( "jkx/post/hall_trail_%d", i + 1 );
		materialText += va( "%s\n{\ntranslucent\nnoShadows\ntwoSided\n"
							"{\nblend add\nmap %s\nclamp\nvertexColor\n}\n}\n",
							name.c_str( ), bindings[ i ].c_str( ) );
		if ( i == 2 ) {
			effectText += va( "spawner \"lingering_smoke\" { start 0.5,0.5 count 1,2\n"
							  "sprite { duration 0.5,1.5 blend add material \"%s\" gravity -0.014,-0.001\n"
							  "start { position { box -20,-25,-25,0,25,25 } velocity { box 0,-10,-10,0,10,10 } "
							  "acceleration { box -4,-8,-8,4,8,8 } rotate { box 0,1 } "
							  "size { line 25,25,30,30 } fade { point 0.4 } "
							  "tint { box 0.9882,0.9098,0.7882,1,1,0.8078 } }\n"
							  "motion { size { envelope linear } fade { envelope fast_in_slow_out } }\n"
							  "end { size { line 45,45,65,65 } fade { point 0 } }\n}\n}\n",
							  name.c_str( ) );
			continue;
		}
		effectText += va( "emitter \"orange_glow_%d\" { duration 0.15,0.15 count %s\n"
						  "sprite { duration 0.4,0.6 blend add material \"%s\"\n"
						  "start { position { box -20,-20,-20,0,20,20 } rotate { box 0,1 } "
						  "size { line 5,5,10,10 } fade { point 1 } }\n"
						  "motion { size { envelope fast_in_slow_out } fade { envelope linear } }\n"
						  "end { size { line 40,40,60,60 } fade { point 0 } }\n}\n}\n",
						  i + 1, i == 0 ? "2,2" : "1,2", name.c_str( ) );
	}
	effectText += "light \"flash\" { light { duration 0.001,0.02 material \"lights/defaultPointLight\"\n"
				  "start { size { line 60,60,60,140,140,140 } tint { point 1,1,1 } }\n}\n}\n"
				  "shake \"local_shake\" { duration 0.05,0.05 ravenShake ( 2 2 200 200 ) }\n}\n";
	const void *data[]	  = { images[ 0 ].Ptr( ), images[ 1 ].Ptr( ), images[ 2 ].Ptr( ), materialText.c_str( ),
							  effectText.c_str( ) };
	const int	lengths[] = { images[ 0 ].Num( ), images[ 1 ].Num( ), images[ 2 ].Num( ), materialText.Length( ),
							  effectText.Length( ) };
	int			written	  = 0;
	for ( ; written < outputCount; ++written ) {
		if ( written < imageCount && borrowed[ written ] ) {
			continue;
		}
		if ( !PublishGeneratedFile( outputs[ written ], data[ written ], lengths[ written ] ) ) {
			break;
		}
	}
	if ( written == outputCount && DeclManager_RegisterFile( material, DECL_MATERIAL ) &&
		 DeclManager_RegisterFile( effect, DECL_EFFECT ) ) {
		const idDecl *decl = declManager->FindType( DECL_EFFECT, "effects/jk2/post_hall_trail", false );
		if ( decl != NULL && decl->GetState( ) != DS_DEFAULTED ) {
			common->Printf( "jkxQ3Convert: exported native Post hall trail effect\n" );
			return;
		}
	}
	for ( int i = 0; i < written; ++i ) {
		if ( i >= imageCount || !borrowed[ i ] ) {
			fileSystem->RemoveFileChecked( outputs[ i ] );
		}
	}
	common->Warning( "jkxQ3Convert: cannot publish Post hall trail bundle" );
}

static void ExportJK2PostHallSteam( const char *base ) {
	const idStr image	  = "textures/jk2/post_hall_steam.jpg";
	const idStr material  = "materials/jk2/post_hall_steam.mtr";
	const idStr effect	  = "effects/jk2/post_hall_steam.fx";
	const idStr outputs[] = { image, material, effect };
	for ( int i = 0; i < 3; ++i ) {
		if ( fileSystem->ReadFile( outputs[ i ], NULL ) >= 0 ||
			 fileSystem->ReadFile( outputs[ i ] + ".pending", NULL ) >= 0 ) {
			common->Warning( "jkxQ3Convert: Post hall steam bundle output already exists" );
			return;
		}
	}
	assetSet_t			  assets;
	assetReference_t	  source;
	idList<unsigned char> bytes;
	if ( !OpenSources( base, assets ) || !assets.Find( "gfx/misc/steam.jpg", source ) ||
		 !assets.Read( source, bytes, 1024u * 1024u ) ) {
		common->Warning( "jkxQ3Convert: missing retail hall steam image" );
		return;
	}
	idStr		binding		 = image;
	const int	firstOutput	 = ReuseRetailImage( source, bytes, binding ) ? 1 : 0;
	const idStr materialText = "jkx/hall/steam\n{\ntranslucent\nnoShadows\ntwoSided\n"
							   "{\nblend add\nmap " +
							   binding + "\nclamp\nvertexColor\n}\n}\n";
	// The native emitter distributes five sprites over 200 ms. Raven jitters their starts within 100 ms.
	static const char effectText[] =
		"effect effects/jk2/post_hall_steam\n{\nsize 128\n"
		"emitter \"steam\" { duration 0.2,0.2 count 5,5\n"
		"sprite { duration 0.6,0.9 blend add material \"jkx/hall/steam\" gravity 0.011,0.023\n"
		"start { velocity { box 75,-12,-12,100,12,12 } size { box 8,8,12,12 } fade { box 0.3,0.4 } }\n"
		"motion { size { envelope linear } fade { envelope linear } }\n"
		"end { size { box 12,12,24,24 } fade { point 0 } }\n}\n}\n}\n";
	const void *data[]	  = { bytes.Ptr( ), materialText.c_str( ), effectText };
	const int	lengths[] = { bytes.Num( ), materialText.Length( ), sizeof( effectText ) - 1 };
	int			written	  = firstOutput;
	for ( ; written < 3; ++written ) {
		if ( !PublishGeneratedFile( outputs[ written ], data[ written ], lengths[ written ] ) ) {
			break;
		}
	}
	if ( written == 3 && DeclManager_RegisterFile( material, DECL_MATERIAL ) &&
		 DeclManager_RegisterFile( effect, DECL_EFFECT ) &&
		 declManager->FindType( DECL_EFFECT, "effects/jk2/post_hall_steam", false ) != NULL ) {
		common->Printf( "jkxQ3Convert: exported native Post hall steam effect\n" );
		return;
	}
	for ( int i = firstOutput; i < written; ++i ) {
		fileSystem->RemoveFileChecked( outputs[ i ] );
	}
	common->Warning( "jkxQ3Convert: cannot publish Post hall steam bundle" );
}

static void ExportJK2BaseCoolantSteam( const char *base ) {
	const idStr image		= "textures/jk2/base_coolant_steam.jpg";
	const idStr material	= "materials/jk2/base_coolant_steam.mtr";
	const idStr fogFile		= "effects/jk2/base_coolant.fx";
	const idStr jetFile		= "effects/jk2/base_pressurized_steam.fx";
	const idStr outputs[]	= { image, material, fogFile, jetFile };
	const int	outputCount = sizeof( outputs ) / sizeof( outputs[ 0 ] );
	for ( int i = 0; i < outputCount; ++i ) {
		if ( fileSystem->ReadFile( outputs[ i ], NULL ) >= 0 ||
			 fileSystem->ReadFile( outputs[ i ] + ".pending", NULL ) >= 0 ) {
			common->Warning( "jkxQ3Convert: coolant steam bundle output already exists" );
			return;
		}
	}
	assetSet_t			  assets;
	assetReference_t	  source;
	idList<unsigned char> bytes;
	if ( !OpenSources( base, assets ) || !assets.Find( "gfx/misc/steam.jpg", source ) ||
		 !assets.Read( source, bytes, 1024u * 1024u ) ) {
		common->Warning( "jkxQ3Convert: missing retail coolant steam image" );
		return;
	}
	idStr		binding		 = image;
	const int	firstOutput	 = ReuseRetailImage( source, bytes, binding ) ? 1 : 0;
	const idStr materialText = "jkx/coolant/steam\n{\ntranslucent\nnoShadows\ntwoSided\n"
							   "{\nblend add\nmap " +
							   binding + "\nclamp\nvertexColor\n}\n}\n";
	// Raven's particle settings map to native BSE sprite envelopes. BSE
	// distributes particles over the emitter period instead of using Raven jitter.
	static const char fogText[] =
		"effect effects/jk2/base_coolant\n{\nsize 160\n"
		"emitter \"steam\" { duration 1,1 count 6,8\n"
		"sprite { duration 0.4,0.6 blend add material \"jkx/coolant/steam\" gravity 0.19,0.38\n"
		"start { velocity { box 80,-40,0,100,40,0 } size { box 6,6,12,12 } fade { box 0.4,0.6 } }\n"
		"motion { size { envelope linear } fade { envelope linear } }\n"
		"end { size { box 24,24,36,36 } fade { point 0 } }\n}\n}\n}\n";
	static const char jetText[] =
		"effect effects/jk2/base_pressurized_steam\n{\nsize 224\n"
		"emitter \"steam\" { duration 0.15,0.15 count 12,12\n"
		"sprite { duration 0.6,0.9 blend add material \"jkx/coolant/steam\" gravity -0.023,-0.011\n"
		"start { velocity { box 100,-24,-24,200,24,24 } size { box 10,10,16,16 } fade { box 0.4,0.6 } }\n"
		"motion { size { envelope linear } fade { envelope linear } }\n"
		"end { size { box 24,24,32,32 } fade { point 0 } }\n}\n}\n}\n";
	const void *data[]	  = { bytes.Ptr( ), materialText.c_str( ), fogText, jetText };
	const int	lengths[] = { bytes.Num( ), materialText.Length( ), sizeof( fogText ) - 1, sizeof( jetText ) - 1 };
	for ( int i = firstOutput; i < outputCount; ++i ) {
		if ( !PublishGeneratedFile( outputs[ i ], data[ i ], lengths[ i ] ) ) {
			for ( int written = firstOutput; written < i; ++written ) {
				fileSystem->RemoveFileChecked( outputs[ written ] );
			}
			common->Warning( "jkxQ3Convert: cannot publish coolant steam bundle" );
			return;
		}
	}
	const bool	  registered = DeclManager_RegisterFile( material, DECL_MATERIAL ) &&
							   DeclManager_RegisterFile( fogFile, DECL_EFFECT ) &&
							   DeclManager_RegisterFile( jetFile, DECL_EFFECT );
	const idDecl *fog = registered ? declManager->FindType( DECL_EFFECT, "effects/jk2/base_coolant", false ) : NULL;
	const idDecl *jet =
		registered ? declManager->FindType( DECL_EFFECT, "effects/jk2/base_pressurized_steam", false ) : NULL;
	if ( fog == NULL || jet == NULL || fog->GetState( ) == DS_DEFAULTED || jet->GetState( ) == DS_DEFAULTED ) {
		for ( int i = firstOutput; i < outputCount; ++i ) {
			fileSystem->RemoveFileChecked( outputs[ i ] );
		}
		common->Warning( "jkxQ3Convert: native coolant steam effects did not parse" );
		return;
	}
	common->Printf( "jkxQ3Convert: exported retail coolant steam image and two native effects\n" );
}

static bool ExportMapMine( const char *base, idList<idStr> *published ) {
	const bool	academy	   = outputNamespace.academy;
	const idStr descriptor = academy ? "def/academy_tripmine.def" : "def/base_tripmine.def";
	if ( fileSystem->ReadFile( descriptor, NULL ) >= 0 || fileSystem->ReadFile( descriptor + ".pending", NULL ) >= 0 ) {
		return fileSystem->ReadFile( descriptor, NULL ) > 0 &&
			   fileSystem->ReadFile( outputNamespace.Assets( "models" ) + "base_tripmine.lwo", NULL ) > 0 &&
			   fileSystem->ReadFile( outputNamespace.Assets( "materials" ) + "base_tripmine.mtr", NULL ) > 0 &&
			   fileSystem->ReadFile( outputNamespace.Assets( "effects" ) + "base_tripmine.fx", NULL ) > 0;
	}
	assetSet_t assets;
	if ( !OpenSources( base, assets ) ) {
		return false;
	}
	idList<idStr> owned;
	ExportSkeletal( base, "models/weapons2/laser_trap/laser_trap_w.glm", "*default", "base_tripmine", NULL, NULL, "-",
					0.0f, false, &owned, NULL, NULL, NULL, 1, true );
	bool			  success		 = owned.Num( ) != 0;
	const char *const sourceSounds[] = { "sound/weapons/laser_trap/warning.mp3",
										 "sound/weapons/laser_trap/hum_loop.wav", "sound/weapons/thermal/explode.mp3" };
	idStr			  soundPaths[ 3 ];
	uint64_t		  outputBudget	 = 8u * 1024u * 1024u;
	uint64_t		  workBudget	 = bspSettings_t( ).maximumReferences;
	for ( int i = 0; i < 3 && success; ++i ) {
		assetReference_t reference;
		success =
			ResolveIcarusSound( assets, sourceSounds[ i ], reference ) &&
			BindRetailSound( assets, reference, soundPaths[ i ], owned, 1024u * 1024u, &outputBudget, &workBudget );
	}
	const char *const sourceImages[] = { "gfx/misc/whiteline2.jpg", "gfx/exp/rocket_2.jpg" };
	const idStr		  texture		 = outputNamespace.Assets( "textures" ) + "base_tripmine_";
	idStr			  imagePaths[]	 = { texture + "beam.jpg", texture + "flash.jpg" };
	for ( int i = 0; i < 2 && success; ++i ) {
		idStr				 &output = imagePaths[ i ];
		assetReference_t	  reference;
		idList<byte>		  bytes;
		idList<byte>		  pixels;
		int					  width;
		int					  height;
		imageDecodeSettings_t limits;
		limits.memoryLimit		= 4u * 1024u * 1024u;
		limits.maximumDimension = 512;
		limits.maximumPixels	= 512u * 512u;
		imageDecodeDiagnostic_t diagnostic;
		success = fileSystem->ReadFile( output, NULL ) < 0 && fileSystem->ReadFile( output + ".pending", NULL ) < 0 &&
				  assets.Find( sourceImages[ i ], reference ) && assets.Read( reference, bytes, 64u * 1024u ) &&
				  R_DecodeJpegMemory( bytes.Ptr( ), bytes.Num( ), pixels, width, height, limits, diagnostic ) &&
				  PublishOwnedImage( reference, bytes, output, "", owned );
	}
	// The retail tripMine/laser effect uses a broad blue line and a much thinner, lighter core.
	// Its image varies across S, while the native beam uses T for width.
	const idStr materials = "jkx/tripmine/base_beam\n{\ntranslucent\nnoShadows\ntwoSided\n{\nblend add\n"
							"map " +
							imagePaths[ 0 ] +
							"\nclamp\nrotate 0.25\nred 0\ngreen 0\nblue 0.12\n}\n"
							"{\nblend add\nmap " +
							imagePaths[ 0 ] +
							"\nzeroclamp\n"
							"rotate 0.25\ncenterScale 1, 10\nred 0.05\ngreen 0.05\nblue 0.15\n}\n}\n"
							"jkx/tripmine/flash\n{\ntranslucent\nnoShadows\ntwoSided\n{\nblend add\n"
							"map " +
							imagePaths[ 1 ] + "\nclamp\nvertexColor\n}\n}\n";
	const idStr effect = "effect effects/jk2/base_tripmine\n{\n"
						 "shake \"shock\" { duration 0.5,0.8 ravenShake ( 2 3 300 300 ) }\n"
						 "spawner \"flash\"\n{\ncount 1,1\nsprite\n{\nduration 0.3,0.3\nblend add\n"
						 "material \"jkx/tripmine/flash\"\nstart { size { point 42,42 } fade { point 1 } }\n"
						 "motion { size { envelope linear } fade { envelope linear } }\n"
						 "end { size { point 80,80 } fade { point 0 } }\n}\n}\n"
						 "sound \"explosion\"\n{\nsoundShader \"" +
						 soundPaths[ 2 ] + "\"\n}\n}\n";
	const idStr definitions =
		"entityDef base_tripmine\n{\n\"inherit\" \"tripmine\"\n"
		"\"model\" \"models/jk2/base_tripmine.lwo\"\n"
		"\"beamShader\" \"jkx/tripmine/base_beam\"\n\"fx_explode\" \"effects/jk2/base_tripmine\"\n"
		"\"snd_arm\" \"" +
		soundPaths[ 0 ] +
		"\"\n"
		"\"snd_hum\" \"" +
		soundPaths[ 1 ] + "\"\n}\n";
	const idStr files[]	   = { outputNamespace.Assets( "materials" ) + "base_tripmine.mtr",
							   outputNamespace.Assets( "effects" ) + "base_tripmine.fx", descriptor };
	idStr		contents[] = { materials, effect, definitions };
	for ( int i = 0; i < 3 && success; ++i ) {
		const idStr &output = files[ i ];
		contents[ i ].Replace( "/jk2/", va( "/%s/", outputNamespace.assets ) );
		if ( academy ) {
			contents[ i ].Replace( "jkx/tripmine/", "jk3/tripmine/" );
			contents[ i ].Replace( "entityDef base_tripmine", "entityDef academy_tripmine" );
		}
		success = fileSystem->ReadFile( output, NULL ) < 0 && fileSystem->ReadFile( output + ".pending", NULL ) < 0 &&
				  PublishGeneratedFile( output, contents[ i ], contents[ i ].Length( ) );
		if ( success ) {
			owned.Append( output );
		}
	}
	if ( success ) {
		if ( published ) {
			published->Append( owned );
		}
		common->Printf( "jkxQ3Convert: exported %s placed tripmine model and authored cues (native beam and flash "
						"approximation)\n",
						outputNamespace.assets );
		return true;
	}
	for ( int i = 0; i < owned.Num( ); ++i ) {
		fileSystem->RemoveFileChecked( owned[ i ] );
	}
	common->Warning( "jkxQ3Convert: %s placed tripmine export failed; incomplete owned outputs removed",
					 outputNamespace.assets );
	return false;
}

static void ExportJK2BaseSecurity( const char *base ) {
	idStr rankField;
	if ( !ReadTrooperRank( base, "ImpOfficer", rankField ) ) {
		return;
	}

	const idStr output = "def/base_security.def";
	if ( fileSystem->ReadFile( output, NULL ) >= 0 || fileSystem->ReadFile( output + ".pending", NULL ) >= 0 ) {
		common->Warning( "jkxQ3Convert: JK2 Base security bundle already exists" );
		return;
	}
	if ( fileSystem->ReadFile( "def/shuttle_guards.def", NULL ) <= 0 ||
		 fileSystem->ReadFile( "models/jk2/e11_world.md5mesh", NULL ) <= 0 ) {
		common->Warning( "jkxQ3Convert: export jk2-shuttle-guards before jk2-base-security to stage the shared E-11" );
		return;
	}
	assetSet_t assets;
	if ( !OpenSources( base, assets ) ) {
		return;
	}

	const char			*mesh		 = "models/players/imperial/model.glm";
	const char			*skin		 = "models/players/imperial/model_officer.skin";
	const char			*skeleton	 = "models/players/_humanoid/_humanoid.gla";
	const char			*officerStem = "base_security_officer";
	idList<idStr>		 owned;
	skeletalAttachment_t rifle = { "*r_hand", idStr( ), vec3_origin, ang_zero };
	ExportSkeletal( base, mesh, skeleton, officerStem, NULL, NULL, skin, 0.0f, true, &owned, &rifle, NULL, NULL, 1,
					false, NULL, true );
	bool			  success	   = owned.Num( ) != 0;
	idStr			  definitions  = "model base_security_officer_model\n{\n"
									 "mesh models/jk2/base_security_officer.md5mesh\n"
									 "offset ( 0 0 24 )\n"
									 "channel torso ( *lower_lumbar *Motion )\nchannel legs ( *origin -*lower_lumbar -*Motion )\n";
	const char *const clips[]	   = { "BOTH_STAND3",		  "BOTH_WALK1",			 "BOTH_RUN1",	 "BOTH_PAIN1",
									   "BOTH_DEATH1",		  "BOTH_DEATH2",		 "BOTH_DEATH3",	 "BOTH_ATTACK3",
									   "BOTH_CROUCH1IDLE",	  "BOTH_CROUCH1WALK",	 "BOTH_BUTTON2", "BOTH_CONSOLE1",
									   "BOTH_DEATH_CROUCHED", "BOTH_FALLDEATH1INAIR" };
	const char *const aliases[]	   = { "idle",
									   "walk",
									   "run",
									   "pain",
									   "death1",
									   "death2",
									   "death3",
									   "ranged_attack",
									   "crouch_idle",
									   "crouch_walk",
									   "BOTH_BUTTON2",
									   "BOTH_CONSOLE1",
									   "death_crouched",
									   "BOTH_FALLDEATH1INAIR" };
	const float		  rootSpeeds[] = { 0.0f, 55.0f, 200.0f, 0.0f, 0.0f, 0.0f, 0.0f,
									   0.0f, 0.0f,	40.0f,	0.0f, 0.0f, 0.0f, 0.0f };
	for ( int i = 0; i < int( sizeof( clips ) / sizeof( clips[ 0 ] ) ) && success; ++i ) {
		const idStr clipStem = idStr( officerStem ) + "_" + aliases[ i ];
		const int	before	 = owned.Num( );
		ExportSkeletal( base, mesh, skeleton, clipStem, NULL, clips[ i ], NULL, rootSpeeds[ i ], false, &owned, NULL,
						NULL, NULL, 1, false, NULL, true );
		success = owned.Num( ) > before;
		if ( i != 1 && i != 2 ) {
			definitions += va( "anim %s models/jk2/%s.md5anim\n", aliases[ i ], clipStem.c_str( ) );
		}
		if ( idStr::Icmp( aliases[ i ], "ranged_attack" ) == 0 ) {
			definitions += "{\nframe 2 ai_attack weapon rhand\n}\n";
		}
	}
	definitions += "anim walk models/jk2/base_security_officer_walk.md5anim\n"
				   "anim run models/jk2/base_security_officer_run.md5anim\n";
	if ( success ) {
		success = ExportStaticMd3( base, "models/map_objects/kejim/sec_panel.md3", "base_security_panel", &owned ) &&
				  keyModel.Export( base, owned );
	}
	const char *const sourceSounds[] = { "sound/movers/sec_panel_fail.mp3", "sound/movers/sec_panel_pass.mp3",
										 "sound/weapons/key_pkup.mp3" };
	idStr			  sounds[ 3 ];
	uint64_t		  outputBudget	 = 8u * 1024u * 1024u;
	uint64_t		  workBudget	 = bspSettings_t( ).maximumReferences;
	for ( int i = 0; i < 3 && success; ++i ) {
		assetReference_t reference;
		success = ResolveIcarusSound( assets, sourceSounds[ i ], reference ) &&
				  BindRetailSound( assets, reference, sounds[ i ], owned, 1024u * 1024u, &outputBudget, &workBudget );
	}
	definitions += "}\nentityDef base_security_officer\n{\n\"inherit\" \"humanoid_death\"\n";
	definitions += rankField;
	definitions += "\"spawnclass\" \"jkxStormtrooper\"\n\"voice_profile\" \"imperial\"\n"
				   "\"snd_footstep\" \"footstep_boot\"\n"
				   "\"model\" \"base_security_officer_model\"\n\"health\" \"40\"\n\"team\" \"1\"\n"
				   "\"use_aas\" \"aas32\"\n\"mins\" \"-16 -16 0\"\n\"maxs\" \"16 16 64\"\n"
				   "\"action_rangedAttack\" \"1\"\n\"action_rangedAttack_anim\" \"ranged_attack\"\n"
				   "\"action_rangedAttack_rate\" \"0.8\"\n\"action_rangedAttack_overrideLegs\" \"0\"\n"
				   "\"def_attack_e11\" \"projectile_e11_guard\"\n\"attack_e11_accuracy\" \"6\"\n"
				   "\"painThreshold\" \"1\"\n\"def_attach_e11\" \"base_security_officer_e11\"\n"
				   "\"crouch_weapon_spine\" \"1\"\n"
				   "}\n"
				   "entityDef base_security_officer_e11\n{\n\"inherit\" \"e11_held\"\n";
	definitions +=
		va( "\"joint\" \"%s\"\n\"joint_local_offset\" \"%.9g %.9g %.9g\"\n"
			"\"angles\" \"%.9g %.9g %.9g\"\n}\n",
			rifle.joint.c_str( ), double( rifle.offset.x ), double( rifle.offset.y ), double( rifle.offset.z ),
			double( rifle.angles.pitch ), double( rifle.angles.yaw ), double( rifle.angles.roll ) );
	definitions += "entityDef base_security_panel\n{\n\"spawnclass\" \"idStaticEntity\"\n"
				   "\"model\" \"models/jk2/base_security_panel.lwo\"\n\"solid\" \"1\"\n\"usable\" \"1\"\n"
				   "\"mins\" \"-8 -8 -8\"\n\"maxs\" \"8 8 8\"\n"
				   "\"security_inventory_name\" \"#str_981108\"\n"
				   "\"snd_fail\" \"" +
				   sounds[ 0 ] +
				   "\"\n"
				   "\"snd_pass\" \"" +
				   sounds[ 1 ] +
				   "\"\n}\n"
				   "entityDef base_security_key\n{\n\"spawnclass\" \"idItem\"\n"
				   "\"model\" \"" +
				   keyModel.Path( ) +
				   "\"\n"
				   "\"mins\" \"-4 -4 0\"\n\"maxs\" \"4 4 4\"\n"
				   "\"inv_name\" \"#str_981108\"\n\"inv_carry\" \"1\"\n\"respawn\" \"0\"\n"
				   "\"triggerbounds\" \"16 16 16\"\n"
				   "\"snd_acquire\" \"" +
				   sounds[ 2 ] + "\"\n}\n";
	for ( int key = 2; key <= 4; ++key ) {
		definitions += va( "entityDef base_security_key%d\n{\n\"inherit\" \"base_security_key\"\n"
						   "\"inv_name\" \"#str_%d\"\n}\n",
						   key, 981107 + key );
	}
	if ( success && BindJK2ActorFootsteps( base, "imperial", officerStem, definitions ) &&
		 BindJK2ActorFaces( definitions ) && PublishWalkIKDefinition( output, definitions ) ) {
		common->Printf( "jkxQ3Convert: exported JK2 Base security officer, panel and key bundle\n" );
		return;
	}
	for ( int i = 0; i < owned.Num( ); ++i ) {
		fileSystem->RemoveFileChecked( owned[ i ] );
	}
	common->Warning( "jkxQ3Convert: JK2 Base security bundle failed; incomplete owned outputs removed" );
}

static void ExportJK2DefaultImperial( const char *base ) {
	idStr rankField;
	if ( !ReadTrooperRank( base, "Imperial", rankField ) ) {
		return;
	}

	const idStr		  descriptor  = "def/default_imperial.def";
	const idStr		  soundDecl	  = "sound/default_imperial.sndshd";
	idStr			  soundOutput;
	const char *const officerDef  = "def/base_security.def";
	if ( fileSystem->ReadFile( officerDef, NULL ) <= 0 || !DeclManager_RegisterFile( officerDef, DECL_ENTITYDEF ) ) {
		common->Warning( "jkxQ3Convert: export Base security before the default Imperial officer" );
		return;
	}
	if ( fileSystem->ReadFile( descriptor, NULL ) >= 0 || fileSystem->ReadFile( descriptor + ".pending", NULL ) >= 0 ||
		 fileSystem->ReadFile( soundDecl, NULL ) >= 0 || fileSystem->ReadFile( soundDecl + ".pending", NULL ) >= 0 ) {
		common->Warning( "jkxQ3Convert: default Imperial bundle outputs already exist" );
		return;
	}

	// Preserve the gray uniform and omit the security officer's key mesh.
	const char			*mesh	  = "models/players/imperial/model.glm";
	const char			*skeleton = "models/players/_humanoid/_humanoid.gla";
	idList<idStr>		 owned;
	skeletalAttachment_t hand = { "*r_hand", idStr( ), vec3_origin, ang_zero };
	ExportSkeletal( base, mesh, skeleton, "default_imperial", NULL, NULL, "models/players/imperial/model_default.skin",
					0.0f, true, &owned, &hand, "l_arm_key", NULL, 1, false, NULL, true );
	idVec3 pistolMuzzle = vec3_origin;
	bool success = owned.Num( ) != 0 && hand.joint.Length( ) != 0;
	if ( success ) {
		const int count = owned.Num( );
		ExportSkeletal( base, mesh, skeleton, "default_imperial_attack", NULL, "BOTH_ATTACK2", NULL, 0.0f, false,
						&owned, NULL, NULL, NULL, 1, false, NULL, true );
		success = owned.Num( ) > count;
	}
	if ( success ) {
		const int count = owned.Num( );
		ExportSkeletal( base, mesh, skeleton, "default_imperial_idle", NULL, "TORSO_WEAPONIDLE2", NULL, 0.0f, false,
						&owned, NULL, NULL, NULL, 1, false, NULL, true );
		success = owned.Num( ) > count;
	}
	if ( success ) {
		const int count = owned.Num( );
		ExportSkeletal( base, "models/weapons2/briar_pistol/briar_pistol_w.glm", "*default", "bryar_world", NULL, NULL,
						"-", 0.0f, false, &owned );
		success = owned.Num( ) > count;
	}
	if ( success ) {
		// Raven equips NPC_Imperial with WP_BLASTER_PISTOL, which uses a separate world model.
		const int count = owned.Num( );
		ExportSkeletal( base, "models/weapons2/imp_pistol/pistol_w.glm", "*default", "imperial_pistol_world", NULL,
						NULL, "-", 0.0f, false, &owned, NULL, NULL, NULL, 1, false, &pistolMuzzle );
		success = owned.Num( ) > count;
	}
	if ( success ) {
		assetSet_t		 assets;
		assetReference_t reference;
		uint64_t		 outputBudget = 1024u * 1024u;
		uint64_t		 workBudget	  = bspSettings_t( ).maximumReferences;
		success = OpenSources( base, assets ) &&
				  ResolveIcarusSound( assets, "sound/weapons/bryar/fire.mp3", reference ) &&
				  BindRetailSound( assets, reference, soundOutput, owned, 1024u * 1024u, &outputBudget, &workBudget );
	}
	if ( success ) {
		const idStr sound = "bryar_primary\n{\n" + soundOutput + "\n}\n";
		success			  = PublishGeneratedFile( soundDecl, sound.c_str( ), sound.Length( ) );
		if ( success ) {
			owned.Append( soundDecl );
		}
	}
	if ( success ) {
		idStr definition = "model default_imperial_model\n{\ninherit base_security_officer_model\n"
						   "mesh models/jk2/default_imperial.md5mesh\n";
		AppendJK2ActorChannels( definition, true );
		definition += "anim idle models/jk2/default_imperial_idle.md5anim\n"
					  "anim ranged_attack models/jk2/default_imperial_attack.md5anim\n"
					  "{\nframe 2 ai_attack weapon rhand\n}\n}\n"
					  "entityDef default_imperial\n{\n\"inherit\" \"humanoid_death\"\n";
		definition += rankField;
		definition += "\"spawnclass\" \"jkxStormtrooper\"\n\"voice_profile\" \"imperial\"\n"
					  "\"snd_footstep\" \"footstep_boot\"\n"
					  "\"model\" \"default_imperial_model\"\n\"health\" \"20\"\n\"team\" \"1\"\n"
					  "\"use_aas\" \"aas32\"\n\"mins\" \"-16 -16 0\"\n\"maxs\" \"16 16 64\"\n"
					  "\"action_rangedAttack\" \"1\"\n\"action_rangedAttack_anim\" \"ranged_attack\"\n"
					  "\"action_rangedAttack_rate\" \"0.4\"\n\"action_rangedAttack_overrideLegs\" \"0\"\n"
					  "\"def_attack_bryar\" \"bryar_imperial_projectile\"\n\"attack_bryar_accuracy\" \"0.75\"\n"
					  "\"painThreshold\" \"1\"\n\"def_attach_bryar\" \"imperial_pistol_held\"\n"
					  "}\n"
					  "model bryar_world_model\n{\nmesh models/jk2/bryar_world.md5mesh\n}\n"
					  "model imperial_pistol_world_model\n{\nmesh models/jk2/imperial_pistol_world.md5mesh\n}\n"
					  "entityDef imperial_pistol_held\n{\n\"spawnclass\" \"idAnimatedEntity\"\n"
					  "\"model\" \"imperial_pistol_world_model\"\n"
					  "\"noclipmodel\" \"1\"\n\"remove\" \"1\"\n\"weapon_attachment\" \"1\"\n";
		definition +=
			va( "\"joint\" \"%s\"\n\"joint_local_offset\" \"%.9g %.9g %.9g\"\n\"angles\" \"%.9g %.9g %.9g\"\n"
				"\"muzzle_attack\" \"bryar\"\n\"muzzle_offset\" \"%.9g %.9g %.9g\"\n}\n",
				hand.joint.c_str( ), double( hand.offset.x ), double( hand.offset.y ), double( hand.offset.z ),
				double( hand.angles.pitch ), double( hand.angles.yaw ), double( hand.angles.roll ),
				double( pistolMuzzle.x ), double( pistolMuzzle.y ), double( pistolMuzzle.z ) );
		definition +=
			"entityDef bryar_imperial_projectile\n{\n\"inherit\" \"bryar_player_projectile\"\n"
			"\"snd_attack\" \"bryar_primary\"\n"
			"\"def_damage\" \"damage_bryar_imperial\"\n\"velocity\" \"1800 0 0\"\n\"fuse\" \"10\"\n\"snd_fly\" "
			"\"\"\n\"snd_tracer\" \"\"\n"
			"\"shield_reflectable\" \"1\"\n\"death_only_player_impulse\" \"1\"\n"
			"\"mins\" \"-1 -1 -1\"\n\"maxs\" \"1 1 1\"\n\"impact_gib\" \"0\"\n\"push\" \"300\"\n}\n"
			"entityDef damage_bryar_imperial\n{\n\"inherit\" \"damage_blaster\"\n"
			"\"damage\" \"14\"\n\"knockback\" \"0\"\n\"noDifficultyScale\" \"1\"\n\"noDynamicProtection\" \"1\"\n}\n";
		success = success && BindJK2ActorFaces( definition ) && PublishWalkIKDefinition( descriptor, definition );
		if ( success ) {
			owned.Append( descriptor );
			success = DeclManager_RegisterFile( soundDecl, DECL_SOUND ) &&
					  DeclManager_RegisterFile( descriptor, DECL_ENTITYDEF );
		}
	}
	if ( success ) {
		common->Printf( "jkxQ3Convert: exported default JK2 Imperial and Bryar pistol assets\n" );
		return;
	}
	for ( int i = 0; i < owned.Num( ); ++i ) {
		fileSystem->RemoveFileChecked( owned[ i ] );
	}
	common->Warning( "jkxQ3Convert: default JK2 Imperial export failed; incomplete owned outputs removed" );
}

static void ExportJK2PostBooth( ) {
	const idStr output = "def/post_booth.def";
	if ( fileSystem->ReadFile( "def/base_security.def", NULL ) <= 0 ||
		 fileSystem->ReadFile( "models/jk2/base_security_officer.md5mesh", NULL ) <= 0 ||
		 fileSystem->ReadFile( keyModel.Path( ), NULL ) <= 0 ) {
		common->Warning( "jkxQ3Convert: export jk2-base-security before the Post booth bundle" );
		return;
	}
	if ( fileSystem->ReadFile( output, NULL ) >= 0 || fileSystem->ReadFile( output + ".pending", NULL ) >= 0 ) {
		common->Warning( "jkxQ3Convert: JK2 Post booth declaration already exists" );
		return;
	}
	const char definition[] = "entityDef post_booth_officer\n{\n"
							  "\"inherit\" \"base_security_officer\"\n\"def_security_key\" \"post_goodie_key\"\n}\n"
							  "entityDef post_goodie_key\n{\n\"inherit\" \"base_security_key\"\n"
							  "\"inv_name\" \"#str_981114\"\n\"mins\" \"-8 -8 0\"\n\"maxs\" \"8 8 16\"\n}\n";
	if ( !PublishGeneratedFile( output, definition, sizeof( definition ) - 1 ) ) {
		common->Warning( "jkxQ3Convert: cannot publish the JK2 Post booth declaration" );
		return;
	}
	if ( !DeclManager_RegisterFile( "def/base_security.def", DECL_ENTITYDEF ) ||
		 !DeclManager_RegisterFile( output, DECL_ENTITYDEF ) ) {
		fileSystem->RemoveFileChecked( output );
		common->Warning( "jkxQ3Convert: cannot register the JK2 Post booth declaration" );
		return;
	}
	common->Printf( "jkxQ3Convert: exported the JK2 Post booth officer and goodie key\n" );
}

static void ExportJK2Reticles( const char *base ) {
	const char				*definition = "def/crosshairs.def";
	const char				*materials	= "materials/jk2/crosshairs.mtr";
	const bspSettings_t		 limits;
	idStr					 paths[ 10 ];
	for ( int i = 0; i < 10; ++i ) {
		paths[ i ] = va( "textures/jk2/crosshairs/crosshair%c.tga", 'a' + i );
		if ( fileSystem->ReadFile( paths[ i ], NULL ) >= 0 ||
			 fileSystem->ReadFile( paths[ i ] + ".pending", NULL ) >= 0 ) {
			common->Warning( "jkxQ3Convert: JK2 reticle output already exists: %s", paths[ i ].c_str( ) );
			return;
		}
	}
	if ( fileSystem->ReadFile( materials, NULL ) >= 0 || fileSystem->ReadFile( definition, NULL ) >= 0 ||
		 fileSystem->ReadFile( "def/crosshairs.def.pending", NULL ) >= 0 ) {
		common->Warning( "jkxQ3Convert: JK2 reticle declaration already exists" );
		return;
	}
	assetSet_t assets;
	if ( !OpenSources( base, assets, limits ) ) {
		return;
	}
	idList<idStr> written;
	idFile_Memory decl;
	idFile_Memory shaders;
	decl.Printf( "entityDef jk2_crosshairs {\n" );
	bool complete = true;
	for ( int i = 0; i < 10; ++i ) {
		const idStr		 member = va( "gfx/2d/crosshair%c.tga", 'a' + i );
		assetReference_t reference;
		if ( !assets.Find( member, reference ) ) {
			if ( i == 9 ) {
				common->Printf( "jkxQ3Convert: optional retail JK2 reticle j absent\n" );
			} else {
				common->Warning( "jkxQ3Convert: missing required retail JK2 reticle '%s'", member.c_str( ) );
				complete = false;
			}
			break;
		}
		idList<unsigned char> encoded;
		imageDecodeSettings_t decode;
		decode.maximumDimension = 512;
		decode.maximumPixels	= 512 * 512;
		decode.memoryLimit		= 6u * 1024u * 1024u;
		decode.cancelled		= limits.cancelled;
		decode.context			= limits.context;
		imageDecodeDiagnostic_t diagnostic;
		idList<byte>			pixels;
		int						width  = 0;
		int						height = 0;
		if ( !assets.Read( reference, encoded, 4u * 1024u * 1024u ) ||
			 !R_DecodeTgaMemory( encoded.Ptr( ), encoded.Num( ), pixels, width, height, decode, diagnostic ) ||
			 !PublishOwnedImage( reference, encoded, paths[ i ], "", written ) ) {
			common->Warning( "jkxQ3Convert: failed retail JK2 reticle '%s'", member.c_str( ) );
			complete = false;
			break;
		}
		const idStr material = va( "jk2/crosshairs/crosshair%c", 'a' + i );
		shaders.Printf(
			"%s\n{\n sort gui\n {\n blend blend\n colored\n linear\n clamp\n forceHighQuality\n map %s\n }\n}\n",
			material.c_str( ), paths[ i ].c_str( ) );
		decl.Printf( "\"crosshair_%d\" \"%s\"\n", i, material.c_str( ) );
	}
	decl.Printf( "}\n" );
	if ( complete ) {
		complete = PublishGeneratedFile( materials, shaders.GetDataPtr( ), shaders.Length( ) );
		if ( complete ) {
			written.Append( materials );
		}
	}
	if ( complete && PublishGeneratedFile( definition, decl.GetDataPtr( ), decl.Length( ) ) ) {
		written.Append( definition );
		if ( DeclManager_RegisterFile( definition, DECL_ENTITYDEF ) ) {
			common->Printf( "jkxQ3Convert: exported native JK2 reticles\n" );
			return;
		}
	}
	for ( int i = written.Num( ) - 1; i >= 0; --i ) {
		fileSystem->RemoveFileChecked( written[ i ] );
	}
	common->Warning( "jkxQ3Convert: could not publish JK2 reticle bundle" );
}

static void ExportJK2Bacta( const char *base ) {
	const staticItem_t bactaModel = { "models/items/bacta.md3" };
	const idStr output = "def/bacta.def";
	if ( fileSystem->ReadFile( output, NULL ) >= 0 || fileSystem->ReadFile( output + ".pending", NULL ) >= 0 ) {
		common->Warning( "jkxQ3Convert: JK2 bacta bundle already exists" );
		return;
	}
	idList<idStr> owned;
	assetSet_t	  assets;
	bool		  success	   = bactaModel.Export( base, owned ) && OpenSources( base, assets );
	uint64_t outputBudget = 8u * 1024u * 1024u;
	uint64_t workBudget	  = bspSettings_t( ).maximumReferences;
	idStr		  samples[ 5 ];
	for ( int i = 0; success && i <= 4; ++i ) {
		const idStr member = i == 0 ? "sound/weapons/w_pkup.wav" : va( "sound/weapons/force/heal%d.mp3", i );
		assetReference_t source;
		success = ResolveIcarusSound( assets, member, source ) &&
				  BindRetailSound( assets, source, samples[ i ], owned, 1024u * 1024u, &outputBudget, &workBudget );
	}
	const idStr text = "entityDef bacta\n{\n\"spawnclass\" \"idItem\"\n\"model\" \"" + bactaModel.Path( ) +
					   "\"\n"
					   "\"inv_carry\" \"1\"\n\"inv_name\" \"#str_981113\"\n\"inv_bacta\" \"1\"\n"
					   "\"mins\" \"-8 -8 0\"\n\"maxs\" \"8 8 16\"\n\"respawn\" \"0\"\n\"triggerbounds\" \"16 16 16\"\n"
					   "\"snd_acquire\" \"" +
					   samples[ 0 ] + "\"\n}\n";
	if ( success && PublishGeneratedFile( output, text.c_str( ), text.Length( ) ) ) {
		common->Printf( "jkxQ3Convert: exported JK2 bacta model and cues\n" );
		return;
	}
	for ( int i = owned.Num( ) - 1; i >= 0; --i ) {
		fileSystem->RemoveFileChecked( owned[ i ] );
	}
	common->Warning( "jkxQ3Convert: JK2 bacta bundle failed" );
}

static void ExportJK2FloorStations( const char *base ) {
	const idStr definition		 = "def/floor_stations.def";
	const idStr soundDeclaration = "sound/floor_stations.sndshd";
	if ( fileSystem->ReadFile( definition, NULL ) >= 0 || fileSystem->ReadFile( definition + ".pending", NULL ) >= 0 ||
		 fileSystem->ReadFile( soundDeclaration, NULL ) >= 0 ||
		 fileSystem->ReadFile( soundDeclaration + ".pending", NULL ) >= 0 ) {
		common->Warning( "jkxQ3Convert: JK2 floor-station bundle already exists" );
		return;
	}
	assetSet_t assets;
	if ( !OpenSources( base, assets ) ) {
		return;
	}
	const char *const names[]  = { "floor_station_shield", "floor_station_ammo" };
	const char *const cues[]   = { "run", "done", "empty" };
	const char *const sourceSounds[ 2 ][ 3 ] = {
		{ "sound/interface/shieldcon_run.wav", "sound/interface/shieldcon_done.mp3",
		  "sound/interface/shieldcon_empty.mp3" },
		{ "sound/interface/ammocon_run.wav", "sound/interface/ammocon_done.mp3",
		  "sound/interface/ammocon_empty.mp3" } };
	idList<idStr> owned;
	idStr		  defs;
	idStr		  sounds;
	uint64_t	  outputBudget = 8u * 1024u * 1024u;
	uint64_t	  workBudget   = bspSettings_t( ).maximumReferences;
	bool		  success	   = true;
	for ( int station = 0; success && station < 2; ++station ) {
		defs += va( "entityDef %s\n{\n\"inherit\" \"floor_station\"\n\"noclipmodel\" \"1\"\n"
					"\"model\" \"%s\"\n",
					names[ station ], stationModels[ station ].Path( ).c_str( ) );
		for ( int cue = 0; success && cue < 3; ++cue ) {
			const idStr		 cueName = idStr( names[ station ] ) + "_" + cues[ cue ];
			idStr			 sample;
			assetReference_t reference;
			success = assets.Find( sourceSounds[ station ][ cue ], reference ) &&
					  BindRetailSound( assets, reference, sample, owned, 1024u * 1024u, &outputBudget, &workBudget );
			if ( !success ) {
				common->Warning( "jkxQ3Convert: missing or invalid floor-station cue '%s'",
								 sourceSounds[ station ][ cue ] );
				break;
			}
			sounds +=
				va( "%s\n{\n%s%s\n}\n", cueName.c_str( ), cue == 0 ? "looping\nnoRandomStart\n" : "", sample.c_str( ) );
			defs += va( "\"snd_station_%s\" \"%s\"\n", cues[ cue ], cueName.c_str( ) );
		}
		defs += "}\n";
	}
	assets.Close( );
	// Use the ordinary native animation writer so parm8/parm9 select the empty frame.
	for ( int station = 0; success && station < 2; ++station ) {
		success = stationModels[ station ].Export( base, owned );
	}
	if ( success && PublishGeneratedFile( soundDeclaration, sounds.c_str( ), sounds.Length( ) ) ) {
		owned.Append( soundDeclaration );
		if ( PublishGeneratedFile( definition, defs.c_str( ), defs.Length( ) ) ) {
			common->Printf( "jkxQ3Convert: exported both native JK2 floor-station models and six authored cues\n" );
			return;
		}
	}
	for ( int i = owned.Num( ) - 1; i >= 0; --i ) {
		fileSystem->RemoveFileChecked( owned[ i ] );
	}
	common->Warning( "jkxQ3Convert: JK2 floor-station bundle failed; incomplete owned outputs removed" );
}

static void ExportJK2ShieldPickups( const char *base ) {
	const staticItem_t largeModel = { "models/items/psd.md3" };
	const staticItem_t smallModel = { "models/items/psd_sm.md3" };
	const idStr definition = "def/shield_pickups.def";
	idStr			   sound;
	if ( fileSystem->ReadFile( definition, NULL ) >= 0 || fileSystem->ReadFile( definition + ".pending", NULL ) >= 0 ) {
		common->Warning( "jkxQ3Convert: JK2 shield pickup bundle already exists" );
		return;
	}
	idList<idStr>	 owned;
	bool			 success = smallModel.Export( base, owned ) && largeModel.Export( base, owned );
	assetSet_t		 assets;
	assetReference_t source;
	uint64_t		 outputBudget = 1024u * 1024u;
	uint64_t		 workBudget	  = bspSettings_t( ).maximumReferences;
	success = success && OpenSources( base, assets ) &&
			  ResolveIcarusSound( assets, "sound/player/pickupshield.mp3", source ) &&
			  BindRetailSound( assets, source, sound, owned, 1024u * 1024u, &outputBudget, &workBudget );
	const idStr text =
		"entityDef shield_small\n{\n\"spawnclass\" \"idItem\"\n\"model\" "
		"\"" +
		smallModel.Path( ) +
		"\"\n"
		"\"inv_armor\" \"25\"\n\"inv_name\" \"#str_981112\"\n\"respawn\" \"0\"\n\"triggerbounds\" \"16 16 16\"\n"
		"\"mins\" \"-8 -8 -4\"\n\"maxs\" \"8 8 16\"\n"
		"\"snd_acquire\" \"" +
		sound +
		"\"\n}\n"
		"entityDef shield_large\n{\n\"inherit\" \"shield_small\"\n"
		"\"model\" \"" +
		largeModel.Path( ) + "\"\n\"inv_armor\" \"50\"\n}\n";
	if ( success && PublishGeneratedFile( definition, text.c_str( ), text.Length( ) ) ) {
		common->Printf( "jkxQ3Convert: exported JK2 shield pickups and acquisition cue\n" );
		return;
	}
	for ( int i = owned.Num( ) - 1; i >= 0; --i ) {
		fileSystem->RemoveFileChecked( owned[ i ] );
	}
	common->Warning( "jkxQ3Convert: JK2 shield pickup bundle failed" );
}

static void ExportJK2RackItems( const char *base ) {
	const staticItem_t medpacModel = { "models/items/medpac.md3" };
	const idStr definition = "def/rack_items.def";
	idStr			   sound;
	if ( fileSystem->ReadFile( definition, NULL ) >= 0 || fileSystem->ReadFile( definition + ".pending", NULL ) >= 0 ) {
		common->Warning( "jkxQ3Convert: JK2 rack item bundle already exists" );
		return;
	}
	idList<idStr>	 owned;
	assetSet_t		 assets;
	assetReference_t source;
	uint64_t		 outputBudget = 1024u * 1024u;
	uint64_t		 workBudget	  = bspSettings_t( ).maximumReferences;
	bool			 success	  = energyModel.Export( base, owned ) && medpacModel.Export( base, owned );
	success = success && OpenSources( base, assets ) &&
			  ResolveIcarusSound( assets, "sound/weapons/w_pkup.wav", source ) &&
			  BindRetailSound( assets, source, sound, owned, 1024u * 1024u, &outputBudget, &workBudget );
	// The stock items.dat rows specify 25 energy and 20 health. GunRackAddItem adds 10 energy on hard.
	const idStr text = "entityDef rack_energy\n{\n\"spawnclass\" \"idItem\"\n\"model\" \"" + energyModel.Path( ) +
					   "\"\n"
					   "\"inv_ammo_blaster\" \"25\"\n\"inv_name\" \"#str_981150\"\n\"triggerbounds\" \"16 16 16\"\n"
					   "\"snd_acquire\" \"" +
					   sound +
					   "\"\n}\n"
					   "entityDef rack_energy_hard\n{\n\"inherit\" \"rack_energy\"\n\"inv_ammo_blaster\" \"35\"\n}\n"
					   "entityDef rack_medpac\n{\n\"spawnclass\" \"idItem\"\n\"model\" \"" +
					   medpacModel.Path( ) +
					   "\"\n"
					   "\"inv_health\" \"20\"\n\"inv_name\" \"#str_981151\"\n\"triggerbounds\" \"16 16 16\"\n"
					   "\"snd_acquire\" \"" +
					   sound +
					   "\"\n}\n"
					   "entityDef rack_e11\n{\n\"inherit\" \"item_e11\"\n\"spawnclass\" \"idItem\"\n}\n";
	if ( success && PublishGeneratedFile( definition, text.c_str( ), text.Length( ) ) ) {
		common->Printf( "jkxQ3Convert: exported JK2 rack item bundle\n" );
		return;
	}
	for ( int i = owned.Num( ) - 1; i >= 0; --i ) {
		fileSystem->RemoveFileChecked( owned[ i ] );
	}
	common->Warning( "jkxQ3Convert: JK2 rack item bundle failed" );
}

static void ExportJK2Cargo( const char *base ) {
	const idStr		  definition = "def/cargo.def";
	idStr			  outputs[ 2 ];
	const char *const sources[] = { "sound/weapons/explosions/cargoexplode.wav", "sound/interface/pickup_battery.mp3" };
	if ( fileSystem->ReadFile( definition, NULL ) >= 0 || fileSystem->ReadFile( definition + ".pending", NULL ) >= 0 ) {
		common->Warning( "jkxQ3Convert: JK2 cargo bundle already exists" );
		return;
	}
	idList<idStr> owned;
	assetSet_t	  assets;
	uint64_t	  outputBudget = 2u * 1024u * 1024u;
	uint64_t	  workBudget   = bspSettings_t( ).maximumReferences;
	bool		  success	   = batteryModel.Export( base, owned ) && OpenSources( base, assets );
	for ( int i = 0; success && i < 2; ++i ) {
		assetReference_t source;
		success = ResolveIcarusSound( assets, sources[ i ], source ) &&
				  BindRetailSound( assets, source, outputs[ i ], owned, 1024u * 1024u, &outputBudget, &workBudget );
	}
	const idStr text = "entityDef cargo\n{\n\"inherit\" \"breakable\"\n\"breakable\" \"1\"\n\"health\" \"25\"\n"
					   "\"damage_filter\" \"heavy\"\n\"breakable_splash\" \"damage_cargo\"\n"
					   "\"snd_break\" \"" +
					   outputs[ 0 ] +
					   "\"\n"
					   "\"fx_break\" \"effects/explosions/surface/medium.fx\"\n}\n"
					   "entityDef damage_cargo\n{\n\"damage\" \"1\"\n\"radius\" \"96\"\n"
					   "\"noDifficultyScale\" \"1\"\n\"noDynamicProtection\" \"1\"\n}\n"
					   "entityDef cargo_battery\n{\n\"spawnclass\" \"idItem\"\n\"model\" "
					   "\"" +
					   batteryModel.Path( ) +
					   "\"\n"
					   "\"inv_name\" \"#str_981152\"\n\"triggerbounds\" \"16 16 16\"\n\"battery_pickup\" \"1000\"\n"
					   "\"snd_acquire\" \"" +
					   outputs[ 1 ] + "\"\n}\n";
	if ( success && PublishGeneratedFile( definition, text.c_str( ), text.Length( ) ) ) {
		common->Printf( "jkxQ3Convert: exported JK2 cargo effects and battery pickup\n" );
		return;
	}
	for ( int i = owned.Num( ) - 1; i >= 0; --i ) {
		fileSystem->RemoveFileChecked( owned[ i ] );
	}
	common->Warning( "jkxQ3Convert: JK2 cargo bundle failed" );
}

static bool ExportScoreCue( assetSet_t &assets, const idStr &member, const idStr &cue, bool loop, idDict &durations,
							idStr &declarations, idList<idStr> &owned, uint64_t &outputBudget, uint64_t &workBudget ) {
	if ( durations.FindKey( cue ) != NULL ) {
		return true;
	}
	assetReference_t reference;
	if ( !assets.Find( member + ".mp3", reference ) ) {
		return false;
	}
	const idStr wave = RetailWavePath( reference.name );
	if ( owned.FindIndex( wave ) < 0 ) {
		// Different score profiles can share the same music member. Compare
		// the entire decoded WAV before reusing it and leave rollback to its owner.
		const bool exists = fileSystem->ReadFile( wave, NULL ) >= 0;
		if ( ( exists && fileSystem->ReadFile( wave + ".pending", NULL ) >= 0 ) ||
			 !ExportResolvedSound( assets, reference, wave, 16u * 1024u * 1024u, &outputBudget, &workBudget, false,
								   exists ) ) {
			common->Warning( "jkxQ3Convert: cannot bind score sample '%s' to %s", reference.name, wave.c_str( ) );
			return false;
		}
		if ( !exists ) {
			owned.Append( wave );
		}
	}
	unsigned char header[ 44 ];
	idFileLocal	  file( fileSystem->OpenFileRead( wave, false ) );
	if ( static_cast<idFile *>( file ) == NULL || file->Read( header, sizeof( header ) ) != int( sizeof( header ) ) ||
		 memcmp( header + 36, "data", 4 ) != 0 || ReadWaveU32( header + 28 ) == 0 ) {
		return false;
	}
	const uint64_t milliseconds = uint64_t( ReadWaveU32( header + 40 ) ) * 1000 / ReadWaveU32( header + 28 );
	if ( milliseconds == 0 || milliseconds > 600000 ) {
		return false;
	}
	durations.SetInt( cue, int( milliseconds ) );
	declarations += va( "%s\n{\nglobal\nno_occlusion\nsoundClass 3\nvolumeDb 0\n%s%s\n}\n", cue.c_str( ),
						loop ? "looping\n" : "", wave.c_str( ) );
	return true;
}

static bool ExportScoreMap( assetSet_t &assets, const idList<unsigned char> &metadata, const char *map,
							const scoreProfile_t &profile, const idStr &prefix, bool academy, const char *death,
							idDict &durations, idStr &declarations, idStr &defs, idList<idStr> &owned,
							uint64_t &outputBudget, uint64_t &workBudget ) {
	const idStr *tracks = profile.tracks;
	scoreTrack_t score[ 2 ];
	if ( !ReadScoreTrack( metadata, tracks[ 0 ], score[ 0 ] ) ||
		 !ReadScoreTrack( metadata, tracks[ 1 ], score[ 1 ] ) ) {
		common->Warning( "jkxQ3Convert: malformed or unsupported retail score metadata for %s", map );
		return false;
	}
	const idStr		  source   = idStr( "music/" ) + profile.folder + "/";
	const char *const states[] = { "explore", "action" };
	defs += va( "entityDef music_%s%s\n{\n\"death\" \"%s\"\n\"death_ms\" \"%d\"\n", academy ? "jk3_" : "", map, death,
				durations.GetInt( death ) );
	for ( int state = 0; state < 2; ++state ) {
		const char *label = states[ state ];
		const idStr cue	  = prefix + tracks[ state ];
		if ( !ExportScoreCue( assets, source + tracks[ state ], cue, true, durations, declarations, owned, outputBudget,
							  workBudget ) ) {
			return false;
		}
		const int duration = durations.GetInt( cue );
		defs += va( "\"%s\" \"%s\"\n\"%s_ms\" \"%d\"\n", label, cue.c_str( ), label, duration );
		for ( int i = 0; i < score[ state ].entries.GetNumKeyVals( ); ++i ) {
			const idKeyValue &entry = *score[ state ].entries.GetKeyVal( i );
			const int		  time	= score[ state ].entries.GetInt( entry.GetKey( ) );
			if ( time >= duration ) {
				return false;
			}
			defs += va( "\"%s_entry_%s\" \"%d\"\n", label, entry.GetKey( ).c_str( ), time );
		}
		int count = 0;
		for ( int i = 0; i < score[ state ].exits.Num( ); ++i ) {
			const scoreExit_t &exit		  = score[ state ].exits[ i ];
			const idStr		   transition = prefix + exit.cue;
			if ( ( state == 0 && !exit.marker.IsEmpty( ) ) ||
				 ( !exit.marker.IsEmpty( ) && score[ 0 ].entries.FindKey( exit.marker ) == NULL ) ||
				 !ExportScoreCue( assets, source + exit.cue, transition, false, durations, declarations, owned,
								  outputBudget, workBudget ) ) {
				return false;
			}
			const idStr destination = state == 0 ? idStr( ) : prefix + tracks[ 0 ];
			const int	offset		= exit.marker.IsEmpty( ) ? 0 : score[ 0 ].entries.GetInt( exit.marker );
			for ( int j = 0; j < exit.times.Num( ); ++j ) {
				const int time = exit.times[ j ];
				if ( !ScoreExitAllowed( academy, time, duration, count ) ) {
					common->Warning( "jkxQ3Convert: invalid score exit %d at %d ms for '%s' (%d ms)", count, time,
									 tracks[ state ].c_str( ), duration );
					return false;
				}
				if ( time >= duration ) {
					common->Warning( "jkxQ3Convert: retained score exit %d at %d ms beyond '%s' loop (%d ms)", count,
									 time, tracks[ state ].c_str( ), duration );
				}
				defs += va( "\"%s_exit%d\" \"%d\"\n\"%s_cue%d\" \"%s\"\n\"%s_cue_ms%d\" \"%d\"\n"
							"\"%s_entry%d\" \"%s\"\n\"%s_offset%d\" \"%d\"\n",
							label, count, time, label, count, transition.c_str( ), label, count,
							durations.GetInt( transition ), label, count, destination.c_str( ), label, count, offset );
				++count;
			}
		}
		defs += va( "\"%s_exits\" \"%d\"\n", label, count );
	}
	if ( !profile.boss.IsEmpty( ) ) {
		const idStr cue	   = prefix + "boss_" + profile.bossFolder + "_" + profile.boss;
		const idStr member = idStr( "music/" ) + profile.bossFolder + "/" + profile.boss;
		if ( !ExportScoreCue( assets, member, cue, true, durations, declarations, owned, outputBudget, workBudget ) ) {
			return false;
		}
		defs += va( "\"boss\" \"%s\"\n\"boss_ms\" \"%d\"\n", cue.c_str( ), durations.GetInt( cue ) );
	}
	defs += "}\n";
	return true;
}

#include "Q3ForceDrain.inl"

static bool BindRetailArt( assetSet_t &assets, idStrList &owned, const idStr &source, idStr &path, uint64_t byteLimit,
						   const char *folder = NULL, uint64_t *budget = NULL ) {
	idStr leaf;
	source.ExtractFileName( leaf );
	assetReference_t ref;
	idList<byte>	 bytes;
	if ( !assets.Find( source, ref ) || !assets.Read( ref, bytes, byteLimit ) ) {
		common->Warning( "jkxQ3Convert: missing retail image %s", source.c_str( ) );
		return false;
	}
#ifdef JKX_SETUP
	if ( InstalledImage( ref.name, bytes, path ) ) {
		return true;
	}
#endif
	if ( !SharedSource( source, bytes, "image", path ) ) {
		path = outputNamespace.Assets( "textures" ) + ( folder ? folder + leaf : ref.name );
	}
	idFileLocal prior( fileSystem->OpenFileRead( path, false ) );
	if ( static_cast<idFile *>( prior ) != NULL ) {
		idList<byte> existing;
		existing.SetNum( bytes.Num( ) );
		if ( prior->Length( ) != bytes.Num( ) || prior->Read( existing.Ptr( ), bytes.Num( ) ) != bytes.Num( ) ||
			 memcmp( existing.Ptr( ), bytes.Ptr( ), bytes.Num( ) ) ) {
			common->Warning( "jkxQ3Convert: conflicting retail image %s", path.c_str( ) );
			return false;
		}
	} else if ( ( budget && uint64_t( bytes.Num( ) ) > *budget ) ||
				!PublishGeneratedFile( path, bytes.Ptr( ), bytes.Num( ) ) ) {
		return false;
	} else {
		owned.Append( path );
		if ( budget ) {
			*budget -= bytes.Num( );
		}
	}
	return true;
}

// Q4's implicit GUI stage uses the material name as its image. Keep the
// HUD material identity independent of the verified retail image owner.
static idStr WeaponIconStage( const char *name, const idStr &image ) {
	return va( "textures/jk2/%s_icon\n{\n{\nblend blend\ncolored\nmap \"%s\"\nclamp\n}\n}\n", name, image.c_str( ) );
}

template<int N>
static bool BindWeaponImages( assetSet_t &assets, idStrList	 &owned, const char *const ( &sources )[ N ],
							  idStr ( &paths )[ N ], uint64_t limit = 512u * 1024u ) {
	for ( int i = 0; i < N; ++i ) {
		if ( !BindRetailArt( assets, owned, sources[ i ], paths[ i ], limit ) ) {
			return false;
		}
	}
	return true;
}

// Both mp.shader files use two counter-rotating ysalshell stages.
// cg_players supplies the recipient tint and remaining lifetime.
static bool ExportTeamPowerShell( assetSet_t &assets, uint64_t &work, uint64_t &output, idList<idStr> &owned ) {
	idStr		texture;
	const idStr material = "materials/jk2/force_team.mtr";
	if ( !BindRetailArt( assets, owned, "gfx/mp/ysalshell.jpg", texture, 1024u * 1024u, NULL, &output ) ||
		 assets.Diagnostic( ).references > work ) {
		return false;
	}
	work -= assets.Diagnostic( ).references;
	idStr stages = "jk2/force_team\n{\nnoShadows\ntranslucent\ndeform expand sinTable[ time ]\n";
	for ( int i = 0; i < 2; ++i ) {
		stages += "{\nblend gl_src_alpha, gl_one\nmap " + texture + "\ncolored\n";
		stages += i == 0 ? "rotate time * -0.08333333\n" : "rotate time * 0.05\n";
		stages += "}\n";
	}
	stages += "}\n";
	return PublishSceneMedia( material, stages.c_str( ), stages.Length( ), output, owned );
}

static void ExportJK2ForceAudio( const char *base ) {
	struct forceAudio_t {
		const char *power;
		const char *source;
	};

	const forceAudio_t cues[] = {
		{ "select", "sound/interface/button1.mp3" },
		{ "weapon_change", "sound/weapons/change.wav" },
		{ "jump", "jump.mp3" },
		{ "push", "push.mp3" },
		{ "pull", "pull.mp3" },
		{ "heal", "heal.wav" },
		{ "teamheal", "teamheal.mp3" },
		{ "teamforce", "teamforce.mp3" },
		{ "rage", "rage.mp3" },
		{ "rageloop", "rageloop.wav" },
		{ "protect", "protect.mp3" },
		{ "protectloop", "protectloop.wav" },
		{ "protecthit", "protecthit.mp3" },
		{ "absorb", "absorb.mp3" },
		{ "absorbloop", "absorbloop.wav" },
		{ "absorbhit", "absorbhit.mp3" },
		{ "see", "see.mp3" },
		{ "seeloop", "seeloop.wav" },
		{ "speed", "speed.mp3" },
		{ "speed_loop", "speedloop.wav" },
		{ "drain", "drain.mp3" },
		{ "drained", "drained.mp3" },
		{ "lightninghit1", "lightninghit1.mp3" },
		{ "lightninghit2", "lightninghit2.mp3" },
		{ "lightninghit3", "lightninghit3.mp3" },
		{ "jump_build", "jumpbuild.mp3" },
		{ "grip", "grip.mp3" },
		{ "mindtrick", "distract.wav" },
		{ "lightning", "lightning.mp3" },
	};
	const idStr definition = "def/force_assets.def";
	const idStr sounds	   = "sound/force.sndshd";
	if ( fileSystem->ReadFile( definition, NULL ) >= 0 || fileSystem->ReadFile( definition + ".pending", NULL ) >= 0 ||
		 fileSystem->ReadFile( sounds, NULL ) >= 0 || fileSystem->ReadFile( sounds + ".pending", NULL ) >= 0 ) {
		common->Warning( "jkxQ3Convert: JK2 Force audio bundle already exists" );
		return;
	}

	assetSet_t assets;
	if ( !OpenSources( base, assets ) ) {
		return;
	}
	idList<idStr> owned;
	idStr		  declarations;
	idStr		  defs		   = "entityDef force_assets\n{\n";
	uint64_t	  outputBudget = 8u * 1024u * 1024u;
	uint64_t	  workBudget   = bspSettings_t( ).maximumReferences;
	bool		  complete	   = true;
	for ( const forceAudio_t &cue : cues ) {
		const idStr source = idStr( idStr::Cmpn( cue.source, "sound/", 6 ) ? "sound/weapons/force/" : "" ) + cue.source;
		const idStr		 shader = idStr( "jkx/jk2/force/" ) + cue.power;
		idStr			 output;
		assetReference_t reference;
		if ( !assets.Find( source, reference ) ||
			 !BindRetailSound( assets, reference, output, owned, 512u * 1024u, &outputBudget, &workBudget ) ) {
			common->Warning( "jkxQ3Convert: unavailable JK2 Force sample '%s'", source.c_str( ) );
			complete = false;
			break;
		}
		declarations += va( "%s\n{\n%sminDistance 2\nmaxDistance 24\nvolumeDb 0\n%s\n}\n", shader.c_str( ),
							idStr( cue.power ).Right( 4 ) == "loop" ? "looping\n" : "", output.c_str( ) );
		defs += va( "\"snd_%s\" \"%s\"\n", cue.power, shader.c_str( ) );
	}
	constexpr int cueCount = int( sizeof( cues ) / sizeof( cues[ 0 ] ) );
	if ( complete && !ExportTeamPowerShell( assets, workBudget, outputBudget, owned ) ) {
		common->Warning( "jkxQ3Convert: unavailable team power shell" );
		complete = false;
	}
	if ( complete && !ExportForceDrain( assets, defs, workBudget, outputBudget, owned ) ) {
		common->Warning( "jkxQ3Convert: unavailable MP Force Drain effects" );
		complete = false;
	}
	defs += "}\n";
	if ( complete && PublishGeneratedFile( sounds, declarations.c_str( ), declarations.Length( ) ) ) {
		owned.Append( sounds );
		if ( PublishGeneratedFile( definition, defs.c_str( ), defs.Length( ) ) ) {
			common->Printf( "jkxQ3Convert: exported %d JK2 Force cues\n", cueCount );
			return;
		}
	}
	for ( int i = owned.Num( ) - 1; i >= 0; --i ) {
		fileSystem->RemoveFileChecked( owned[ i ] );
	}
	common->Warning( "jkxQ3Convert: JK2 Force audio export failed; incomplete owned outputs removed" );
}

static void ExportJK2HumanoidAF( const char *base ) {
	const char *const source = "models/players/_humanoid/_humanoid.gla";
	const char *const name	 = "jk2_humanoid";
	const idStr		  output = idStr( "af/" ) + name + ".af";
	if ( fileSystem->ReadFile( output, NULL ) >= 0 || fileSystem->ReadFile( output + ".pending", NULL ) >= 0 ) {
		common->Warning( "jkxQ3Convert: experimental JK2 humanoid AF output already exists" );
		return;
	}

	assetSet_t			  assets;
	assetReference_t	  reference;
	idList<unsigned char> bytes;
	glaView_t			  skeleton;
	if ( !OpenSources( base, assets ) || !assets.Find( source, reference ) ||
		 !assets.Read( reference, bytes, 16u * 1024u * 1024u ) || !skeleton.Open( bytes.Ptr( ), bytes.Num( ) ) ) {
		common->Warning( "jkxQ3Convert: cannot open bounded retail JK2 humanoid GLA" );
		return;
	}
	char hash[ 65 ];
	HashSourceBytes( bytes, hash );
	idFile_Memory generated( "JK2 humanoid AF" );
	generated.Printf( "// Retail GLA SHA-256 %s\n", hash );
	if ( !WriteRavenHumanoidAF( generated, skeleton, name ) ||
		 !PublishGeneratedFile( output, generated.GetDataPtr( ), generated.Length( ) ) ) {
		common->Warning( "jkxQ3Convert: unsupported JK2 humanoid joints or AF output failed" );
		return;
	}
	common->Printf( "jkxQ3Convert: exported experimental unbound JK2 humanoid AF %s (retail GLA SHA-256 %s)\n",
					output.c_str( ), hash );
}

static void ExportCampaignScore( const char *base, bool academy ) {
	idDict scores;
	idStr  bank;
	if ( !CampaignScores( academy, scores, bank ) ) {
		common->Warning( "jkxQ3Convert: missing or invalid campaign score rules" );
		return;
	}
	const idStr definition = idStr( "def/" ) + bank + ".def";
	const idStr sounds	   = idStr( "sound/" ) + bank + ".sndshd";
	if ( fileSystem->ReadFile( definition, NULL ) >= 0 || fileSystem->ReadFile( definition + ".pending", NULL ) >= 0 ||
		 fileSystem->ReadFile( sounds, NULL ) >= 0 || fileSystem->ReadFile( sounds + ".pending", NULL ) >= 0 ) {
		common->Warning( "jkxQ3Convert: score bundle already exists: %s", definition.c_str( ) );
		return;
	}
	assetSet_t			  assets;
	assetReference_t	  reference;
	idList<unsigned char> metadata;
	if ( !OpenSources( base, assets ) || !assets.Find( "ext_data/dms.dat", reference ) ||
		 !assets.Read( reference, metadata, 64u * 1024u ) || metadata.Num( ) == 0 ||
		 memchr( metadata.Ptr( ), 0, metadata.Num( ) ) != NULL ) {
		common->Warning( "jkxQ3Convert: cannot read retail ext_data/dms.dat" );
		return;
	}
	char digest[ 65 ];
	HashSourceBytes( metadata, digest );
	metadata.Append( 0 );
	idDict			  durations;
	idStr			  declarations;
	idStr			  defs = va( "// Retail ext_data/dms.dat SHA-256 %s\n", digest );
	idList<idStr>	  owned;
	uint64_t		  outputBudget = 192u * 1024u * 1024u;
	uint64_t		  workBudget   = bspSettings_t( ).maximumReferences;
	const char *const death		   = academy ? "jkx/jk3/music/shared/death" : "jkx/jk2/music/shared/death";
	bool success = ExportScoreCue( assets, "music/death_music", death, false, durations, declarations, owned,
								   outputBudget, workBudget );
	const char		 *title		   = academy ? "jk3" : "jk2";
	for ( int i = 0; success && i < scores.GetNumKeyVals( ); ++i ) {
		const idKeyValue *entry	 = scores.GetKeyVal( i );
		const char		 *map	 = entry->GetKey( );
		const idStr		 &parent = entry->GetValue( );
		scoreProfile_t profile;
		if ( !ReadScoreMap( metadata, map, profile ) ) {
			success = false;
		} else if ( !parent.IsEmpty( ) ) {
			success = profile.folder == parent;
			defs +=
				va( "entityDef music_%s_%s\n{\n\"inherit\" \"music_%s_%s\"\n}\n", title, map, title, parent.c_str( ) );
		} else {
			const idStr prefix = idStr( "jkx/" ) + title + "/music/" + map + "/";
			success = ExportScoreMap( assets, metadata, map, profile, prefix, academy, death, durations, declarations,
									  defs, owned, outputBudget, workBudget );
		}
	}
	if ( success && PublishGeneratedFile( sounds, declarations.c_str( ), declarations.Length( ) ) ) {
		owned.Append( sounds );
		if ( PublishGeneratedFile( definition, defs.c_str( ), defs.Length( ) ) ) {
			common->Printf( "jkxQ3Convert: exported %d %s score cues, authored markers and transition times\n",
							durations.GetNumKeyVals( ), academy ? "JK3" : "JK2" );
			return;
		}
	}
	for ( int i = owned.Num( ) - 1; i >= 0; --i ) {
		fileSystem->RemoveFileChecked( owned[ i ] );
	}
	common->Warning( "jkxQ3Convert: score export failed; incomplete owned outputs removed" );
}

static void ExportJK2SecurityCameras( const char *base ) {
	const idStr definition = "def/security_cameras.def";
	const idStr sounds	   = "sound/security_cameras.sndshd";
	if ( fileSystem->ReadFile( definition, NULL ) >= 0 || fileSystem->ReadFile( definition + ".pending", NULL ) >= 0 ||
		 fileSystem->ReadFile( sounds, NULL ) >= 0 || fileSystem->ReadFile( sounds + ".pending", NULL ) >= 0 ) {
		common->Warning( "jkxQ3Convert: JK2 security camera bundle already exists" );
		return;
	}
	idList<idStr> owned;
	bool success = ExportStaticMd3( base, "models/map_objects/kejim/impcam.md3", "security_camera_head", &owned ) &&
				   ExportStaticMd3( base, "models/map_objects/kejim/impcam_base.md3", "security_camera_base", &owned );
	assetSet_t assets;
	success						   = success && OpenSources( base, assets );
	const char *const source[]	   = { "sound/movers/camera_on.mp3", "sound/movers/camera_off.mp3",
									   "sound/movers/objects/cameramove_lp2.wav" };
	const char *const slots[]	   = { "on", "off", "move" };
	uint64_t		  outputBudget = 4u * 1024u * 1024u;
	uint64_t		  workBudget   = bspSettings_t( ).maximumReferences;
	idStr			  soundDecl;
	idStr			  def = "entityDef security_camera_retail\n{\n\"inherit\" \"security_camera\"\n"
							"\"model\" \"models/jk2/security_camera_head.lwo\"\n";
	for ( int i = 0; success && i < 3; ++i ) {
		assetReference_t reference;
		if ( !assets.Find( source[ i ], reference ) ) {
			common->Warning( "jkxQ3Convert: retail security camera cue unavailable: %s", source[ i ] );
			success =
				i < 2; // Retail source refers to optional enter/exit sounds missing from the installed archive set.
			continue;
		}
		const idStr name = idStr( "security_camera_" ) + slots[ i ];
		idStr		wave;
		success = BindRetailSound( assets, reference, wave, owned, 1024u * 1024u, &outputBudget, &workBudget );
		if ( success ) {
			soundDecl +=
				va( "%s\n{\n%s%s\n}\n", name.c_str( ), i == 2 ? "looping\nnoRandomStart\n" : "", wave.c_str( ) );
			def += va( "\"snd_security_%s\" \"%s\"\n", slots[ i ], name.c_str( ) );
		}
	}
	def += "}\n";
	if ( success && PublishGeneratedFile( sounds, soundDecl.c_str( ), soundDecl.Length( ) ) ) {
		owned.Append( sounds );
		if ( PublishGeneratedFile( definition, def.c_str( ), def.Length( ) ) ) {
			common->Printf( "jkxQ3Convert: exported JK2 security camera head, base and available authored cues\n" );
			return;
		}
	}
	for ( int i = owned.Num( ) - 1; i >= 0; --i ) {
		fileSystem->RemoveFileChecked( owned[ i ] );
	}
	common->Warning( "jkxQ3Convert: JK2 security camera bundle failed; incomplete owned outputs removed" );
}

#include "Q3EffectMaterials.inl"

// The stage source names the retail member directly. Preserve the authored
// blend expressions and clocks while binding each distinct image once.
static bool PublishEffectMaterial( assetSet_t &assets, const char *path, const char *text, uint64_t limit,
								   idDict &images, idStrList &owned, bool batch ) {
	idLexer lexer( LEXFL_ALLOWPATHNAMES | LEXFL_NOFATALERRORS );
	lexer.LoadMemory( text, idStr::Length( text ), path );
	idStr	result;
	idToken token;
	int		offset = 0;
	while ( lexer.ReadToken( &token ) ) {
		if ( token != "map" ) {
			continue;
		}
		if ( !lexer.ReadToken( &token ) ) {
			return false;
		}
		if ( token == "_white" ) {
			continue;
		}
		const int end	= lexer.GetFileOffset( );
		const int start = end - token.Length( );
		if ( token.Icmpn( "gfx/", 4 ) || start < offset || memcmp( text + start, token.c_str( ), token.Length( ) ) ) {
			common->Warning( "jkxQ3Convert: invalid image in %s", path );
			return false;
		}
		idStr binding = images.GetString( token );
		if ( binding.IsEmpty( ) ) {
			assetReference_t ref;
			idList<byte>	 bytes;
			if ( !assets.Find( token, ref ) || !assets.Read( ref, bytes, limit ) ) {
				common->Warning( "jkxQ3Convert: missing %s in %s", token.c_str( ), path );
				return false;
			}
			if ( !ReuseRetailImage( ref, bytes, binding ) ) {
				if ( !SharedSource( ref.name, bytes, "image", binding ) ) {
					binding = outputNamespace.Assets( "textures" ) + ref.name;
				}
				const idStr file = batch ? idStr( "q3campaign/" ) + binding : binding;
				idFileLocal prior( fileSystem->OpenFileRead( file, false ) );
				if ( static_cast<idFile *>( prior ) != NULL ) {
					idList<byte> existing;
					existing.SetNum( bytes.Num( ) );
					if ( prior->Length( ) != bytes.Num( ) ||
						 prior->Read( existing.Ptr( ), bytes.Num( ) ) != bytes.Num( ) ||
						 memcmp( existing.Ptr( ), bytes.Ptr( ), bytes.Num( ) ) ) {
						common->Warning( "jkxQ3Convert: conflicting image %s", file.c_str( ) );
						return false;
					}
				} else if ( batch ? !WriteAsset( binding, bytes.Ptr( ), bytes.Num( ) )
								  : !PublishGeneratedFile( binding, bytes.Ptr( ), bytes.Num( ) ) ) {
					return false;
				} else {
					owned.Append( file );
				}
			}
#ifdef JKX_SETUP
			if ( activeConversion && activeConversion->recipe && activeConversion->recipe->media &&
				 text != gogglesMaskMaterial &&
				 ( binding.Icmpn( "textures/jkx/", 13 ) ||
				   !activeConversion->recipe->installedImages.FindKey( binding ) ) ) {
				common->Warning( "jkxQ3Convert: unverified shared input %s for %s", token.c_str( ), path );
				return false;
			}
#endif
			images.Set( token, binding );
		}
		result.Append( text + offset, start - offset );
		result += binding;
		offset = end;
	}
	result += text + offset;
	if ( lexer.HadError( ) || !offset ) {
		return false;
	}
	if ( batch ) {
		return WriteAsset( path, result.c_str( ), result.Length( ) );
	}
	if ( fileSystem->ReadFile( path, NULL ) >= 0 || !PublishGeneratedFile( path, result.c_str( ), result.Length( ) ) ) {
		common->Warning( "jkxQ3Convert: cannot publish %s", path );
		return false;
	}
	owned.Append( path );
	return true;
}

static const uint64_t smallEffect = 1024u * 1024u;
static const uint64_t largeEffect = 4u * smallEffect;

bool ExportSharedEffectMaterials( assetSet_t &assets ) {
	idDict	  images;
	idStrList owned;
	return PublishEffectMaterial( assets, "materials/jk2/medium_explosion.mtr", mediumExplosionMaterial, smallEffect,
								  images, owned, true ) &&
		   PublishEffectMaterial( assets, "materials/jk2/ceiling_turret.mtr", ceilingTurretMaterial, smallEffect,
								  images, owned, true ) &&
		   PublishEffectMaterial( assets, "materials/jk2/probe_explosion.mtr", probeExplosionMaterial, largeEffect,
								  images, owned, true ) &&
		   PublishEffectMaterial( assets, "materials/jk2/goggles.mtr", gogglesMaterial, largeEffect, images, owned,
								  true );
}

static void ExportEffectMaterial( const char *base, const char *path, const char *text ) {
	assetSet_t assets;
	idStrList  owned;
	idDict	   images;
	if ( !OpenSources( base, assets ) ||
		 !PublishEffectMaterial( assets, path, text, smallEffect, images, owned, false ) ) {
		for ( int i = owned.Num( ) - 1; i >= 0; --i ) {
			fileSystem->RemoveFileChecked( owned[ i ] );
		}
		return;
	}
	common->Printf( "jkxQ3Convert: exported %s\n", path );
}

static void ExportJK2MediumExplosion( const char *base ) {
	ExportEffectMaterial( base, "materials/jk2/medium_explosion.mtr", mediumExplosionMaterial );
}

static void ExportJK2TurretImpactImages( const char *base ) {
	ExportEffectMaterial( base, "materials/jk2/ceiling_turret.mtr", ceilingTurretMaterial );
}

static void ExportJK2Gonk( const char *base ) {
	const char *const mesh			   = "models/players/gonk/model.glm";
	const char *const skeleton		   = "models/players/gonk/gonk.gla";
	const idStr		  definition	   = "def/gonk_model.def";
	const idStr		  soundDeclaration = "sound/gonk.sndshd";
	if ( fileSystem->ReadFile( definition, NULL ) >= 0 || fileSystem->ReadFile( definition + ".pending", NULL ) >= 0 ||
		 fileSystem->ReadFile( soundDeclaration, NULL ) >= 0 ||
		 fileSystem->ReadFile( soundDeclaration + ".pending", NULL ) >= 0 ) {
		common->Warning( "jkxQ3Convert: JK2 Gonk bundle already exists" );
		return;
	}
	assetSet_t assets;
	if ( !OpenSources( base, assets ) ) {
		return;
	}
	idList<idStr>	  owned;
	idStr			  sounds;
	const char *const sourceSounds[] = { "sound/chars/gonk/misc/gonktalk1.mp3", "sound/chars/gonk/misc/gonktalk2.mp3",
										 "sound/chars/gonk/misc/death1.mp3",	"sound/chars/gonk/misc/death2.mp3",
										 "sound/chars/gonk/misc/death3.mp3",	"sound/interface/pickup_battery.mp3" };
	uint64_t		  outputBudget	 = 8u * 1024u * 1024u;
	uint64_t		  workBudget	 = bspSettings_t( ).maximumReferences;
	bool			  success		 = true;
	for ( int i = 0; success && i < int( sizeof( sourceSounds ) / sizeof( sourceSounds[ 0 ] ) ); ++i ) {
		idStr			 sample;
		assetReference_t source;
		success = ResolveIcarusSound( assets, sourceSounds[ i ], source ) &&
				  BindRetailSound( assets, source, sample, owned, 1024u * 1024u, &outputBudget, &workBudget );
		if ( !success ) {
			common->Warning( "jkxQ3Convert: missing or invalid Gonk cue '%s'", sourceSounds[ i ] );
			break;
		}
		if ( i == 0 ) {
			sounds += "gonk_chatter\n{\n";
		} else if ( i == 2 ) {
			sounds += "}\ngonk_death\n{\n";
		} else if ( i == 5 ) {
			sounds += "}\ngonk_charge\n{\n";
		}
		sounds += sample + "\n";
	}
	assets.Close( );
	if ( success ) {
		const int before = owned.Num( );
		ExportSkeletal( base, mesh, skeleton, "gonk", NULL, NULL, "models/players/gonk/model_default.skin", 0.0f, false,
						&owned );
		success = owned.Num( ) > before;
	}
	const char *const clips[]  = { "BOTH_STAND1", "BOTH_WALK1", "BOTH_RUN1" };
	const char *const stems[]  = { "gonk_idle", "gonk_walk", "gonk_run" };
	const float		  speeds[] = { 0.0f, 30.0f, 40.0f };
	for ( int i = 0; success && i < int( sizeof( clips ) / sizeof( clips[ 0 ] ) ); ++i ) {
		const int before = owned.Num( );
		ExportSkeletal( base, mesh, skeleton, stems[ i ], NULL, clips[ i ], NULL, speeds[ i ], false, &owned );
		success = owned.Num( ) > before;
	}
	static const char model[] = "model gonk_model\n{\nmesh models/jk2/gonk.md5mesh\n"
								"channel legs ( *origin )\n"
								"anim idle models/jk2/gonk_idle.md5anim\n"
								"anim walk models/jk2/gonk_walk.md5anim\n"
								"anim run models/jk2/gonk_run.md5anim\n}\n";
	sounds += "}\n";
	if ( success && PublishGeneratedFile( soundDeclaration, sounds.c_str( ), sounds.Length( ) ) ) {
		owned.Append( soundDeclaration );
		if ( PublishGeneratedFile( definition, model, sizeof( model ) - 1 ) ) {
			common->Printf(
				"jkxQ3Convert: exported native JK2 Gonk mesh, idle/walk/run clips and six authored sound samples\n" );
			return;
		}
	}
	for ( int i = owned.Num( ) - 1; i >= 0; --i ) {
		fileSystem->RemoveFileChecked( owned[ i ] );
	}
	common->Warning( "jkxQ3Convert: JK2 Gonk bundle failed; incomplete owned outputs removed" );
}

static void ExportJK2InterrogatorMedia( const char *base ) {
	const char *const mesh			   = "models/players/interrogator/model.glm";
	const char *const skeleton		   = "models/players/interrogator/interrogator.gla";
	const char *const skin			   = "models/players/interrogator/model_default.skin";
	const idStr		  definition	   = "def/interrogator_model.def";
	const idStr		  soundDeclaration = "sound/interrogator.sndshd";
	if ( fileSystem->ReadFile( definition, NULL ) >= 0 || fileSystem->ReadFile( definition + ".pending", NULL ) >= 0 ||
		 fileSystem->ReadFile( soundDeclaration, NULL ) >= 0 ||
		 fileSystem->ReadFile( soundDeclaration + ".pending", NULL ) >= 0 ) {
		common->Warning( "jkxQ3Convert: JK2 interrogator bundle already exists" );
		return;
	}
	assetSet_t assets;
	if ( !OpenSources( base, assets ) ) {
		return;
	}

	struct interrogatorCue_t {
		const char *source;
		const char *name;
		bool		loop;
	};

	// Raven asks for absent probe/misc/talk.wav. Preserve the historical retail probe-chatter approximation.
	static const interrogatorCue_t cues[] = {
		{ "sound/chars/interrogator/misc/torture_droid_lp.wav", "hover", true },
		{ "sound/chars/interrogator/misc/torture_droid_inject.mp3", "inject", false },
		{ "sound/chars/interrogator/misc/int_droid_explo.mp3", "death", false },
		{ "sound/chars/mark1/misc/anger.wav", "anger", false },
		{ "sound/chars/probe/misc/probetalk1.mp3", "talk1", false },
		{ "sound/chars/probe/misc/probetalk2.mp3", "talk2", false },
		{ "sound/chars/probe/misc/probetalk3.mp3", "talk3", false } };
	idList<idStr> owned;
	idStr		  sounds;
	idStr		  media;
	uint64_t	  outputBudget = 8u * 1024u * 1024u;
	uint64_t	  workBudget   = bspSettings_t( ).maximumReferences;
	bool		  success	   = true;
	for ( const interrogatorCue_t &cue : cues ) {
		idStr			 sample;
		assetReference_t source;
		if ( !ResolveIcarusSound( assets, cue.source, source ) ||
			 !BindRetailSound( assets, source, sample, owned, 1024u * 1024u, &outputBudget, &workBudget ) ) {
			common->Warning( "jkxQ3Convert: missing or invalid interrogator cue '%s'", cue.source );
			success = false;
			break;
		}
		sounds += va( "interrogator_%s\n{\n%sminDistance 2\nmaxDistance 30.48\n%s\n}\n", cue.name,
					  cue.loop ? "looping\n" : "", sample.c_str( ) );
		media += va( "\"snd_interrogator_%s\" \"interrogator_%s\"\n", cue.name, cue.name );
	}
	assets.Close( );
	if ( success ) {
		const int before = owned.Num( );
		ExportSkeletal( base, mesh, skeleton, "interrogator", NULL, NULL, skin, 0.0f, false, &owned );
		success = owned.Num( ) > before;
	}
	if ( success ) {
		const int before = owned.Num( );
		ExportSkeletal( base, mesh, skeleton, "interrogator_idle", NULL, "BOTH_STAND1", NULL, 0.0f, false, &owned );
		success = owned.Num( ) > before;
	}
	idStr model = "model interrogator_model\n{\nmesh models/jk2/interrogator.md5mesh\n"
				  "anim idle models/jk2/interrogator_idle.md5anim\n}\n"
				  "entityDef interrogator_media\n{\n\"model\" \"interrogator_model\"\n";
	model += media;
	model += "}\n";
	if ( success && PublishGeneratedFile( soundDeclaration, sounds.c_str( ), sounds.Length( ) ) ) {
		owned.Append( soundDeclaration );
		if ( PublishGeneratedFile( definition, model.c_str( ), model.Length( ) ) ) {
			common->Printf( "jkxQ3Convert: exported JK2 interrogator mesh, idle and seven cues\n" );
			return;
		}
	}
	for ( int i = owned.Num( ) - 1; i >= 0; --i ) {
		fileSystem->RemoveFileChecked( owned[ i ] );
	}
	common->Warning( "jkxQ3Convert: JK2 interrogator bundle failed; incomplete owned outputs removed" );
}

#include "Q3Mark.inl"
#include "Q3MineMonster.inl"

static void ExportJK2ProbeMedia( const char *base ) {
	const char *const mesh			   = "models/players/probe/model.glm";
	const char *const skeleton		   = "models/players/probe/probe.gla";
	const char *const skin			   = "models/players/probe/model_default.skin";
	const idStr		  definition	   = "def/probe_model.def";
	const idStr		  soundDeclaration = "sound/probe.sndshd";
	if ( fileSystem->ReadFile( definition, NULL ) >= 0 || fileSystem->ReadFile( definition + ".pending", NULL ) >= 0 ||
		 fileSystem->ReadFile( soundDeclaration, NULL ) >= 0 ||
		 fileSystem->ReadFile( soundDeclaration + ".pending", NULL ) >= 0 ) {
		common->Warning( "jkxQ3Convert: JK2 probe bundle already exists" );
		return;
	}
	assetSet_t assets;
	if ( !OpenSources( base, assets ) ) {
		return;
	}

	struct probeCue_t {
		const char *source;
		const char *name;
		bool		loop;
	};

	static const probeCue_t cues[] = { { "probedroidloop.wav", "hover", true }, { "anger1.wav", "anger", false },
									   { "fire.mp3", "fire", false },			{ "death1.mp3", "death", false },
									   { "probetalk1.mp3", "talk1", false },	{ "probetalk2.mp3", "talk2", false },
									   { "probetalk3.mp3", "talk3", false } };
	idList<idStr>			owned;
	idStr					sounds;
	idStr					media;
	uint64_t				outputBudget = 8u * 1024u * 1024u;
	uint64_t				workBudget	 = bspSettings_t( ).maximumReferences;
	bool					success		 = true;
	for ( const probeCue_t &cue : cues ) {
		const idStr		 sourceName = idStr( "sound/chars/probe/misc/" ) + cue.source;
		idStr			 sample;
		assetReference_t source;
		if ( !ResolveIcarusSound( assets, sourceName, source ) ||
			 !BindRetailSound( assets, source, sample, owned, 1024u * 1024u, &outputBudget, &workBudget ) ) {
			common->Warning( "jkxQ3Convert: missing or invalid probe cue '%s'", sourceName.c_str( ) );
			success = false;
			break;
		}
		sounds += va( "probe_%s\n{\n%sminDistance 2\nmaxDistance 30.48\n%s\n}\n", cue.name, cue.loop ? "looping\n" : "",
					  sample.c_str( ) );
		media += va( "\"snd_probe_%s\" \"probe_%s\"\n", cue.name, cue.name );
	}
	assets.Close( );
	skeletalAttachment_t muzzle = { "*flash", idStr( ), vec3_origin, ang_zero };
	if ( success ) {
		const int before = owned.Num( );
		ExportSkeletal( base, mesh, skeleton, "probe", NULL, NULL, skin, 0.0f, false, &owned, &muzzle );
		success = owned.Num( ) > before && !muzzle.joint.IsEmpty( );
	}
	idStr			  model		= "model probe_model\n{\nmesh models/jk2/probe.md5mesh\n";
	const char *const clips[]	= { "BOTH_STAND1",	 "BOTH_STAND2",	 "BOTH_PAIN1", "BOTH_RUN1START",
									"BOTH_RUN1STOP", "BOTH_ATTACK1", "BOTH_RUN1" };
	const char *const aliases[] = { "idle", "stand2", "pain", "flight_start", "flight_stop", "attack", "flight" };
	for ( int i = 0; success && i < int( sizeof( clips ) / sizeof( clips[ 0 ] ) ); ++i ) {
		const idStr stem   = idStr( "probe_" ) + aliases[ i ];
		const int	before = owned.Num( );
		ExportSkeletal( base, mesh, skeleton, stem, NULL, clips[ i ], NULL, 0.0f, false, &owned );
		success = owned.Num( ) > before;
		model += va( "anim %s models/jk2/%s.md5anim\n", aliases[ i ], stem.c_str( ) );
	}
	model += "}\nentityDef probe_media\n{\n\"model\" \"probe_model\"\n";
	model += va( "\"probe_muzzle_joint\" \"%s\"\n", muzzle.joint.c_str( ) );
	model += va( "\"probe_muzzle_offset\" \"%.9g %.9g %.9g\"\n", double( muzzle.offset.x ), double( muzzle.offset.y ),
				 double( muzzle.offset.z ) );
	model += media;
	model += "}\n";
	if ( success && PublishGeneratedFile( soundDeclaration, sounds.c_str( ), sounds.Length( ) ) ) {
		owned.Append( soundDeclaration );
		if ( PublishGeneratedFile( definition, model.c_str( ), model.Length( ) ) ) {
			common->Printf( "jkxQ3Convert: exported JK2 probe mesh, muzzle, seven clips and seven cues\n" );
			return;
		}
	}
	for ( int i = owned.Num( ) - 1; i >= 0; --i ) {
		fileSystem->RemoveFileChecked( owned[ i ] );
	}
	common->Warning( "jkxQ3Convert: JK2 probe bundle failed; incomplete owned outputs removed" );
}

// Retail effects/probeexplosion1.efx uses two leg meshes and separate sprite
// images. Leave retail media in the local conversion, like the actor model.
static void ExportJK2ProbeDebris( const char *base ) {
	static const char *const legs[]	  = { "probe_droid_bigleg", "probe_droid_smleg" };
	assetSet_t				 assets;
	if ( !OpenSources( base, assets ) ) {
		return;
	}
	idList<idStr> owned;
	idDict		  images;
	bool		  success = PublishEffectMaterial( assets, "materials/jk2/probe_explosion.mtr", probeExplosionMaterial,
												   largeEffect, images, owned, false );
	for ( const char *leg : legs ) {
		if ( !success ) {
			break;
		}
		const idStr source = idStr( "models/players/droids/" ) + leg + ".md3";
		success			   = ExportStaticMd3( base, source, leg, &owned );
	}
	if ( !success ) {
		for ( int i = owned.Num( ) - 1; i >= 0; --i ) {
			fileSystem->RemoveFileChecked( owned[ i ] );
		}
		return;
	}
	common->Printf( "jkxQ3Convert: exported Imperial probe explosion media\n" );
}

static void ExportJK2SentryModel( const char *base ) {
	const char *const mesh	   = "models/players/sentry/model.glm";
	const char *const skeleton = "models/players/sentry/sentry.gla";
	const idStr		  output   = "def/sentry_model.def";
	if ( fileSystem->ReadFile( output, NULL ) >= 0 || fileSystem->ReadFile( output + ".pending", NULL ) >= 0 ) {
		common->Warning( "jkxQ3Convert: JK2 sentry model bundle already exists" );
		return;
	}

	idList<idStr> owned;
	skeletalAttachment_t muzzles[ 3 ] = { { "*flash1", idStr( ), vec3_origin, ang_zero },
										  { "*flash2", idStr( ), vec3_origin, ang_zero },
										  { "*flash03", idStr( ), vec3_origin, ang_zero } };
	ExportSkeletal( base, mesh, skeleton, "sentry", NULL, NULL, "-", 0.0f, false, &owned, muzzles, NULL, NULL,
					int( sizeof( muzzles ) / sizeof( muzzles[ 0 ] ) ) );
	bool			  success	 = owned.Num( ) > 0;
	idStr			  definition = "model sentry_model\n{\nmesh models/jk2/sentry.md5mesh\n";
	const char *const clips[]	 = { "BOTH_STAND1",	  "BOTH_WALK1",		   "BOTH_ATTACK1",
									 "BOTH_POWERUP1", "BOTH_FLY_SHIELDED", "BOTH_SLEEP1" };
	const char *const aliases[]	 = { "idle", "walk", "attack", "powerup", "shield", "sleep" };
	for ( int i = 0; success && i < int( sizeof( clips ) / sizeof( clips[ 0 ] ) ); ++i ) {
		const idStr stem   = idStr( "sentry_" ) + aliases[ i ];
		const int	before = owned.Num( );
		ExportSkeletal( base, mesh, skeleton, stem, NULL, clips[ i ], NULL, 0.0f, false, &owned );
		success = owned.Num( ) > before;
		definition += va( "anim %s models/jk2/%s.md5anim\n", aliases[ i ], stem.c_str( ) );
	}
	definition += "}\nentityDef sentry_muzzles\n{\n";
	for ( int i = 0; i < int( sizeof( muzzles ) / sizeof( muzzles[ 0 ] ) ); ++i ) {
		const skeletalAttachment_t &muzzle = muzzles[ i ];
		definition += va( "\"sentry_muzzle_joint_%d\" \"%s\"\n", i + 1, muzzle.joint.c_str( ) );
		definition += va( "\"sentry_muzzle_offset_%d\" \"%.9g %.9g %.9g\"\n", i + 1, double( muzzle.offset.x ),
						  double( muzzle.offset.y ), double( muzzle.offset.z ) );
	}
	definition += "}\n";
	if ( success && PublishGeneratedFile( output, definition.c_str( ), definition.Length( ) ) ) {
		common->Printf( "jkxQ3Convert: exported native JK2 sentry mesh and six authored clips\n" );
		return;
	}
	for ( int i = owned.Num( ) - 1; i >= 0; --i ) {
		fileSystem->RemoveFileChecked( owned[ i ] );
	}
	common->Warning( "jkxQ3Convert: JK2 sentry model bundle failed; incomplete owned outputs removed" );
}

enum npcVoiceSource_t {
	NPC_VOICE_REGULAR,
	NPC_VOICE_COMBAT,
	NPC_VOICE_EXTRA,
	NPC_VOICE_JEDI,
	NPC_VOICE_SOURCE_COUNT
};

struct npcVoiceCue_t {
	const char		*category;
	const char		*sample;
	npcVoiceSource_t source;
	bool			 numbered;
	bool			 unnumberedFallback = false;
};

static bool ReadNpcVoiceDirectories( const idList<unsigned char> &bytes, const char *profile,
									 idStr ( &directories )[ NPC_VOICE_SOURCE_COUNT ] ) {
	idLexer lexer;
	lexer.SetFlags( LEXFL_NOERRORS | LEXFL_NOWARNINGS | LEXFL_NOSTRINGCONCAT | LEXFL_NOSTRINGESCAPECHARS );
	if ( !lexer.LoadMemory( reinterpret_cast<const char *>( bytes.Ptr( ) ), bytes.Num( ) - 1, "ext_data/npcs.cfg" ) ) {
		return false;
	}
	idToken token;
	bool	found = false;
	while ( lexer.ReadToken( &token ) ) {
		if ( !lexer.ExpectTokenString( "{" ) ) {
			return false;
		}
		if ( token.Icmp( profile ) == 0 ) {
			found = true;
			break;
		}
		if ( !lexer.SkipBracedSection( false ) ) {
			return false;
		}
	}
	if ( !found ) {
		return false;
	}
	const char *const keys[ NPC_VOICE_SOURCE_COUNT ] = { "snd", "sndcombat", "sndextra", "sndjedi" };
	while ( lexer.ReadToken( &token ) ) {
		if ( token == "}" ) {
			if ( directories[ NPC_VOICE_COMBAT ].IsEmpty( ) ) {
				directories[ NPC_VOICE_COMBAT ] = directories[ NPC_VOICE_REGULAR ];
			}
			return !lexer.HadError( ) && !directories[ NPC_VOICE_REGULAR ].IsEmpty( );
		}
		for ( int field = 0; field < NPC_VOICE_SOURCE_COUNT; ++field ) {
			if ( token.Icmp( keys[ field ] ) != 0 ) {
				continue;
			}
			idToken value;
			// Retail NPC definitions can repeat sound fields. The final value wins.
			if ( !lexer.ReadTokenOnLine( &value ) || !ScoreIdentifier( value, directories[ field ] ) ) {
				return false;
			}
			break;
		}
		if ( !lexer.SkipRestOfLine( ) ) {
			return false;
		}
	}
	return false;
}

static bool ExportNpcVoiceCue( assetSet_t &assets, const char *profile, const npcVoiceCue_t &cue,
							   const idStr &directory, idStr &defs, idStr &declarations, idDict &samples,
							   idList<idStr> &owned, uint64_t &output, uint64_t &work, const idStr &prefix ) {
	idStr	  waves;
	const int variants = cue.numbered ? 5 : 1;
	for ( int index = 0; !directory.IsEmpty( ) && index < variants + int( cue.unnumberedFallback ); ++index ) {
		const int  variant	= index + 1;
		const bool fallback = index == variants;
		if ( fallback && !waves.IsEmpty( ) ) {
			break;
		}
		idStr sample = cue.sample;
		if ( cue.numbered && !fallback ) {
			sample += va( "%d", variant );
		}
		const idStr		 member = idStr( "sound/chars/" ) + directory + "/misc/" + sample;
		assetReference_t reference;
		if ( !assets.Find( member + ".wav", reference ) && !assets.Find( member + ".mp3", reference ) ) {
			continue;
		}
		// Profiles and categories can resolve to the same retail cue. Count
		// reused samples too, but roll back only files created by this bundle.
		idStr wave = samples.GetString( reference.name );
		if ( wave.IsEmpty( ) ) {
			constexpr uint64_t limit = 2u * 1024u * 1024u;
			if ( samples.GetNumKeyVals( ) >= 512 ) {
				return false;
			}
			if ( !prefix.IsEmpty( ) ) {
				// Refresh stages an isolated copy without changing shader paths.
				wave			 = RetailWavePath( reference.name );
				const idStr dest = prefix + wave;
				if ( !ExportResolvedSound( assets, reference, dest, limit, &output, &work ) ) {
					return false;
				}
				owned.Append( dest );
			} else if ( !BindRetailSound( assets, reference, wave, owned, limit, &output, &work ) ) {
				return false;
			}
			samples.Set( reference.name, wave );
		}
		waves += wave + "\n";
	}
	if ( waves.IsEmpty( ) ) {
		common->Printf( "jkxQ3Convert: optional retail NPC voice absent: %s/%s\n", profile, cue.category );
		return true;
	}
	const idStr shader = idStr( "jkx/npc/" ) + profile + "/" + cue.category;
	defs += va( "\"%s\" \"%s\"\n", cue.category, shader.c_str( ) );
	declarations += shader + "\n{\nminDistance 80\nmaxDistance 1200\nvolumeDb 0\n" + waves + "}\n";
	return true;
}

// Reborn variants share their retail voice directory. Export one profile per distinct voice.
static const char *const npcVoiceActors[]	 = { "stormtrooper", "stofficer", "stcommander", "imperial",
												 "jan",			 "tavion",	  "luke" };
static const char *const shadowVoiceActors[] = { "shadowtrooper", "shadowtrooper2" };
static const char *const jediVoiceActors[]	 = { "desann", "reborn", "rebornfencer", "rebornboss" };

struct npcVoiceBundle_t {
	const char		  *command;
	const char		  *stem;
	const char *const *actors;
	int				   count;
	bool			   useRetailDirectory;
};

static const npcVoiceBundle_t npcVoiceBundles[] = {
	{ "jk2-npc-voices", "npc_voices", npcVoiceActors, int( sizeof( npcVoiceActors ) / sizeof( npcVoiceActors[ 0 ] ) ),
	  false },
	{ "jk2-shadow-voices", "shadow_voices", shadowVoiceActors,
	  int( sizeof( shadowVoiceActors ) / sizeof( shadowVoiceActors[ 0 ] ) ), true },
	{ "jk2-jedi-voices", "jedi_voices", jediVoiceActors,
	  int( sizeof( jediVoiceActors ) / sizeof( jediVoiceActors[ 0 ] ) ), true } };

static void ExportJK2NpcVoices( const char *base, const npcVoiceBundle_t &bundle, bool refresh ) {
	const idStr prefix	   = refresh ? va( "voice-refresh/%s/", bundle.stem ) : "";
	const idStr definition = prefix + va( "def/%s.def", bundle.stem );
	const idStr sounds	   = prefix + va( "sound/%s.sndshd", bundle.stem );
	if ( fileSystem->ReadFile( definition, NULL ) >= 0 || fileSystem->ReadFile( definition + ".pending", NULL ) >= 0 ||
		 fileSystem->ReadFile( sounds, NULL ) >= 0 || fileSystem->ReadFile( sounds + ".pending", NULL ) >= 0 ) {
		common->Warning( "jkxQ3Convert: JK2 NPC voice bundle already exists" );
		return;
	}
	assetSet_t			  assets;
	assetReference_t	  reference;
	idList<unsigned char> metadata;
	if ( !OpenSources( base, assets ) || !assets.Find( "ext_data/npcs.cfg", reference ) ||
		 !assets.Read( reference, metadata, 512u * 1024u ) || metadata.Num( ) == 0 ||
		 memchr( metadata.Ptr( ), 0, metadata.Num( ) ) != NULL ) {
		common->Warning( "jkxQ3Convert: cannot read retail ext_data/npcs.cfg for NPC voices" );
		return;
	}
	char hash[ 65 ];
	HashSourceBytes( metadata, hash );
	metadata.Append( 0 );
	// Source channels from JK2 cgame cg_players.cpp and game AI_Stormtrooper.cpp.
	const npcVoiceCue_t cues[] = {
		{ "pain25", "pain25", NPC_VOICE_REGULAR, false },	  { "pain50", "pain50", NPC_VOICE_REGULAR, false },
		{ "pain75", "pain75", NPC_VOICE_REGULAR, false },	  { "pain100", "pain100", NPC_VOICE_REGULAR, false },
		{ "falling", "falling1", NPC_VOICE_REGULAR, false },  { "death", "death", NPC_VOICE_REGULAR, true },
		{ "battle", "anger", NPC_VOICE_COMBAT, true },		  { "chase", "chase", NPC_VOICE_EXTRA, true },
		{ "cover", "cover", NPC_VOICE_EXTRA, true },		  { "lost", "lost", NPC_VOICE_EXTRA, true },
		{ "outflank", "outflank", NPC_VOICE_EXTRA, true },	  { "sound", "sound", NPC_VOICE_EXTRA, true },
		{ "anger", "anger", NPC_VOICE_COMBAT, true },		  { "victory", "victory", NPC_VOICE_COMBAT, true },
		{ "choke", "choke", NPC_VOICE_COMBAT, true },		  { "pushed", "pushed", NPC_VOICE_COMBAT, true },
		{ "ffturn", "ffturn", NPC_VOICE_COMBAT, false },	  { "ffwarn", "ffwarn", NPC_VOICE_COMBAT, false },
		{ "detected", "detected", NPC_VOICE_EXTRA, true },	  { "escaping", "escaping", NPC_VOICE_EXTRA, true },
		{ "giveup", "giveup", NPC_VOICE_EXTRA, true },		  { "look", "look", NPC_VOICE_EXTRA, true },
		{ "sight", "sight", NPC_VOICE_EXTRA, true },		  { "confuse", "confuse", NPC_VOICE_COMBAT, true },
		{ "suspicious", "suspicious", NPC_VOICE_EXTRA, true } };
	const npcVoiceCue_t duelistCues[] = {
		{ "sound", "sound", NPC_VOICE_EXTRA, true },		 { "cover", "cover", NPC_VOICE_EXTRA, true },
		{ "ffturn", "ffturn", NPC_VOICE_COMBAT, false },	 { "ffwarn", "ffwarn", NPC_VOICE_COMBAT, false },
		{ "anger", "anger", NPC_VOICE_COMBAT, true },		 { "gloat", "gloat", NPC_VOICE_JEDI, true },
		{ "pain25", "pain25", NPC_VOICE_REGULAR, false },	 { "pain50", "pain50", NPC_VOICE_REGULAR, false },
		{ "pain75", "pain75", NPC_VOICE_REGULAR, false },	 { "pain100", "pain100", NPC_VOICE_REGULAR, false },
		{ "falling", "falling1", NPC_VOICE_REGULAR, false }, { "death", "death", NPC_VOICE_REGULAR, true },
		{ "taunt", "taunt", NPC_VOICE_JEDI, true, true },	 { "battle", "jdetected", NPC_VOICE_JEDI, true },
		{ "chase", "jchase", NPC_VOICE_JEDI, true },		 { "lost", "jlost", NPC_VOICE_JEDI, true },
		{ "combat", "combat", NPC_VOICE_JEDI, true },		 { "deflect", "deflect", NPC_VOICE_JEDI, true },
		{ "confuse", "confuse", NPC_VOICE_COMBAT, true },	 { "victory", "victory", NPC_VOICE_COMBAT, true },
		{ "pushed", "pushed", NPC_VOICE_COMBAT, true },		 { "jump", "jump1", NPC_VOICE_REGULAR, false },
		{ "land", "land1", NPC_VOICE_REGULAR, false },		 { "choke", "choke", NPC_VOICE_COMBAT, true },
		{ "gasp", "gasp", NPC_VOICE_REGULAR, false },		 { "pushfail", "pushfail", NPC_VOICE_JEDI, false } };
	idStr		  defs = va( "// Retail ext_data/npcs.cfg SHA-256 %s\n", hash );
	idStr		  declarations;
	idDict		  samples;
	idList<idStr> owned;
	uint64_t	  output  = 64u * 1024u * 1024u;
	uint64_t	  work	  = bspSettings_t( ).maximumReferences;
	bool		  success = true;
	for ( int i = 0; i < bundle.count; ++i ) {
		const char *profile = bundle.actors[ i ];
		idStr		directories[ NPC_VOICE_SOURCE_COUNT ];
		if ( !ReadNpcVoiceDirectories( metadata, profile, directories ) ) {
			common->Warning( "jkxQ3Convert: missing or invalid JK2 NPC profile '%s'", profile );
			success = false;
			break;
		}
		if ( bundle.useRetailDirectory ) {
			profile = directories[ NPC_VOICE_REGULAR ].c_str( );
		}
		defs += va( "entityDef voice_%s\n{\n", profile );
		const bool duelist =
			bundle.useRetailDirectory || idStr::Cmp( profile, "tavion" ) == 0 || idStr::Cmp( profile, "luke" ) == 0;
		if ( duelist ) {
			defs += "\"combat_chatter\" \"taunt\"\n";
			defs += "\"debounce_min\" \"5000\"\n\"debounce_max\" \"10000\"\n\"team_debounce\" \"6000\"\n";
		}
		const npcVoiceCue_t *selectedCues = duelist ? duelistCues : cues;
		const int			 cueCount	  = duelist ? int( sizeof( duelistCues ) / sizeof( duelistCues[ 0 ] ) )
													: int( sizeof( cues ) / sizeof( cues[ 0 ] ) );
		for ( int cueIndex = 0; cueIndex < cueCount; ++cueIndex ) {
			const npcVoiceCue_t &cue = selectedCues[ cueIndex ];
			if ( !ExportNpcVoiceCue( assets, profile, cue, directories[ cue.source ], defs, declarations, samples,
									 owned, output, work, prefix ) ) {
				success = false;
				break;
			}
		}
		defs += "}\n";
		if ( !success ) {
			break;
		}
	}
	if ( success && !declarations.IsEmpty( ) &&
		 PublishGeneratedFile( sounds, declarations.c_str( ), declarations.Length( ) ) ) {
		owned.Append( sounds );
		if ( PublishGeneratedFile( definition, defs.c_str( ), defs.Length( ) ) ) {
			common->Printf( "jkxQ3Convert: exported %d native JK2 NPC voice profiles and %d retail samples\n",
							bundle.count, samples.GetNumKeyVals( ) );
			return;
		}
	}
	for ( int i = owned.Num( ) - 1; i >= 0; --i ) {
		fileSystem->RemoveFileChecked( owned[ i ] );
	}
	common->Warning( "jkxQ3Convert: JK2 NPC voice export failed; incomplete owned outputs removed" );
}

static void ExportJK2SentrySounds( const char *base ) {
	const idStr output = "sound/jk2_sentry.sndshd";
	if ( fileSystem->ReadFile( output, NULL ) >= 0 || fileSystem->ReadFile( output + ".pending", NULL ) >= 0 ) {
		common->Warning( "jkxQ3Convert: JK2 sentry sound bundle already exists" );
		return;
	}
	assetSet_t assets;
	if ( !OpenSources( base, assets ) ) {
		return;
	}
	const char *const sources[] = { "sentry_hover_1_lp.wav",
									"sentry_hover_2_lp.wav",
									"sentry_shield_open.mp3",
									"sentry_shield_close.mp3",
									"sentry_pain.mp3",
									"sentry_explo.mp3",
									"talk1.wav",
									"talk2.wav",
									"talk3.wav" };
	const char *const names[]	= { "hover_idle", "hover_combat", "shield_open", "shield_close", "pain",
									"death",	  "talk1",		  "talk2",		 "talk3" };
	idList<idStr>	  owned;
	idStr			  declaration;
	uint64_t		  outputBudget = 8u * 1024u * 1024u;
	uint64_t		  workBudget   = bspSettings_t( ).maximumReferences;
	bool			  success	   = true;
	for ( int i = 0; success && i < int( sizeof( sources ) / sizeof( sources[ 0 ] ) ); ++i ) {
		const idStr		 source = idStr( "sound/chars/sentry/misc/" ) + sources[ i ];
		const idStr		 name	= idStr( "sentry_" ) + names[ i ];
		idStr			 sample;
		assetReference_t reference;
		success = ResolveIcarusSound( assets, source, reference ) &&
				  BindRetailSound( assets, reference, sample, owned, 1024u * 1024u, &outputBudget, &workBudget );
		if ( !success ) {
			common->Warning( "jkxQ3Convert: cannot export sentry sound '%s'", source.c_str( ) );
			break;
		}
		if ( i < 6 ) {
			declaration += name + "\n{\n";
			if ( i < 2 ) {
				declaration += "looping\n";
			}
			declaration += sample + "\n}\n";
		} else {
			if ( i == 6 ) {
				declaration += "sentry_chatter\n{\n";
			}
			declaration += sample + "\n";
		}
	}
	declaration += "}\n";
	if ( success && PublishGeneratedFile( output, declaration.c_str( ), declaration.Length( ) ) ) {
		common->Printf( "jkxQ3Convert: exported nine JK2 sentry sounds and seven native sound shaders\n" );
		return;
	}
	for ( int i = owned.Num( ) - 1; i >= 0; --i ) {
		fileSystem->RemoveFileChecked( owned[ i ] );
	}
	common->Warning( "jkxQ3Convert: JK2 sentry sound export failed; incomplete owned outputs removed" );
}

static bool ExportMouseActor( assetSet_t &assets, idList<idStr> &owned ) {
	const char		  definition[] = "entityDef mouse_droid\n{\n"
									 "\"spawnclass\" \"jkxMouseDroid\"\n"
									 "\"inherit\" \"mouse_actor\"\n"
									 "\"model\" \"models/jk2/base_mouse.lwo\"\n"
									 "\"mins\" \"-8 -8 0\"\n"
									 "\"maxs\" \"8 8 16\"\n"
									 "\"health\" \"10\"\n}\n";
	idStr			  sounds	   = "mouse_chatter\n{\n";
	const char *const cues[]	   = { "mousego1", "mousego2", "mousego3", "death1",
									   "pain25",   "pain50",   "pain75",   "pain100" };
	for ( int i = 0; i < int( sizeof( cues ) / sizeof( cues[ 0 ] ) ); ++i ) {
		idStr			 sample;
		const idStr		 path	= va( "sound/chars/mouse/misc/%s.mp3", cues[ i ] );
		assetReference_t reference;
		if ( !ResolveIcarusSound( assets, path, reference ) ||
			 !BindRetailSound( assets, reference, sample, owned, 1024u * 1024u, NULL, NULL ) ) {
			return false;
		}
		if ( i == 3 ) {
			sounds += "}\n";
		}
		if ( i < 3 ) {
			sounds += sample + "\n";
		} else {
			sounds += va( "mouse_%s\n{\n%s\n}\n", cues[ i ], sample.c_str( ) );
		}
	}
	const idStr soundDecl = "sound/mouse_actor.sndshd";
	if ( !PublishGeneratedFile( soundDecl, sounds.c_str( ), sounds.Length( ) ) ) {
		return false;
	}
	owned.Append( soundDecl );
	return PublishGeneratedFile( "def/base_mouse.def", definition, sizeof( definition ) - 1 );
}

static void ExportJK2BaseMouse( const char *base, bool actorOnly ) {
	const idStr output = "def/base_mouse.def";
	if ( !actorOnly && fileSystem->ReadFile( output, NULL ) >= 0 ) {
		common->Warning( "jkxQ3Convert: Base mouse bundle output already exists" );
		return;
	}
	idList<idStr>	 owned;
	const idStr		 soundDecl = "sound/mouse_motor.sndshd";
	assetSet_t		 assets;
	assetReference_t reference;
	if ( !OpenSources( base, assets ) ) {
		return;
	}
	if ( actorOnly ) {
		if ( ExportMouseActor( assets, owned ) ) {
			common->Printf( "jkxQ3Convert: exported JK2 mouse actor data\n" );
		} else {
			common->Warning( "jkxQ3Convert: mouse actor export failed" );
		}
		return;
	}
	if ( !ResolveIcarusSound( assets, "sound/chars/mouse/misc/mouse_lp.wav", reference ) ||
		 fileSystem->ReadFile( soundDecl, NULL ) >= 0 ) {
		common->Warning( "jkxQ3Convert: mouse motor source missing or outputs already exist" );
		return;
	}
	idStr motor;
	bool  success = BindRetailSound( assets, reference, motor, owned, 16u * 1024u * 1024u, NULL, NULL );
	if ( success ) {
		const idStr declaration = "mouse_motor\n{\nlooping\n" + motor + "\n}\n";
		success					= PublishGeneratedFile( soundDecl, declaration.c_str( ), declaration.Length( ) );
	}
	if ( success ) {
		owned.Append( soundDecl );
		success = ExportStaticMd3( base, "models/players/mouse/lower.md3", "base_mouse", &owned ) &&
				  ExportMouseActor( assets, owned );
	}
	if ( success ) {
		common->Printf( "jkxQ3Convert: exported native JK2 Base mouse bundle\n" );
		return;
	}
	for ( int i = 0; i < owned.Num( ); ++i ) {
		fileSystem->RemoveFileChecked( owned[ i ] );
	}
	common->Warning( "jkxQ3Convert: JK2 Base mouse bundle failed; incomplete owned outputs removed" );
}

#include "Q3GridExport.inl"

static void ExportForceLightningAsset( const char *base ) {
	idStr		image = "textures/jk2/force_lightning.jpg";
	idStrList	owned;
	const char *material = "materials/jk2/force_lightning.mtr";
	const char *shader	 = "jkx/force/lightning";
	if ( !RefreshFileSlotAvailable( image ) || !RefreshFileSlotAvailable( material ) ||
		 declManager->FindMaterial( shader, false ) != NULL ) {
		common->Warning( "jkxQ3Convert: Force lightning asset output or material name already exists" );
		return;
	}
	assetSet_t			  assets;
	assetReference_t	  source;
	idList<unsigned char> bytes;
	if ( !OpenSources( base, assets ) || !assets.Find( "gfx/misc/lightning3.jpg", source ) ||
		 !assets.Read( source, bytes, 1024u * 1024u ) || !PublishOwnedImage( source, bytes, image, "", owned ) ) {
		common->Warning( "jkxQ3Convert: cannot export retail Force lightning texture" );
		return;
	}
	const idStr declaration = va( "%s\n{\ntranslucent\nnoShadows\ntwoSided\n"
								  "{\nblend add\nmap %s\nscroll time * 3, 0\ncolored\n}\n}\n",
								  shader, image.c_str( ) );
	if ( !PublishGeneratedFile( material, declaration.c_str( ), declaration.Length( ) ) ) {
		if ( owned.Num( ) ) {
			fileSystem->RemoveFileChecked( owned[ 0 ] );
		}
		common->Warning( "jkxQ3Convert: cannot export native Force lightning material" );
		return;
	}
	const idMaterial *verified =
		DeclManager_RegisterFile( material, DECL_MATERIAL ) ? declManager->FindMaterial( shader, false ) : NULL;
	if ( verified == NULL || verified->TestMaterialFlag( MF_DEFAULTED ) ||
		 idStr::Icmp( verified->GetFileName( ), material ) != 0 ) {
		fileSystem->RemoveFileChecked( material );
		if ( owned.Num( ) ) {
			fileSystem->RemoveFileChecked( owned[ 0 ] );
		}
		common->Warning( "jkxQ3Convert: native Force lightning material did not parse" );
		return;
	}
	common->Printf( "jkxQ3Convert: exported native Force lightning using retail lightning3 texture\n" );
}

static void ExportGeneratorSparks( const char *base ) {
	idStr		image = "textures/jk2/generator_sparks.jpg";
	idStrList	owned;
	const idStr material	 = "materials/jk2/generator_sparks.mtr";
	const idStr effect		 = "effects/jk2/generator_sparks.fx";
	const char	effectText[] = "effect effects/jk2/generator_sparks\n{\nsize 128\n"
							   "spawner \"arc\" { count 1,1 locked electricity { duration 0.15,0.225 blend add "
							   "fork 1 jitterRate 0.04 jitterSize 3,5,5 material \"jkx/generator/sparks\"\n"
							   "start { size { point 5 } tint { point 1,1,1 } fade { point 1 } "
							   "length { line 0,0,0,0,0,0 useEndOrigin } }\n"
							   "motion { size { envelope linear } fade { envelope linear } }\n"
							   "end { size { point 1 } fade { point 0 } } } } }\n";
	const idStr paths[]		 = { image, material, effect };
	for ( const idStr &path : paths ) {
		if ( !RefreshFileSlotAvailable( path ) ) {
			common->Warning( "jkxQ3Convert: generator sparks output already exists: %s", path.c_str( ) );
			return;
		}
	}
	assetSet_t			  assets;
	assetReference_t	  source;
	idList<unsigned char> bytes;
	if ( !OpenSources( base, assets ) || !assets.Find( "gfx/misc/blueline.jpg", source ) ||
		 !assets.Read( source, bytes, 1024u * 1024u ) ) {
		common->Warning( "jkxQ3Convert: missing retail generator spark image" );
		return;
	}
	if ( !PublishOwnedImage( source, bytes, image, "", owned ) ) {
		common->Warning( "jkxQ3Convert: cannot export retail generator spark image" );
		return;
	}
	const idStr materialText = "jkx/generator/sparks\n{\ntranslucent\nnoShadows\ntwoSided\n"
							   "{ blend add map " +
							   image + " colored }\n}\n";
	uint64_t	output		 = materialText.Length( ) + sizeof( effectText ) - 1;
	if ( PublishSceneMedia( material, materialText.c_str( ), materialText.Length( ), output, owned ) &&
		 PublishSceneMedia( effect, effectText, sizeof( effectText ) - 1, output, owned ) &&
		 DeclManager_RegisterFile( material, DECL_MATERIAL ) && DeclManager_RegisterFile( effect, DECL_EFFECT ) ) {
		const idDecl *decl = declManager->FindType( DECL_EFFECT, "effects/jk2/generator_sparks", false );
		if ( decl != NULL && decl->GetState( ) != DS_DEFAULTED ) {
			common->Printf( "jkxQ3Convert: exported generator sparks using the retail blueLine texture\n" );
			return;
		}
	}
	for ( int i = owned.Num( ) - 1; i >= 0; --i ) {
		fileSystem->RemoveFileChecked( owned[ i ] );
	}
	common->Warning( "jkxQ3Convert: could not export generator sparks" );
}

#include "Q3BeamMedia.inl"
#include "Q3BossEffects.inl"

static void ExportFixedBeamAsset( const char *base, bool coreBeam = false ) {
	idStr		image = coreBeam ? "textures/jk2/core_beam.jpg" : "textures/jk2/target_beam.jpg";
	idStrList	owned;
	const idStr material	= coreBeam ? "materials/jk2/core_beam.mtr" : "materials/jk2/target_beam.mtr";
	const char *shader		= coreBeam ? "jkx/target_beam/core" : "jkx/target_beam/red";
	const char *retailImage = coreBeam ? "gfx/misc/whiteline2.jpg" : "gfx/effects/redline.jpg";
	if ( fileSystem->ReadFile( image, NULL ) >= 0 || fileSystem->ReadFile( image + ".pending", NULL ) >= 0 ||
		 fileSystem->ReadFile( material, NULL ) >= 0 || fileSystem->ReadFile( material + ".pending", NULL ) >= 0 ) {
		common->Warning( "jkxQ3Convert: fixed beam asset output already exists" );
		return;
	}
	assetSet_t			  assets;
	assetReference_t	  source;
	idList<unsigned char> bytes;
	if ( !OpenSources( base, assets ) || !assets.Find( retailImage, source ) ||
		 !assets.Read( source, bytes, 1024u * 1024u ) || !PublishOwnedImage( source, bytes, image, "", owned ) ) {
		common->Warning( "jkxQ3Convert: cannot export retail fixed beam texture" );
		return;
	}
	const idStr declaration = va( "%s\n{\ntranslucent\nnoShadows\ntwoSided\n"
								  "{\nblend add\nmap %s\nclamp\n%s}\n}\n",
								  shader, image.c_str( ), coreBeam ? "colored\n" : "" );
	if ( !PublishGeneratedFile( material, declaration.c_str( ), declaration.Length( ) ) ) {
		if ( owned.Num( ) ) {
			fileSystem->RemoveFileChecked( owned[ 0 ] );
		}
		common->Warning( "jkxQ3Convert: cannot export native fixed beam material" );
		return;
	}
	const idMaterial *verified =
		DeclManager_RegisterFile( material, DECL_MATERIAL ) ? declManager->FindMaterial( shader, false ) : NULL;
	if ( verified == NULL || verified->TestMaterialFlag( MF_DEFAULTED ) ||
		 idStr::Icmp( verified->GetFileName( ), material ) != 0 ) {
		fileSystem->RemoveFileChecked( material );
		if ( owned.Num( ) ) {
			fileSystem->RemoveFileChecked( owned[ 0 ] );
		}
		common->Warning( "jkxQ3Convert: native fixed beam material did not parse" );
		return;
	}
	if ( coreBeam ) {
		common->Printf( "jkxQ3Convert: exported core beam using retail whiteLine2 texture\n" );
	} else if ( !ExportTargetBeamMedia( assets, false ) ) {
		fileSystem->RemoveFileChecked( material );
		if ( owned.Num( ) ) {
			fileSystem->RemoveFileChecked( owned[ 0 ] );
		}
		common->Warning( "jkxQ3Convert: could not export target beam effects" );
	} else {
		common->Printf( "jkxQ3Convert: exported native fixed beam using retail redline texture\n" );
	}
}

#include "Q3BespinExport.inl"

#include "Q3LightRefresh.inl"

static bool HasArsenalAsset( const char *path ) {
#ifdef JKX_SETUP
	if ( idStr::CheckExtension( path, ".wav" ) ) {
		bool found = false;
		if ( !InstalledSound( path, found ) ) {
			return false;
		}
		if ( found ) {
			return true;
		}
	}
#endif
	return fileSystem->ReadFile( path, NULL ) > 0;
}

static bool HasPlayerBryarBundle( ) {
	for ( const char *path : playerBryarRequired ) {
		if ( !HasArsenalAsset( path ) ) {
			common->Warning( "jkxQ3Convert: player Bryar requires '%s'", path );
			return false;
		}
	}
	return true;
}

static bool HasPlayerBryarSceneBundle( ) {
	if ( !HasPlayerBryarBundle( ) ) {
		return false;
	}
	for ( const char *path : playerBryarSamples ) {
		if ( !HasArsenalAsset( path ) ) {
			common->Warning( "jkxQ3Convert: run jk2-player-bryar before scene export; missing '%s'", path );
			return false;
		}
	}
	for ( const char *path : playerBryarOutputs ) {
		if ( fileSystem->ReadFile( path, NULL ) <= 0 ) {
			common->Warning( "jkxQ3Convert: run jk2-player-bryar before scene export; missing '%s'", path );
			return false;
		}
	}
	return true;
}

static void ExportJK2PlayerBryar( const char *base ) {
	if ( !HasPlayerBryarBundle( ) ) {
		return;
	}
	for ( const char *path : playerBryarOutputs ) {
		if ( fileSystem->ReadFile( path, NULL ) >= 0 ||
			 fileSystem->ReadFile( idStr( path ) + ".pending", NULL ) >= 0 ) {
			common->Warning( "jkxQ3Convert: player Bryar output already exists: '%s'", path );
			return;
		}
	}
	assetSet_t assets;
	if ( !OpenSources( base, assets ) ) {
		return;
	}
	const char *const sourceSounds[] = { "sound/weapons/bryar/alt_fire.mp3", "sound/weapons/bryar/altcharge.mp3" };
	const char *const sourceImages[] = { "gfx/effects/bryarfrontflash.jpg", "gfx/effects/bryarsideflash.jpg",
										 "gfx/effects/bryar_blob.tga", "gfx/hud/w_icon_briar.tga",
										 "gfx/effects/whiteglow.jpg" };
	uint64_t		  outputBudget	 = 2u * 1024u * 1024u;
	uint64_t		  workBudget	 = bspSettings_t( ).maximumReferences;
	int				  written		 = 0;
	idStrList		  owned;
	idStr			  sound;
	const char *const shaders[] = { "bryar_player_alt_fire", "bryar_player_charge" };
	bool			  bound		= true;
	for ( int i = 0; i < 2; ++i ) {
		assetReference_t reference;
		idStr			 sample;
		if ( !ResolveIcarusSound( assets, sourceSounds[ i ], reference ) ||
			 !BindRetailSound( assets, reference, sample, owned, 256u * 1024u, &outputBudget, &workBudget ) ) {
			bound = false;
			break;
		}
		sound += va( "%s\n{\n%s\n}\n", shaders[ i ], sample.c_str( ) );
	}
	idStr images[ 5 ];
	bound				  = bound && BindWeaponImages( assets, owned, sourceImages, images, 128u * 1024u );
	const idStr materials = va( "jkx/bryar/front\n{\ntranslucent\nnoShadows\ntwoSided\n"
								"{\nblend add\nmap %s\nclamp\nvertexColor\n}\n}\n"
								"jkx/bryar/side\n{\ntranslucent\nnoShadows\ntwoSided\n"
								"{\nblend add\nmap %s\nclamp\nvertexColor\n}\n}\n"
								"jkx/bryar/blob\n{\ntranslucent\nnoShadows\ntwoSided\n"
								"{\nblend add\nmap %s\nclamp\nvertexColor\n}\n}\n"
								"jkx/bryar/bolt_core\n{\ntranslucent\nnoShadows\ntwoSided\n"
								"{\nif parm6 == 0\nblend blend\nmap %s\nclamp\ncolored\n}\n"
								"{\nif parm6 > 0\nblend blend\nmap %s\nclamp\nvertexColor\nrgb parm6\n}\n}\n"
								"jkx/bryar/bolt_glow\n{\ntranslucent\nnoShadows\ntwoSided\n"
								"{\nif parm6 == 0\nblend add\nmap %s\nclamp\ncolored\n}\n"
								"{\nif parm6 > 0\nblend add\nmap %s\nclamp\nvertexColor\nrgb parm6\n}\n}\n",
								images[ 0 ].c_str( ), images[ 1 ].c_str( ), images[ 2 ].c_str( ), images[ 2 ].c_str( ),
								images[ 2 ].c_str( ), images[ 4 ].c_str( ), images[ 4 ].c_str( ) ) +
							WeaponIconStage( "bryar", images[ 3 ] );
	// Range midpoints from effects/bryar/shot.efx and crackleshot.efx.
	static const char definition[] =
		"entityDef player_bryar\n{\n\"inherit\" \"player_marine\"\n"
		"\"def_weapon0\" \"weapon_bryar\"\n\"weapon\" \"weapon_bryar\"\n"
		"\"ammo_blaster\" \"300\"\n\"max_ammo_blaster\" \"300\"\n}\n"
		"entityDef bryar_view_style\n{\n\"viewoffset\" \"0 0 0\"\n}\n"
		"entityDef weapon_bryar\n{\n\"inherit\" \"weapon_blaster\"\n"
		"\"weaponclass\" \"jkxWeaponBryar\"\n\"model_view\" \"bryar_view_model\"\n"
		"\"model_world\" \"bryar_world_model\"\n\"joint_attach\" \"PST_ATTACHER\"\n"
		"\"joint_view_barrel\" \"tag_flash\"\n\"joint_view_flash\" \"tag_flash\"\n"
		"\"def_viewStyle\" \"bryar_view_style\"\n\"def_viewStyle1\" \"bryar_view_style\"\n"
		"\"flashColor\" \"0.85 0.65 0.1\"\n\"flashViewOffset\" \"0 0 0\"\n"
		"\"launchFromBarrel\" \"1\"\n\"zoomFov\" \"-1\"\n\"clipSize\" \"0\"\n"
		"\"ammoType\" \"ammo_blaster\"\n\"ammoRequired\" \"1\"\n\"fireRate\" \"0.4\"\n\"altFireRate\" \"0.4\"\n"
		"\"def_projectile\" \"bryar_player_projectile\"\n"
		"\"def_altprojectile\" \"bryar_player_projectile_alt\"\n"
		"\"def_npcprojectile\" \"bryar_imperial_projectile\"\n"
		"\"snd_fire\" \"bryar_primary\"\n\"snd_alt_fire\" \"bryar_player_alt_fire\"\n"
		"\"snd_charge\" \"bryar_player_charge\"\n\"inv_icon\" \"textures/jk2/bryar_icon\"\n"
		"\"fx_muzzleflash\" \"effects/jk2/bryar_flash.fx\"\n"
		"\"fx_altmuzzleflash\" \"effects/jk2/bryar_altflash.fx\"\n"
		"\"fx_muzzleflash_world\" \"\"\n\"fx_altmuzzleflash_world\" \"\"\n}\n"
		"entityDef bryar_player_projectile\n{\n\"corpse_impacts\" \"1\"\n\"inherit\" \"projectile_blaster\"\n"
		"\"spawnclass\" \"jkxBoltProjectile\"\n\"def_bolt\" \"bolt_bryar\"\n"
		"\"def_damage\" \"damage_bryar_player\"\n\"def_splash_damage\" \"\"\n"
		"\"velocity\" \"1800 0 0\"\n\"fuse\" \"10\"\n\"snd_fly\" \"\"\n"
		"\"fx_fly\" \"\"\n\"model\" \"\"\n\"mtr_light_shader\" \"lights/defaultPointLight\"\n"
		"\"light_radius\" \"96\"\n\"light_color\" \"0.85 0.65 0.1\"\n"
		"\"fx_impact\" \"effects/jk2/bryar_impact.fx\"\n}\n"
		"entityDef bryar_player_projectile_alt\n{\n\"inherit\" \"bryar_player_projectile\"\n"
		"\"def_bolt_charged\" \"bolt_bryar_charge\"\n}\n"
		"entityDef bolt_bryar\n{\n\"layers\" \"3\"\n"
		"\"layer0_extent\" \"8 -80 1\"\n\"layer0_color\" \"1 1 1 0.65\"\n"
		"\"layer0_material\" \"jkx/bryar/bolt_core\"\n"
		"\"layer1_extent\" \"16 -90 2.25\"\n\"layer1_color\" \"0.85 0.65 0.1 0.9\"\n"
		"\"layer1_material\" \"jkx/bryar/bolt_glow\"\n"
		"\"layer2_sprite\" \"1\"\n\"layer2_extent\" \"-8 0 3.4\"\n"
		"\"layer2_color\" \"0.85 0.65 0.1 1\"\n\"layer2_material\" \"jkx/bryar/bolt_glow\"\n}\n"
		"entityDef bolt_bryar_charge\n{\n\"inherit\" \"bolt_bryar\"\n\"layers\" \"5\"\n"
		"\"layer3_extent\" \"20 -100 7.75\"\n\"layer3_color\" \"0.9 0.75 0.3 0.4\"\n"
		"\"layer3_material\" \"jkx/bryar/bolt_glow\"\n"
		"\"layer4_sprite\" \"1\"\n\"layer4_extent\" \"-8 0 13.4\"\n"
		"\"layer4_color\" \"0.45 0.35 0.05 1\"\n\"layer4_material\" \"jkx/bryar/bolt_glow\"\n}\n"
		"entityDef damage_bryar_player\n{\n\"impact_push\" \"300\"\n\"inherit\" \"damage_blaster\"\n\"damage\" "
		"\"14\"\n\"scaleEntityDamage\" \"1\"\n}\n";
	const char *const effectNames[]	 = { "flash", "altflash", "impact" };
	const char *const effectImages[] = { "front", "side", "blob" };
	const char *const effectSizes[]	 = { "6,6", "10,10", "8,8" };
	const char *const effectTimes[]	 = { "0.08,0.08", "0.13,0.13", "0.16,0.16" };
	const char *const texts[]		 = { sound.c_str( ), materials.c_str( ) };
	if ( bound ) {
		for ( const char *text : texts ) {
			if ( !PublishGeneratedFile( playerBryarOutputs[ written ], text, strlen( text ) ) ) {
				break;
			}
			++written;
		}
	}
	if ( written == 2 ) {
		// Use the original sprite images. Native BSE sprites approximate Raven's EFX envelopes.
		for ( int i = 0; i < 3; ++i ) {
			idStr effect = va( "effect effects/jk2/bryar_%s\n{\nsize 128\n"
							   "spawner \"sprite\"\n{\ncount 1,1\nsprite\n{\n"
							   "duration %s\nblend add\nmaterial \"jkx/bryar/%s\"\n"
							   "start { size { point %s } fade { point 1 } }\n"
							   "motion { fade { envelope linear } }\nend { fade { point 0 } }\n}\n}\n}\n",
							   effectNames[ i ], effectTimes[ i ], effectImages[ i ], effectSizes[ i ] );
			if ( !PublishGeneratedFile( playerBryarOutputs[ written ], effect.c_str( ), effect.Length( ) ) ) {
				break;
			}
			++written;
		}
	}
	if ( written == 5 && PublishGeneratedFile( playerBryarOutputs[ written ], definition, sizeof( definition ) - 1 ) ) {
		common->Printf( "jkxQ3Convert: exported native player Bryar definitions, retail sounds and bolt profiles\n" );
		return;
	}
	for ( int i = owned.Num( ) - 1; i >= 0; --i ) {
		fileSystem->RemoveFileChecked( owned[ i ] );
	}
	for ( int i = owned.Num( ) - 1; i >= 0; --i ) {
		fileSystem->RemoveFileChecked( owned[ i ] );
	}
	while ( written > 0 ) {
		--written;
		if ( !fileSystem->RemoveFileChecked( playerBryarOutputs[ written ] ) ) {
			common->Warning( "jkxQ3Convert: cannot remove failed Bryar output '%s'", playerBryarOutputs[ written ] );
		}
	}
	for ( int i = owned.Num( ) - 1; i >= 0; --i ) {
		fileSystem->RemoveFileChecked( owned[ i ] );
	}
	common->Warning( "jkxQ3Convert: player Bryar asset bundle export failed" );
}

static void ExportJK2PostHallExplosions( const char *base ) {
	static const char *const sounds[]  = { "sound/weapons/rocket/hit_wall.wav",
										   "sound/weapons/explosions/explosion_huge3.mp3" };
	static const char *const images[]  = { "gfx/exp/rocket_3.jpg", "gfx/misc/exp01_2.jpg", "gfx/misc/steam2.jpg" };
	static const char *const outputs[] = {
		"textures/jk2/post_hall_rocket.jpg",
		"textures/jk2/post_hall_glow.jpg",
		"textures/jk2/post_hall_dust.jpg",
		"sound/post_hall_explosions.sndshd",
		"materials/jk2/post_hall_explosions.mtr",
		POST_HALL_EXPLOSIONS[ 0 ],
		POST_HALL_EXPLOSIONS[ 1 ],
		POST_HALL_EXPLOSIONS[ 2 ],
	};
	for ( const char *path : outputs ) {
		if ( fileSystem->ReadFile( path, NULL ) >= 0 ||
			 fileSystem->ReadFile( idStr( path ) + ".pending", NULL ) >= 0 ) {
			common->Warning( "jkxQ3Convert: Post hall explosion output already exists: '%s'", path );
			return;
		}
	}
	assetSet_t assets;
	if ( !OpenSources( base, assets ) ) {
		return;
	}
	uint64_t outputBudget = 2u * 1024u * 1024u;
	uint64_t workBudget	  = bspSettings_t( ).maximumReferences;
	idStrList owned;
	idStr	  samples[ 2 ];
	bool	  success = true;
	for ( int i = 0; i < 2 && success; ++i ) {
		assetReference_t reference;
		success = ResolveIcarusSound( assets, sounds[ i ], reference ) &&
				  BindRetailSound( assets, reference, samples[ i ], owned, 256u * 1024u, &outputBudget, &workBudget );
	}
	idStr bindings[ 3 ];
	int written = 0;
	if ( success ) {
		for ( const char *source : images ) {
			assetReference_t reference;
			idList<byte>	 bytes;
			bindings[ written ] = outputs[ written ];
			if ( !assets.Find( source, reference ) || !assets.Read( reference, bytes, 128u * 1024u ) ||
				 !PublishOwnedImage( reference, bytes, bindings[ written ], "", owned ) ) {
				break;
			}
			++written;
		}
	}
	const idStr		  soundDecls = "post_hall_rocket\n{\nminDistance 345.6\nmaxDistance 595.6\n" + samples[ 0 ] +
								   "\n}\n"
								   "post_hall_ion_rocket\n{\nminDistance 691.2\nmaxDistance "
								   "1191.2\n" +
								   samples[ 0 ] +
								   "\n}\n"
								   "post_hall_huge3\n{\nminDistance 345.6\nmaxDistance 595.6\n" +
								   samples[ 1 ] + "\n}\n";
	const idStr		  materialDecls = "jkx/hall_explosion/rocket\n{\ntranslucent\nnoShadows\ntwoSided\n"
									  "{\nblend add\nmap " +
									  bindings[ 0 ] +
									  "\nclamp\nvertexColor\n}\n}\n"
									  "jkx/hall_explosion/glow\n{\ntranslucent\nnoShadows\ntwoSided\n"
									  "{\nblend add\nmap " +
									  bindings[ 1 ] +
									  "\nclamp\nvertexColor\n}\n}\n"
									  "jkx/hall_explosion/dust\n{\ntranslucent\nnoShadows\ntwoSided\n"
									  "{\nblend add\nmap " +
									  bindings[ 2 ] + "\nclamp\nvertexColor\n}\n}\n";
	const char *const decls[]		= { soundDecls.c_str( ), materialDecls.c_str( ) };
	if ( written == 3 ) {
		for ( const char *decl : decls ) {
			if ( !PublishGeneratedFile( outputs[ written ], decl, int( strlen( decl ) ) ) ) {
				break;
			}
			++written;
		}
	}
	if ( written == 5 ) {
		// Raven's per-particle distribution, animated rocket material, decals and light are not reproduced by these sprites.
		static const struct {
			const char *name;
			const char *blastMaterial;
			const char *blastCount;
			const char *blastStart;
			const char *blastLife;
			const char *blastSize;
			const char *blastBounds;
			const char *smokeCount;
			const char *smokeStart;
			const char *smokeLife;
			const char *smokeSize;
			const char *smokeBounds;
			const char *cues;
		} recipes[] = {
			{ "huge", "rocket", "60,60", "0,1", "1.15,1.15", "128,128", "-60,-120,-120,180,120,120", "10,10", "0.3,0.3",
			  "1.5,2.5", "100,100", "0,-100,-100,120,100,100",
			  "sound \"rocket1\" { soundShader \"post_hall_rocket\" }\n"
			  "sound \"rocket2\" { soundShader \"post_hall_rocket\" }\n" },
			{ "small", "glow", "5,5", "0,0.15", "0.7,2", "36,36", "0,-20,-20,5,20,20", "6,6", "0.05,0.3", "1.5,3",
			  "44,44", "0,-25,-25,20,25,25", "" },
			{ "ion", "rocket", "35,35", "0,1.5", "1.15,1.15", "128,128", "-60,-120,-120,180,120,120", "8,8", "1.3,1.5",
			  "1.8,2.5", "100,100", "0,-100,-100,120,100,100",
			  "sound \"rocket\" { soundShader \"post_hall_ion_rocket\" }\n"
			  "sound \"boom2\" { soundShader \"post_hall_huge3\" }\n" },
		};

		for ( int i = 0; i < 3; ++i ) {
			idStr effect =
				va( "effect effects/jk2/post_hall_%s\n{\nsize 256\n"
					"spawner \"blast\"\n{\nstart %s\ncount %s\nsprite\n{\nduration %s\nblend add\n"
					"material \"jkx/hall_explosion/%s\"\n"
					"start { position { box %s } size { point %s } fade { point 0.8 } }\n"
					"motion { fade { envelope linear } }\nend { fade { point 0 } }\n}\n}\n"
					"spawner \"smoke\"\n{\nstart %s\ncount %s\nsprite\n{\nduration %s\nblend add\n"
					"material \"jkx/hall_explosion/dust\"\n"
					"start { position { box %s } velocity { box 5,-12,-12,24,12,12 } size { point %s } fade { point "
					"0.28 } }\n"
					"motion { fade { envelope linear } }\nend { fade { point 0 } }\n}\n}\n%s}\n",
					recipes[ i ].name, recipes[ i ].blastStart, recipes[ i ].blastCount, recipes[ i ].blastLife,
					recipes[ i ].blastMaterial, recipes[ i ].blastBounds, recipes[ i ].blastSize,
					recipes[ i ].smokeStart, recipes[ i ].smokeCount, recipes[ i ].smokeLife, recipes[ i ].smokeBounds,
					recipes[ i ].smokeSize, recipes[ i ].cues );
			if ( !PublishGeneratedFile( outputs[ written ], effect.c_str( ), effect.Length( ) ) ) {
				break;
			}
			++written;
		}
	}
	if ( written == int( sizeof( outputs ) / sizeof( outputs[ 0 ] ) ) ) {
		common->Printf( "jkxQ3Convert: exported Post hall explosion cues and native sprite approximations\n" );
		return;
	}
	for ( int i = owned.Num( ) - 1; i >= 0; --i ) {
		fileSystem->RemoveFileChecked( owned[ i ] );
	}
	while ( written > 3 ) {
		--written;
		if ( !fileSystem->RemoveFileChecked( outputs[ written ] ) ) {
			common->Warning( "jkxQ3Convert: cannot remove failed Post hall explosion output '%s'", outputs[ written ] );
		}
	}
	common->Warning( "jkxQ3Convert: Post hall explosion bundle export failed" );
}

static const char *const e11EffectOutputs[] = {
	"materials/jk2/e11_effects.mtr", "effects/jk2/e11_flash.fx",  "def/e11_effects.def",
};

static void ExportJK2E11Effects( const char *base ) {
	for ( const char *path : e11EffectOutputs ) {
		if ( fileSystem->ReadFile( path, NULL ) >= 0 ||
			 fileSystem->ReadFile( idStr( path ) + ".pending", NULL ) >= 0 ) {
			common->Warning( "jkxQ3Convert: E-11 effect output already exists: %s", path );
			return;
		}
	}
	assetSet_t assets;
	if ( !OpenSources( base, assets ) ) {
		return;
	}
	// Raven effects/blaster/shot.efx and muzzle_flash.efx use these retail
	// images. Native beam widths and colors use the authored range midpoints.
	const char *const images[] = { "gfx/effects/blaster_blob.tga", "gfx/effects/whiteglow.jpg",
								   "gfx/effects/blasterfrontflash.jpg" };
	idStrList		  owned;
	idStr			  bindings[ 3 ];
	const bool		  bound		= BindWeaponImages( assets, owned, images, bindings, 128u * 1024u );
	const idStr		  materials = va( "jkx/e11/core\n{\ntranslucent\nnoShadows\ntwoSided\n"
									  "{\nif parm6 == 0\nblend blend\nmap %s\nclamp\ncolored\n}\n"
									  "{\nif parm6 > 0\nblend blend\nmap %s\nclamp\nvertexColor\nrgb parm6\n}\n}\n"
									  "jkx/e11/glow\n{\ntranslucent\nnoShadows\ntwoSided\n"
									  "{\nif parm6 == 0\nblend add\nmap %s\nclamp\ncolored\n}\n"
									  "{\nif parm6 > 0\nblend add\nmap %s\nclamp\nvertexColor\nrgb parm6\n}\n}\n"
									  "jkx/e11/flash\n{\ntranslucent\nnoShadows\ntwoSided\n"
									  "{\nblend add\nmap %s\nclamp\nvertexColor\n}\n}\n",
									  bindings[ 0 ].c_str( ), bindings[ 0 ].c_str( ), bindings[ 1 ].c_str( ),
									  bindings[ 1 ].c_str( ), bindings[ 2 ].c_str( ) );
	const char flash[]		= "effect effects/jk2/e11_flash\n{\nsize 128\nspawner \"flash\"\n{\ncount 1,1\nsprite\n{\n"
							  "duration 0.03,0.03\nblend add\nmaterial \"jkx/e11/flash\"\n"
							  "start { size { point 18.5,18.5 } fade { point 0.9 } }\n"
							  "motion { fade { envelope linear } }\nend { fade { point 0.5 } }\n}\n}\n}\n";
	const char definition[] = "entityDef bolt_e11\n{\n\"layers\" \"3\"\n"
							  "\"layer0_extent\" \"8 -80 1.5\"\n\"layer0_color\" \"1 1 1 0.65\"\n"
							  "\"layer0_material\" \"jkx/e11/core\"\n"
							  "\"layer1_extent\" \"16 -90 4.5\"\n\"layer1_color\" \"0.75 0.1 0.1 0.9\"\n"
							  "\"layer1_material\" \"jkx/e11/glow\"\n"
							  "\"layer2_sprite\" \"1\"\n\"layer2_extent\" \"-5 0 3.4\"\n"
							  "\"layer2_color\" \"0.8 0.075 0.075 1\"\n\"layer2_material\" \"jkx/e11/glow\"\n}\n"
							  "entityDef e11_bolt_projectile\n{\n\"inherit\" \"projectile_blaster\"\n"
							  "\"spawnclass\" \"jkxBoltProjectile\"\n\"def_bolt\" \"bolt_e11\"\n"
							  "\"fx_fly\" \"\"\n\"model\" \"\"\n"
							  "\"mtr_light_shader\" \"lights/defaultPointLight\"\n\"light_radius\" \"96\"\n"
							  "\"light_color\" \"0.75 0.1 0.1\"\n"
							  "\"mins\" \"-1 -1 -1\"\n\"maxs\" \"1 1 1\"\n\"shield_reflectable\" \"1\"\n}\n";
	int		   written		= 0;
	const char *const texts[]	   = { materials.c_str( ), flash, definition };
	if ( bound ) {
		for ( const char *data : texts ) {
			if ( !PublishGeneratedFile( e11EffectOutputs[ written ], data, strlen( data ) ) ) {
				break;
			}
			++written;
		}
	}
	if ( written == 3 ) {
		common->Printf( "jkxQ3Convert: exported native E-11 bolt layers and muzzle flash\n" );
		return;
	}
	while ( written > 0 ) {
		if ( !fileSystem->RemoveFileChecked( e11EffectOutputs[ --written ] ) ) {
			common->Warning( "jkxQ3Convert: cannot remove failed E-11 effect output '%s'",
							 e11EffectOutputs[ written ] );
		}
	}
	common->Warning( "jkxQ3Convert: E-11 effect export failed" );
}

static void ExportJK2TurretAudio( const char *base ) {
	const idStr descriptor = "sound/turret_fire.sndshd";
	if ( fileSystem->ReadFile( descriptor, NULL ) >= 0 ) {
		return;
	}
	const char *const source[] = { "sound/weapons/blaster/fire.wav", "sound/weapons/emplaced/fire.wav" };
	bool			  complete = true;
	const char *const shader[] = { "ceiling_turret_fire", "emplaced_fire" };
	assetSet_t		  assets;
	if ( !OpenSources( base, assets ) ) {
		return;
	}
	idList<idStr> owned;
	idStr		  definition;
	uint64_t	  outputBudget = 2u * 1024u * 1024u;
	uint64_t	  workBudget   = bspSettings_t( ).maximumReferences;
	for ( int i = 0; i < int( sizeof( source ) / sizeof( source[ 0 ] ) ); ++i ) {
		assetReference_t reference;
		idStr			 wave;
		if ( !ResolveIcarusSound( assets, source[ i ], reference ) ||
			 !BindRetailSound( assets, reference, wave, owned, 1024u * 1024u, &outputBudget, &workBudget ) ) {
			complete = false;
			break;
		}
		definition += va( "%s\n{\n%s\n}\n", shader[ i ], wave.c_str( ) );
	}
	if ( complete && PublishGeneratedFile( descriptor, definition.c_str( ), definition.Length( ) ) ) {
		return;
	}
	for ( int i = 0; i < owned.Num( ); ++i ) {
		fileSystem->RemoveFileChecked( owned[ i ] );
	}
	common->Warning( "jkxQ3Convert: failed to export JK2 turret firing sounds" );
}

// CG_DrawInvenSelect resolves INGAME_<classname>. ITEM_BINOCULARS is
// already published by the datapad. The other four MP keys are distinct.
static bool ExportOutcastHoldables( const char *base ) {
	static const char *const keys[] = { "ITEM_SEEKER", "ITEM_SHIELD", "ITEM_MEDPAC", "ITEM_SENTRY_GUN" };
	const int				 count	= sizeof( keys ) / sizeof( keys[ 0 ] );
	jk2ObjectiveText_t		 entries[ count ];
	assetSet_t				 assets;
	if ( !OpenSources( base, assets ) || !ReadJK2ObjectiveText( assets, "strip/sp_ingame.sp", entries, keys, count ) ) {
		return false;
	}
	idStr					 materials;
	static const char *const names[] = { "seeker", "shieldwall" };
	for ( const char *name : names ) {
		const idStr		 source = va( "gfx/hud/i_icon_%s.tga", name );
		assetReference_t ref;
		idList<byte>	 bytes;
		idStr			 path;
		if ( !assets.Find( source, ref ) || !assets.Read( ref, bytes, 4u * 1024u * 1024u ) ||
			 !SharedSource( source, bytes, "image", path ) ) {
			return false;
		}
		void	 *prior	 = NULL;
		const int length = fileSystem->ReadFile( path, &prior );
		if ( length >= 0 ) {
			const bool same = prior && length == bytes.Num( ) && !memcmp( prior, bytes.Ptr( ), length );
			if ( prior ) {
				fileSystem->FreeFile( prior );
			}
			if ( !same ) {
				return false;
			}
		} else if ( !PublishGeneratedFile( path, bytes.Ptr( ), bytes.Num( ) ) ) {
			return false;
		}
		materials +=
			va( "jk2/classic/%s\n{\nnoShadows\n{\nblend blend\nclamp\nmap %s\ncolored\n}\n}\n", name, path.c_str( ) );
	}
	for ( int i = 0; i < jk2ObjectiveLanguageCount; ++i ) {
		idStr table = "{\n";
		for ( const jk2ObjectiveText_t &entry : entries ) {
			if ( entry.texts[ 0 ].IsEmpty( ) ) {
				return false;
			}
			if ( !entry.texts[ i ].IsEmpty( ) ) {
				AppendJK2ObjectiveString( table, entry.stringId, entry.texts[ i ] );
			}
		}
		table += "}\n";
		const idStr output = va( "strings/%s_jk2_holdables_datapad.lang", jk2ObjectiveLanguages[ i ].language );
		if ( !PublishGeneratedFile( "q3campaign/" + output, table.c_str( ), table.Length( ) ) ) {
			return false;
		}
		common->Printf( "jkxQ3Convert: campaign output %s\n", output.c_str( ) );
	}
	if ( !PublishGeneratedFile( "q3campaign/materials/jk2/holdables.mtr", materials.c_str( ), materials.Length( ) ) ) {
		return false;
	}
	common->Printf( "jkxQ3Convert: campaign output materials/jk2/holdables.mtr\n" );
	return true;
}

// Local retail media for the classic Outcast HUD. See Raven's CG_RegisterGraphics.
static bool ExportHudImageBounded( assetSet_t &assets, idStrList &owned, const idStr &source, idStr &path,
								   const char *folder, uint64_t byteLimit );

static bool ExportDatapadArt( assetSet_t &assets ) {
	idStrList owned;
	// The retail frame alone is 4 MiB plus its TGA header and footer.
	const uint64_t			 byteLimit = 8u * 1024u * 1024u;
	static const char *const icons[]   = {
		"gfx/menus/cursor1.tga",		   "gfx/menus/dp_arrow_l.tga",		  "gfx/menus/dp_arrow_lon.tga",
		"gfx/menus/dp_arrow_r.tga",		   "gfx/menus/dp_arrow_ron.tga",	  "gfx/hud/datapad2.tga",
		"gfx/hud/prong_off.tga",		   "gfx/hud/prong_on_w.tga",		  "gfx/hud/prong_on_i.tga",
		"gfx/hud/prong_on_f.tga",		   "gfx/hud/f_icon_heal.tga",		  "gfx/hud/f_icon_speed.tga",
		"gfx/hud/f_icon_push.tga",		   "gfx/hud/f_icon_pull.tga",		  "gfx/hud/f_icon_telepathy.tga",
		"gfx/hud/f_icon_grip.tga",		   "gfx/hud/f_icon_l1.tga",			  "gfx/hud/f_icon_levitation.tga",
		"gfx/hud/f_icon_saber_attack.tga", "gfx/hud/f_icon_saber_defend.tga", "gfx/hud/f_icon_saber_throw.tga",
	};
	// Inventory uses the item materials. The retained UI reads these images directly.
	for ( const char *source : icons ) {
		idStr path;
		if ( !ExportHudImageBounded( assets, owned, source, path, NULL, byteLimit ) ||
			 path != idStr( "textures/jk2/" ) + source ) {
			return false;
		}
	}

	struct strip_t {
		const char *name;
		const char *background;
		const char *noise;
	};

	static const strip_t strips[] = {
		{ "weapons", "gfx/hud/background.tga", "gfx/hud/static_gold.jpg" },
		{ "inventory", "gfx/hud/background_i.tga", "gfx/hud/static_green.jpg" },
		{ "force", "gfx/hud/background_f.tga", "gfx/hud/static4.jpg" },
	};
	// Outcast datapad selection strips alternate the slow passes at 3 Hz.
	idStr materials = "table datapadStaticPulse { snap { 1, 0 } }\n";
	for ( const strip_t &strip : strips ) {
		idStr background;
		idStr noise;
		if ( !ExportHudImageBounded( assets, owned, strip.background, background, NULL, byteLimit ) ||
			 !ExportHudImageBounded( assets, owned, strip.noise, noise, NULL, byteLimit ) ) {
			return false;
		}
		materials += idStr( "jk2/datapad/" ) + strip.name + "\n{\n{\nblend blend\nclamp\nmap " + background + "\n}\n";
		const idStr stage = "{\nblend gl_one, gl_one_minus_src_color\nmap " + noise + "\nscroll time * ";
		materials += stage + "0.3, 0\nrgb datapadStaticPulse[time * 3 + 0.5]\n}\n";
		materials += stage + "-0.3, 0\nrgb datapadStaticPulse[time * 3]\n}\n";
		materials += stage + "1, 0\n}\n";
		materials += stage + "-1, 0\n}\n}\n";
	}
	return PublishGeneratedFile( "materials/jk2/datapad.mtr", materials.c_str( ), materials.Length( ) );
}

static void ExportClassicDatapad( const char *base ) {
	assetSet_t assets;
	if ( !OpenSources( base, assets ) ) {
		return;
	}
	static const char *const ingame[] = { "WEAPON_SABER",
										  "WEAPON_BRYAR_PISTOL",
										  "WEAPON_BLASTER",
										  "WEAPON_DISRUPTOR",
										  "WEAPON_BOWCASTER",
										  "WEAPON_REPEATER",
										  "WEAPON_DEMP2",
										  "WEAPON_FLECHETTE",
										  "WEAPON_ROCKET_LAUNCHER",
										  "WEAPON_THERMAL",
										  "WEAPON_TRIP_MINE",
										  "WEAPON_DET_PACK",
										  "WEAPON_STUN_BATON",
										  "OBJECTIVES",
										  "OBJNONE",
										  "EMPTY_INV",
										  "NONE",
										  "ITEM_BINOCULARS",
										  "ITEM_BACTA",
										  "ITEM_SEEKER",
										  "ITEM_SENTRY_GUN",
										  "ITEM_LA_GOGGLES",
										  "ITEM_SECURITY_KEY",
										  "ITEM_GOODIE_KEY",
										  "NEURO_SAAV_DESC",
										  "BACTA_DESC",
										  "INQUISITOR_DESC",
										  "PORTABLE_SENTRY_DESC",
										  "LA_GOGGLES_DESC",
										  "SECURITY_KEY_DP_DESC",
										  "GOODIE_KEY_DESC",
										  "SABER_DESC",
										  "BLASTER_PISTOL_DESC",
										  "BLASTER_RIFLE_DESC",
										  "DISRUPTOR_RIFLE_DESC",
										  "BOWCASTER_DESC",
										  "HEAVYREPEATER_DESC",
										  "DEMP2_DESC",
										  "FLECHETTE_DESC",
										  "MERR_SONN_DESC",
										  "THERMAL_DETONATOR_DESC",
										  "TRIP_MINE_DESC",
										  "DET_PACK_DESC",
										  "STUN_BATON_DESC",
										  "FORCE_HEAL_DESC",
										  "FORCE_SPEED_DESC",
										  "FORCE_PUSH_DESC",
										  "FORCE_PULL_DESC",
										  "FORCE_MIND_TRICK_DESC",
										  "FORCE_GRIP_DESC",
										  "FORCE_LIGHTNING_DESC",
										  "FORCE_JUMP_DESC",
										  "FORCE_SABER_OFFENSE_DESC",
										  "FORCE_SABER_DEFENSE_DESC",
										  "FORCE_SABER_THROW_DESC",
										  "HEAL2",
										  "SPEED2",
										  "PUSH2",
										  "PULL2",
										  "MINDTRICK2",
										  "GRIP2",
										  "LIGHTNING2",
										  "JUMP2",
										  "SABER_OFFENSE2",
										  "SABER_DEFENSE2",
										  "SABER_THROW2",
										  "FORCE_HEAL_LVL1_DESC",
										  "FORCE_HEAL_LVL2_DESC",
										  "FORCE_HEAL_LVL3_DESC",
										  "FORCE_SPEED_LVL1_DESC",
										  "FORCE_SPEED_LVL2_DESC",
										  "FORCE_SPEED_LVL3_DESC",
										  "FORCE_PUSH_LVL1_DESC",
										  "FORCE_PUSH_LVL2_DESC",
										  "FORCE_PUSH_LVL3_DESC",
										  "FORCE_PULL_LVL1_DESC",
										  "FORCE_PULL_LVL2_DESC",
										  "FORCE_PULL_LVL3_DESC",
										  "FORCE_MIND_TRICK_LVL1_DESC",
										  "FORCE_MIND_TRICK_LVL2_DESC",
										  "FORCE_MIND_TRICK_LVL3_DESC",
										  "FORCE_GRIP_LVL1_DESC",
										  "FORCE_GRIP_LVL2_DESC",
										  "FORCE_GRIP_LVL3_DESC",
										  "FORCE_LIGHTNING_LVL1_DESC",
										  "FORCE_LIGHTNING_LVL2_DESC",
										  "FORCE_LIGHTNING_LVL3_DESC",
										  "FORCE_JUMP_LVL1_DESC",
										  "FORCE_JUMP_LVL2_DESC",
										  "FORCE_JUMP_LVL3_DESC",
										  "FORCE_SABER_OFFENSE_LVL1_DESC",
										  "FORCE_SABER_OFFENSE_LVL2_DESC",
										  "FORCE_SABER_OFFENSE_LVL3_DESC",
										  "FORCE_SABER_DEFENSE_LVL1_DESC",
										  "FORCE_SABER_DEFENSE_LVL2_DESC",
										  "FORCE_SABER_DEFENSE_LVL3_DESC",
										  "FORCE_SABER_THROW_LVL1_DESC",
										  "FORCE_SABER_THROW_LVL2_DESC",
										  "FORCE_SABER_THROW_LVL3_DESC" };
	static const char *const menu0[]  = { "WEAPONS" };
	static const char *const menu1[]  = { "DP_MISSION", "INVENTORY", "DP_FORCE", "RESUME" };

	struct package_t {
		const char		  *path;
		const char *const *keys;
		int				   count;
	};

	const package_t packages[] = { { "strip/sp_ingame.sp", ingame, sizeof( ingame ) / sizeof( ingame[ 0 ] ) },
								   { "strip/menus0.sp", menu0, 1 },
								   { "strip/menus1.sp", menu1, 4 } };
	idStr			definition = "entityDef classic_datapad_text\n{\n";
	idStr			tables[ jk2ObjectiveLanguageCount ];
	for ( const package_t &package : packages ) {
		idList<jk2ObjectiveText_t> entries;
		entries.SetNum( package.count );
		if ( !ReadJK2ObjectiveText( assets, package.path, entries.Ptr( ), package.keys, package.count ) ) {
			common->Error( "Cannot parse datapad text from %s", package.path );
		}
		for ( int i = 0; i < package.count; ++i ) {
			const jk2ObjectiveText_t &entry = entries[ i ];
			if ( entry.texts[ 0 ].IsEmpty( ) ) {
				common->Error( "Missing datapad text %s in %s", package.keys[ i ], package.path );
			}
			definition += va( "\"%s\" \"#str_%d\"\n", package.keys[ i ], entry.stringId );
			// ExportOutcastHoldables publishes these same strip IDs for both modes.
			if ( !idStr::Icmp( package.keys[ i ], "ITEM_SEEKER" ) ||
				 !idStr::Icmp( package.keys[ i ], "ITEM_SENTRY_GUN" ) ) {
				continue;
			}
			for ( int language = 0; language < jk2ObjectiveLanguageCount; ++language ) {
				if ( !entry.texts[ language ].IsEmpty( ) ) {
					AppendJK2ObjectiveString( tables[ language ], entry.stringId, entry.texts[ language ] );
				}
			}
		}
	}
	if ( !ExportDatapadArt( assets ) ) {
		common->Error( "Cannot export Outcast datapad art" );
	}
	for ( int language = 0; language < jk2ObjectiveLanguageCount; ++language ) {
		const idStr table = idStr( "{\n" ) + tables[ language ] + "}\n";
		if ( !PublishGeneratedFile( va( "strings/%s_datapad.lang", jk2ObjectiveLanguages[ language ].language ),
									table.c_str( ), table.Length( ) ) ) {
			common->Error( "Cannot export datapad language %s", jk2ObjectiveLanguages[ language ].language );
		}
	}
	definition += "}\n";
	if ( !PublishGeneratedFile( "def/classic_datapad_text.def", definition.c_str( ), definition.Length( ) ) ) {
		common->Error( "Cannot export datapad declarations" );
	}
	common->Printf( "Exported classic datapad text and icons\n" );
}

#include "Q3ForceMenu.inl"
#include "Q3HudMenu.inl"

static bool PublishLoadingImage( const assetReference_t &ref, const idList<byte> &bytes, idStr &path ) {
#ifdef JKX_SETUP
	if ( InstalledImage( ref.name, bytes, path ) ) {
		return true;
	}
#endif
	idStr shared;
	if ( SharedSource( ref.name, bytes, "image", shared ) ) {
		path = shared;
	}
	return PublishGeneratedFile( path, bytes.Ptr( ), bytes.Num( ) );
}

static void ExportViewBorder( assetSet_t &assets ) {
	const char		*source = "gfx/2d/backtile.jpg";
	assetReference_t ref;
	idList<byte>	 bytes;
	if ( !assets.Find( source, ref ) || !assets.Read( ref, bytes, 4u * 1024u * 1024u ) ) {
		common->Error( "jkxQ3Convert: missing multiplayer view border %s", source );
	}
	idStr image = outputNamespace.Assets( "textures" ) + "classic/backtile.jpg";
	if ( !PublishLoadingImage( ref, bytes, image ) ) {
		common->Error( "jkxQ3Convert: cannot publish %s", image.c_str( ) );
	}
	// CG_TileClear repeats a 64-pixel tile. The HUD's normal clamp would stretch its outer texels.
	idStr material = outputNamespace.assets;
	material += "/classic/backtile\n{\nnoShadows\n{\nmap " + image + "\ncolored\n}\n}\n";
	// CG_LoadBar uses the same additive surround and caps in both arenas
	// and Academy SP. The shader named load_tick samples load_tick2.
	static const char *const sourceNames[] = { "mp_levelload", "load_tick_cap", "load_tick2" };
	for ( int i = 0; i < 3; ++i ) {
		const idStr	 file = idStr( sourceNames[ i ] ) + ".jpg";
		const idStr	 path = "gfx/hud/" + file;
		idList<byte> pixels;
		idStr		 texture;
		if ( !assets.Find( path, ref ) || !assets.Read( ref, pixels, 4194304 ) ) {
			common->Error( "jkxQ3Convert: missing loading media %s", path.c_str( ) );
		}
		texture = outputNamespace.Assets( "textures" ) + "classic/" + file;
		if ( !PublishLoadingImage( ref, pixels, texture ) ) {
			common->Error( "jkxQ3Convert: cannot publish %s", texture.c_str( ) );
		}
		material += idStr( outputNamespace.assets ) + "/classic/" + sourceNames[ i ] +
					"\n{\nnoShadows\n{\nblend add\nclamp\nmap " + texture + "\ncolored\n}\n}\n";
	}
	if ( !idStr::Icmp( outputNamespace.assets, "jk3" ) ) {
		// ui/loadscreen.menu uses a small campaign preview. Keep its source
		// aspect and let the existing border receipt own these images.
		idList<assetReference_t> shots;
		if ( !assets.List( "levelshots", ".jpg", shots, bspSettings_t( ), false ) ) {
			common->Error( "jkxQ3Convert: cannot enumerate Academy levelshots" );
		}
		for ( int i = -2; i < shots.Num( ); ++i ) {
			idStr path = i == -2 ? "gfx/menus/load_back.jpg" : i == -1 ? "menu/art/unknownmap.jpg" : shots[ i ].name;
			path.ToLower( );
			idStr name;
			path.ExtractFileBase( name );
			if ( name.IsEmpty( ) || name.Find( ".." ) >= 0 || name.Find( ' ' ) >= 0 ) {
				continue;
			}
			idList<byte> pixels;
			if ( !assets.Find( path, ref ) || !assets.Read( ref, pixels, 4194304 ) ) {
				common->Error( "jkxQ3Convert: missing Academy loading art %s", path.c_str( ) );
			}
			idStr texture;
			texture = outputNamespace.Assets( "textures" ) + "loading/" + name + ".jpg";
			if ( !PublishLoadingImage( ref, pixels, texture ) ) {
				common->Error( "jkxQ3Convert: cannot publish %s", texture.c_str( ) );
			}
			material += "jk3/loading/" + name + "\n{\nnoShadows\n{\nclamp\nmap " + texture + "\ncolored\n}\n}\n";
		}
	}
	const idStr output = outputNamespace.Assets( "materials" ) + "view_border.mtr";
	if ( !PublishGeneratedFile( output, material.c_str( ), material.Length( ) ) ) {
		common->Error( "jkxQ3Convert: cannot publish view border %s", output.c_str( ) );
	}
}

// Academy SP ui/hud.menu, datapad menus and cg_main.cpp.
#include "Q3Credits.inl"
#include "Q3Targeting.inl"
#include "Q3ItemArt.inl"
#include "Q3Portraits.inl"
#include "Q3Results.inl"

static void ExportAcademyHud( const char *base, const char *menuList ) {
	assetSet_t assets;
	if ( !OpenSources( base, assets ) ) {
		return;
	}
	ExportViewBorder( assets );
	idStrList labels;
	if ( !ExportForceLabels( assets, true, labels, true ) ) {
		common->Error( "jkxQ3Convert: missing Academy Force selector text" );
	}
	static const char *const sources[] = {
		"gfx/hud/hudleft.tga",
		"gfx/hud/message_off.tga",
		"gfx/hud/message_on.tga",
		"gfx/hud/saber_fast.tga",
		"gfx/hud/saber_med.tga",
		"gfx/hud/saber_strong.tga",
		"gfx/hud/objective_circle.tga",
		"gfx/hud/i_icon_bacta.tga",
		"gfx/hud/i_icon_goggles.tga",
		"gfx/hud/i_icon_sentrygun.tga",
		"gfx/hud/i_icon_seeker.tga",
		"gfx/hud/i_icon_zoom.tga",
		"gfx/hud/i_icon_goodie_key.tga",
		"gfx/hud/i_icon_security_key.tga",
		"gfx/hud/ammo_tic_1.tga",
		"gfx/hud/ammo_tic_2.tga",
		"gfx/hud/ammo_tic_3.tga",
		"gfx/hud/ammo_tic_4.tga",
		"gfx/hud/armor_tic_1.tga",
		"gfx/hud/armor_tic_2.tga",
		"gfx/hud/armor_tic_3.tga",
		"gfx/hud/armor_tic_4.tga",
		"gfx/hud/health_tic_1.tga",
		"gfx/hud/health_tic_2.tga",
		"gfx/hud/health_tic_3.tga",
		"gfx/hud/health_tic_4.tga",
		"gfx/hud/force_tic_1.tga",
		"gfx/hud/force_tic_2.tga",
		"gfx/hud/force_tic_3.tga",
		"gfx/hud/force_tic_4.tga",
		"gfx/hud/w_icon_lightsaber.tga",
		"gfx/hud/w_icon_briar.tga",
		"gfx/hud/w_icon_briar_na.tga",
		"gfx/hud/w_icon_blaster.tga",
		"gfx/hud/w_icon_blaster_na.tga",
		"gfx/hud/w_icon_blaster_pistol.tga",
		"gfx/hud/w_icon_blaster_pistol_na.tga",
		"gfx/hud/w_icon_c_rifle.tga",
		"gfx/hud/w_icon_c_rifle_na.tga",
		"gfx/hud/w_icon_melee.tga",
		"gfx/hud/w_icon_melee_na.tga",
		"gfx/hud/w_icon_disruptor.tga",
		"gfx/hud/w_icon_disruptor_na.tga",
		"gfx/hud/w_icon_bowcaster.tga",
		"gfx/hud/w_icon_bowcaster_na.tga",
		"gfx/hud/w_icon_repeater.tga",
		"gfx/hud/w_icon_repeater_na.tga",
		"gfx/hud/w_icon_demp2.tga",
		"gfx/hud/w_icon_demp2_na.tga",
		"gfx/hud/w_icon_flechette.tga",
		"gfx/hud/w_icon_flechette_na.tga",
		"gfx/hud/w_icon_merrsonn.tga",
		"gfx/hud/w_icon_merrsonn_na.tga",
		"gfx/hud/w_icon_thermal.tga",
		"gfx/hud/w_icon_thermal_na.tga",
		"gfx/hud/w_icon_tripmine.tga",
		"gfx/hud/w_icon_tripmine_na.tga",
		"gfx/hud/w_icon_detpack.tga",
		"gfx/hud/w_icon_detpack_na.tga",
		"gfx/hud/w_icon_stunbaton.tga",
		"gfx/hud/w_icon_stunbaton_na.tga",
		"gfx/mp/f_icon_lt_heal.tga",
		"gfx/mp/f_icon_levitation.tga",
		"gfx/mp/f_icon_speed.tga",
		"gfx/mp/f_icon_push.tga",
		"gfx/mp/f_icon_pull.tga",
		"gfx/mp/f_icon_lt_telepathy.tga",
		"gfx/mp/f_icon_dk_grip.tga",
		"gfx/mp/f_icon_dk_l1.tga",
		"gfx/mp/f_icon_dk_rage.tga",
		"gfx/mp/f_icon_lt_protect.tga",
		"gfx/mp/f_icon_lt_absorb.tga",
		"gfx/mp/f_icon_lt_healother.tga",
		"gfx/mp/f_icon_dk_forceother.tga",
		"gfx/mp/f_icon_dk_drain.tga",
		"gfx/mp/f_icon_sight.tga",
		"gfx/mp/f_icon_saber_throw.tga",
		"gfx/mp/f_icon_saber_defend.tga",
		"gfx/mp/f_icon_saber_attack.tga",
		"gfx/2d/numbers/t_zero.tga",
		"gfx/2d/numbers/t_one.tga",
		"gfx/2d/numbers/t_two.tga",
		"gfx/2d/numbers/t_three.tga",
		"gfx/2d/numbers/t_four.tga",
		"gfx/2d/numbers/t_five.tga",
		"gfx/2d/numbers/t_six.tga",
		"gfx/2d/numbers/t_seven.tga",
		"gfx/2d/numbers/t_eight.tga",
		"gfx/2d/numbers/t_nine.tga",
		"gfx/menus/datapad.jpg",
		"gfx/menus/cursor1.tga",
		"gfx/menus/dp_arrow_l.tga",
		"gfx/menus/dp_arrow_lon.tga",
		"gfx/menus/dp_arrow_r.tga",
		"gfx/menus/dp_arrow_ron.tga",
		"gfx/menus/scanlines.tga",
		"gfx/menus/menu_buttonback.jpg",
		"gfx/2d/battery.tga",
		// Academy multiplayer holdables from bg_itemlist, appended to preserve media indices.
		"gfx/hud/i_icon_shieldwall.tga",
		"gfx/hud/i_icon_big_bacta.tga",
		"gfx/hud/i_icon_jetpack.tga",
		"gfx/hud/i_icon_healthdisp.jpg",
		"gfx/hud/i_icon_ammodisp.jpg",
		"gfx/hud/i_icon_eweb.tga",
		"gfx/hud/i_icon_cloak.tga",
		// Academy MP pickup icons not already used by the selector.
		"gfx/mp/small_shield.tga",
		"gfx/mp/large_shield.tga",
		"gfx/hud/i_icon_medkit.tga",
		"gfx/hud/mpi_jlight.jpg",
		"gfx/hud/mpi_dklight.jpg",
		"gfx/hud/mpi_fboon.jpg",
		"gfx/hud/mpi_ysamari.tga",
		"gfx/hud/i_icon_battery.tga",
		"gfx/mp/ammo_power_cell.tga",
		"gfx/mp/ammo_metallic_bolts.tga",
		"gfx/mp/ammo_rockets.tga",
		"gfx/hud/mpi_rflag.tga",
		"gfx/hud/mpi_bflag.tga",
	};
	idStrList media;
	idStr materials;
	for ( const char *source : sources ) {
		idStr	  path;
		idStrList owned;
		if ( !ExportHudImage( assets, owned, source, path ) ) {
			common->Error( "jkxQ3Convert: cannot bind Academy HUD image %s", source );
		}
		idStr leaf;
		idStr( source ).ExtractFileName( leaf );
		leaf.StripFileExtension( );
		media.Append( va( "jk3/classic/%s", leaf.c_str( ) ) );
		materials += outputNamespace.assets;
		materials += "/classic/" + leaf + "\n{\nnoShadows\n{\n";
		if ( leaf == "scanlines" ) {
			materials += "blend gl_src_alpha, gl_one\nscale 1, 32\nscroll 0, time * 0.002\n";
		} else if ( leaf == "menu_buttonback" ) {
			materials += "blend add\nclamp\n";
		} else {
			materials += "blend blend\nclamp\n";
		}
		materials += "map " + path + "\ncolored\n}\n}\n";
	}
	const idStr output = outputNamespace.Assets( "materials" ) + "classic.mtr";
	if ( !PublishGeneratedFile( output, materials.c_str( ), materials.Length( ) ) ) {
		common->Error( "jkxQ3Convert: cannot publish %s", output.c_str( ) );
	}
	if ( !ExportCredits( assets ) || !ExportPortraits( assets ) || !ExportItemArt( assets ) ||
		 !ExportResults( assets ) || !ExportTargeting( assets ) || !ExportHudMenu( assets, true, menuList, media ) ) {
		common->Error( "jkxQ3Convert: failed to export Academy HUD menu" );
	}
	common->Printf( "Academy Classic HUD exported\n" );
}

static void ExportClassicHud( const char *base, const char *menuList ) {
	assetSet_t assets;
	if ( !OpenSources( base, assets ) ) {
		return;
	}
	ExportViewBorder( assets );
	static const char *const sources[] = {
		"gfx/hud/atst_health_frame.tga",
		"gfx/hud/hudleft.tga",
		"gfx/hud/hudrightframe.tga",
		"gfx/hud/hudleft_innerframe.tga",
		"gfx/hud/hudright_innerframe.tga",
		"gfx/hud/armor1.tga",
		"gfx/hud/armor2.tga",
		"gfx/hud/armor_tic.tga",
		"gfx/hud/health.tga",
		"gfx/hud/health_tic.tga",

		"gfx/hud/static5.jpg",
		"gfx/hud/static8.jpg",
		"gfx/hud/static9.jpg",
		"gfx/hud/saber_stylesfast.jpg",
		"gfx/hud/saber_stylesmed.jpg",
		"gfx/hud/saber_stylesstrong.jpg",
		"gfx/hud/ammo_tick1.tga",
		"gfx/hud/ammo_tick1-l.tga",
		"gfx/hud/ammo_tick1-r.tga",
		"gfx/hud/force_tick1.tga",
		"gfx/hud/ammo_tick2.tga",
		"gfx/hud/ammo_tick2-l.tga",
		"gfx/hud/ammo_tick2-r.tga",
		"gfx/hud/force_tick2.tga",
		"gfx/hud/ammo_tick3.tga",
		"gfx/hud/ammo_tick3-l.tga",
		"gfx/hud/ammo_tick3-r.tga",
		"gfx/hud/force_tick3.tga",
		"gfx/hud/ammo_tick4.tga",
		"gfx/hud/ammo_tick4-l.tga",
		"gfx/hud/ammo_tick4-r.tga",
		"gfx/hud/force_tick4.tga",
		"gfx/hud/ammo_tick5.tga",
		"gfx/hud/ammo_tick5-l.tga",
		"gfx/hud/ammo_tick5-r.tga",
		"gfx/hud/force_tick5.tga",
		"gfx/hud/ammo_tick6.tga",
		"gfx/hud/ammo_tick6-l.tga",
		"gfx/hud/ammo_tick6-r.tga",
		"gfx/hud/force_tick6.tga",
		"gfx/hud/ammo_tick7.tga",
		"gfx/hud/ammo_tick7-l.tga",
		"gfx/hud/ammo_tick7-r.tga",
		"gfx/hud/force_tick7.tga",
		"gfx/hud/f_icon_heal.tga",
		"gfx/hud/f_icon_speed.tga",
		"gfx/hud/f_icon_push.tga",
		"gfx/hud/f_icon_pull.tga",
		"gfx/hud/f_icon_telepathy.tga",
		"gfx/hud/f_icon_grip.tga",
		"gfx/hud/f_icon_l1.tga",
	};
	idStrList owned;
	for ( const char *source : sources ) {
		idStr path;
		if ( !ExportHudImage( assets, owned, source, path, NULL ) || path != idStr( "textures/jk2/" ) + source ) {
			common->Error( "jkxQ3Convert: failed to bind classic HUD image %s", source );
		}
	}

	// The two titles share these images only for matching retail content.
	// Keep the material names stable when a PK3 overrides one of them.
	struct classicIcon_t {
		const char *material;
		const char *source;
		bool		clamp;
	};

	static const classicIcon_t icons[] = {
		{ "message_off", "gfx/hud/message_off.tga", true }, { "message_on", "gfx/hud/message_on.tga", true },
		{ "digit0", "gfx/2d/numbers/t_zero.tga", true },	{ "digit1", "gfx/2d/numbers/t_one.tga", true },
		{ "digit2", "gfx/2d/numbers/t_two.tga", true },		{ "digit3", "gfx/2d/numbers/t_three.tga", true },
		{ "digit4", "gfx/2d/numbers/t_four.tga", true },	{ "digit5", "gfx/2d/numbers/t_five.tga", true },
		{ "digit6", "gfx/2d/numbers/t_six.tga", true },		{ "digit7", "gfx/2d/numbers/t_seven.tga", true },
		{ "digit8", "gfx/2d/numbers/t_eight.tga", true },	{ "digit9", "gfx/2d/numbers/t_nine.tga", true },
		{ "battery", "gfx/2d/battery.tga", true },			{ "holdable0", "gfx/hud/i_icon_bacta.tga", false },
		{ "holdable1", "gfx/hud/i_icon_zoom.tga", false },	{ "holdable2", "gfx/hud/i_icon_sentrygun.tga", false },
	};

	idStr materials;
	for ( const classicIcon_t &icon : icons ) {
		idStr path;
		if ( !ExportHudImage( assets, owned, icon.source, path, NULL ) ) {
			common->Error( "jkxQ3Convert: failed to export classic HUD image %s", icon.source );
		}
		materials += idStr( "jk2/classic/" ) + icon.material + "\n{\n";
		materials += icon.clamp ? "{\nblend blend\nclamp\n" : "noShadows\n{\nblend blend\n";
		materials += "map " + path + "\ncolored\n}\n}\n";
	}
	if ( !PublishGeneratedFile( "materials/jk2/classic_icons.mtr", materials.c_str( ), materials.Length( ) ) ) {
		common->Error( "jkxQ3Convert: failed to export classic HUD materials" );
	}
	if ( !ExportCredits( assets ) || !ExportPortraits( assets ) || !ExportItemArt( assets ) ||
		 !ExportResults( assets ) || !ExportTargeting( assets ) ||
		 !ExportHudMenu( assets, false, menuList, idStrList( ) ) ) {
		common->Error( "jkxQ3Convert: failed to export Outcast HUD menu" );
	}
	const idStr output = "sound/jk2/interface/update.wav";
	if ( fileSystem->ReadFile( output, NULL ) < 0 ) {
		assetReference_t sample;
		uint64_t		 outputBudget = 1024u * 1024u;
		uint64_t		 workBudget	  = bspSettings_t( ).maximumReferences;
		if ( !ResolveIcarusSound( assets, "sound/interface/update.mp3", sample ) ||
			 !ExportResolvedSound( assets, sample, output, 1024u * 1024u, &outputBudget, &workBudget ) ) {
			common->Error( "jkxQ3Convert: failed to export Outcast datapad notification" );
		}
	}
}

static void ExportJK2LightAmpGoggles( const char *base ) {
	const staticItem_t gogglesModel = { "models/items/binoculars.md3" };
	assetSet_t assets;
	if ( !OpenSources( base, assets ) ) {
		return;
	}
	idStrList	owned;
	idDict		images;
	const idStr descriptor = "def/light_amp_goggles.def";
	const bool	existing   = fileSystem->ReadFile( descriptor, NULL ) >= 0;
	if ( !PublishEffectMaterial( assets, "materials/jk2/goggles.mtr", gogglesMaterial, largeEffect, images, owned,
								 false ) ||
		 !PublishEffectMaterial( assets, "materials/jk2/goggles_mask.mtr", gogglesMaskMaterial, largeEffect, images,
								 owned, false ) ||
		 ( !existing && !gogglesModel.Export( base, owned ) ) ) {
		for ( int i = owned.Num( ) - 1; i >= 0; --i ) {
			fileSystem->RemoveFileChecked( owned[ i ] );
		}
		return;
	}
	if ( existing ) {
		return;
	}
	const idStr definition = "entityDef light_amp_goggles\n{\n\"spawnclass\" \"idItem\"\n"
							 "\"model\" \"" +
							 gogglesModel.Path( ) +
							 "\"\n\"inv_name\" \"#str_981128\"\n"
							 "\"inv_carry\" \"1\"\n\"respawn\" \"0\"\n\"triggerbounds\" \"8 8 8\"\n"
							 "\"mins\" \"-8 -8 0\"\n\"maxs\" \"8 8 16\"\n}\n";
	if ( !PublishGeneratedFile( descriptor, definition.c_str( ), definition.Length( ) ) ) {
		for ( int i = 0; i < owned.Num( ); ++i ) {
			fileSystem->RemoveFileChecked( owned[ i ] );
		}
		common->Warning( "jkxQ3Convert: failed to publish JK2 light amp goggles" );
	}
}

static void ExportJK2TurretEffects( const char *base ) {
	const char *const outputs[] = { "materials/jk2/turret_effects.mtr", "def/turret_effects.def" };
	for ( const char *path : outputs ) {
		if ( fileSystem->ReadFile( path, NULL ) >= 0 ||
			 fileSystem->ReadFile( idStr( path ) + ".pending", NULL ) >= 0 ) {
			common->Warning( "jkxQ3Convert: turret effect output already exists: %s", path );
			return;
		}
	}
	assetSet_t assets;
	if ( !OpenSources( base, assets ) ) {
		return;
	}
	const char *const images[] = { "gfx/effects/bryar_blob.tga", "gfx/effects/whiteglow.jpg" };
	idStrList		  owned;
	idStr			  bindings[ 2 ];
	const bool		  bound		= BindWeaponImages( assets, owned, images, bindings, 128u * 1024u );
	const idStr		  materials = va( "jkx/turret/core\n{\ntranslucent\nnoShadows\ntwoSided\n"
									  "{\nblend blend\nmap %s\nclamp\ncolored\n}\n}\n"
									  "jkx/turret/glow\n{\ntranslucent\nnoShadows\ntwoSided\n"
									  "{\nblend add\nmap %s\nclamp\ncolored\n}\n}\n",
									  bindings[ 0 ].c_str( ), bindings[ 1 ].c_str( ) );
	// Retail misc_turret fires WP_BLASTER. Only the mounted gun needs its own bolt art.
	const char definition[] = "entityDef bolt_emplaced\n{\n\"layers\" \"3\"\n"
							  "\"layer0_extent\" \"225 -225 4\"\n\"layer0_color\" \"1 1 1 1\"\n"
							  "\"layer0_material\" \"jkx/turret/core\"\n"
							  "\"layer1_extent\" \"225 -225 6\"\n\"layer1_color\" \"0.9 0.7 0.1 1\"\n"
							  "\"layer1_material\" \"jkx/turret/glow\"\n"
							  "\"layer2_sprite\" \"1\"\n\"layer2_extent\" \"0 0 2.8\"\n"
							  "\"layer2_color\" \"0.9 0.7 0.1 1\"\n\"layer2_material\" \"jkx/turret/glow\"\n}\n"
							  "entityDef emplaced_retail_projectile\n{\n\"inherit\" \"emplaced_projectile\"\n"
							  "\"spawnclass\" \"jkxBoltProjectile\"\n\"def_bolt\" \"bolt_emplaced\"\n\"model\" \"\"\n"
							  "\"mtr_light_shader\" \"lights/defaultPointLight\"\n\"light_radius\" \"96\"\n"
							  "\"light_color\" \"0.9 0.7 0.1\"\n}\n"
							  "entityDef ceiling_retail_projectile\n{\n\"inherit\" \"e11_bolt_projectile\"\n}\n";
	int written = 0;
	const char *const texts[] = { materials.c_str( ), definition };
	if ( bound ) {
		for ( const char *data : texts ) {
			if ( !PublishGeneratedFile( outputs[ written ], data, strlen( data ) ) ) {
				break;
			}
			++written;
		}
	}
	if ( written == 2 ) {
		common->Printf( "jkxQ3Convert: exported retail mounted and ceiling turret bolt profiles\n" );
		return;
	}
	while ( written > 0 ) {
		if ( !fileSystem->RemoveFileChecked( outputs[ --written ] ) ) {
			common->Warning( "jkxQ3Convert: cannot remove failed turret effect output '%s'", outputs[ written ] );
		}
	}
	common->Warning( "jkxQ3Convert: turret effect export failed" );
}

static void ExportJK2DirectionalSaber( const char *base, bool refresh = false ) {
	const idStr descriptor = "def/saber_directions.def";
	if ( fileSystem->ReadFile( "def/kyle_presentation.def", NULL ) <= 0 ) {
		common->Warning( "jkxQ3Convert: export jk2-kyle-presentation before the directional saber clips" );
		return;
	}
	if ( ( !refresh && fileSystem->ReadFile( descriptor, NULL ) >= 0 ) ||
		 fileSystem->ReadFile( descriptor + ".pending", NULL ) >= 0 ) {
		common->Warning( "jkxQ3Convert: directional saber bundle already exists" );
		return;
	}
	// These are the retail fast-stance sequences in _humanoid/animation.cfg.
	const char *const clips[]	 = { "BOTH_A1_BL_TR", "BOTH_A1_BR_TL", "BOTH_A1_TL_BR", "BOTH_A1_TR_BL",
									 "BOTH_A1_T__B_", "BOTH_A1__L__R", "BOTH_A1__R__L", "BOTH_P1_S1_T_" };
	idStr			  definition = "model kyle_saber_directional_model\n{\ninherit kyle_gameplay_model\n";
	idDict			  paths;
	if ( !ReadKyleGameplayClips( base, paths ) ) {
		return;
	}
	for ( const char *clip : clips ) {
		const char *path = paths.GetString( clip );
		if ( !path[ 0 ] ) {
			common->Warning( "jkxQ3Convert: missing gameplay animation %s", clip );
			return;
		}
		definition += va( "anim %s \"%s\"\n", clip, path );
	}
	definition += "}\n";
	if ( PublishGeneratedFile( descriptor, definition, definition.Length( ) ) ) {
		common->Printf( "jkxQ3Convert: exported seven authored JK2 fast directional saber clips and the top parry\n" );
		return;
	}
	common->Warning( "jkxQ3Convert: directional saber export failed; incomplete owned outputs removed" );
}

// Read the same native joint-relative transforms used by the qualified authored
// saber handoff. Tags remain source data and never become synthetic hilt clips.
static bool ReadJK2SaberTag( assetSet_t &assets, const char *modelPath, const char *tagName, idStr &jointName,
							 ravenRigidTag_t &tag, bool useDefault = false ) {
	assetReference_t	  reference;
	idList<unsigned char> modelBytes;
	idList<unsigned char> skeletonBytes;
	glmView_t			  model;
	glaView_t			  skeleton;
	if ( !assets.Find( modelPath, reference ) || !assets.Read( reference, modelBytes, 16u * 1024u * 1024u ) ) {
		return false;
	}
	if ( useDefault ) {
		if ( !skeleton.OpenDefault( ) ) {
			return false;
		}
	} else if ( !assets.Find( "models/players/_humanoid/_humanoid.gla", reference ) ||
				!assets.Read( reference, skeletonBytes, 16u * 1024u * 1024u ) ||
				!skeleton.Open( skeletonBytes.Ptr( ), skeletonBytes.Num( ) ) ) {
		return false;
	}
	if ( !model.Open( modelBytes.Ptr( ), modelBytes.Num( ), skeleton ) ) {
		return false;
	}
	bool found = false;
	for ( int i = 0; i < model.SurfaceCount( ); ++i ) {
		glmSurface_t surface;
		if ( !model.ReadSurface( i, surface ) ) {
			return false;
		}
		if ( idStr::Icmp( surface.name, tagName ) != 0 ) {
			continue;
		}
		glaBone_t bone;
		if ( found || !ReadRavenRigidTag( model, skeleton, i, tag ) || !skeleton.ReadBone( tag.bone, bone ) ||
			 strchr( bone.name, '"' ) != NULL || strchr( bone.name, '\\' ) != NULL ) {
			return false;
		}
		jointName = bone.name;
		found	  = true;
	}
	return found;
}

static void AppendJK2SaberTag( idStr &declaration, const char *prefix, const idStr &joint,
							   const ravenRigidTag_t &tag ) {
	declaration +=
		va( "\"%s_joint\" \"%s\"\n\"%s_origin\" \"%.9g %.9g %.9g\"\n"
			"\"%s_axis\" \"%.9g %.9g %.9g %.9g %.9g %.9g %.9g %.9g %.9g\"\n",
			prefix, joint.c_str( ), prefix, tag.origin[ 0 ], tag.origin[ 1 ], tag.origin[ 2 ], prefix,
			tag.axis[ 0 ][ 0 ], tag.axis[ 0 ][ 1 ], tag.axis[ 0 ][ 2 ], tag.axis[ 1 ][ 0 ], tag.axis[ 1 ][ 1 ],
			tag.axis[ 1 ][ 2 ], tag.axis[ 2 ][ 0 ], tag.axis[ 2 ][ 1 ], tag.axis[ 2 ][ 2 ] );
}

#include "Q3SmallDroids.inl"

bool DroidMuzzles( assetSet_t &assets, const idStr &model, const idStr &rig, int count, idStr &output ) {
	assetReference_t source;
	idList<byte>	 bytes;
	idList<byte>	 bones;
	glmView_t		 mesh;
	glaView_t		 skeleton;
	if ( !assets.Find( rig, source ) || !assets.Read( source, bones, 16u * 1024u * 1024u ) ||
		 !skeleton.Open( bones.Ptr( ), bones.Num( ) ) || !assets.Find( model, source ) ||
		 !assets.Read( source, bytes, 16u * 1024u * 1024u ) || !mesh.Open( bytes.Ptr( ), bytes.Num( ), skeleton ) ) {
		return false;
	}
	for ( int i = 1; i <= count; ++i ) {
		const idStr			 suffix = count == 1 ? "" : va( "%d", i );
		const idStr			 key	= count == 1 ? "" : "_" + suffix;
		// Both Sentry rigs zero-pad only gun three (G_SetG2PlayerModelInfo).
		const idStr			 tag	= i == 3 ? "*flash03" : "*flash" + suffix;
		skeletalAttachment_t muzzle = { tag.c_str( ), idStr( ), vec3_origin, ang_zero };
		if ( !ReadSkeletalAttachment( mesh, skeleton, muzzle ) || muzzle.joint.Find( '"' ) >= 0 ) {
			common->Warning( "jkxQ3Convert: invalid droid muzzle %s in %s", tag.c_str( ), model.c_str( ) );
			return false;
		}
		const char *prefix = count == 1 ? "probe" : "sentry";
		output += va( "\"%s_muzzle_joint%s\" \"%s\"\n\"%s_muzzle_offset%s\" \"%.9g %.9g %.9g\"\n", prefix, key.c_str( ),
					  muzzle.joint.c_str( ), prefix, key.c_str( ), double( muzzle.offset.x ), double( muzzle.offset.y ),
					  double( muzzle.offset.z ) );
	}
	return true;
}

bool AcademySwordTag( assetSet_t &assets, idStr &output ) {
	ravenRigidTag_t tag;
	idStr			joint;
	if ( !ReadJK2SaberTag( assets, "models/weapons2/sith_scepter/sith_sword_w.glm", "*weapon", joint, tag, true ) ) {
		return false;
	}
	AppendJK2SaberTag( output, "sword_weapon", joint, tag );
	return true;
}

bool AcademyScepterTags( assetSet_t &assets, idStr &output ) {
	const char *names[] = { "*flash", "*weapon" };
	for ( const char *name : names ) {
		ravenRigidTag_t tag;
		idStr			joint;
		if ( !ReadJK2SaberTag( assets, "models/weapons2/sith_scepter/sith_scepter_w.glm", name, joint, tag, true ) ) {
			return false;
		}
		AppendJK2SaberTag( output, name + 1, joint, tag );
	}
	return true;
}

bool AcademyBladeTag( assetSet_t &assets, const char *path, int blade, idStr &output ) {
	ravenRigidTag_t tag;
	idStr			joint;
	if ( !ReadJK2SaberTag( assets, path, va( "*blade%d", blade ), joint, tag, true ) ) {
		if ( blade != 1 || !ReadJK2SaberTag( assets, path, "*flash", joint, tag, true ) ) {
			return false;
		}
		// UI_SaberDrawBlade adjusts legacy flash tags by saber type.
		output += "\"blade1_legacyFlash\" \"1\"\n";
	}
	const idStr prefix = va( "blade%d", blade );
	AppendJK2SaberTag( output, prefix.c_str( ), joint, tag );
	return true;
}

#include "Q3DempShell.inl"
#include "Q3DisruptorLines.inl"

static void ExportJK2WeaponPresentation( const char *base ) {
	assetSet_t assets;
	if ( !OpenSources( base, assets ) ) {
		return;
	}

	const char *const sources[] = { "gfx/effects/bryarfrontflash.jpg", "gfx/effects/greenfrontflash.jpg",
									"gfx/misc/lightningflash.jpg",	   "gfx/hud/w_icon_blaster.tga",
									"gfx/hud/w_icon_lightsaber.tga",   "gfx/hud/w_icon_stunbaton.tga",
									"gfx/damage/burnmark3.tga",		   "gfx/damage/rivetmark.tga" };
	idStr			  images[ 8 ];
	idStrList		  owned;
	const char		 *output = "materials/jk2/weapon_presentation.mtr";
	if ( fileSystem->ReadFile( output, NULL ) < 0 ) {
		bool			  bound = BindWeaponImages( assets, owned, sources, images, 1024u * 1024u );
		idStr			  materials;
		const char *const charges[] = { "bryar", "bowcaster", "demp2" };
		for ( int i = 0; i < 3; ++i ) {
			materials += va( "jkx/charge/%s\n{\ntranslucent\nnoShadows\nnoImpact\n{\nblend add\n"
							 "map %s\ncolored\n}\n}\n",
							 charges[ i ], images[ i ].c_str( ) );
		}
		const char *const marks[] = { "burn", "rivet" };
		for ( int i = 0; i < 2; ++i ) {
			materials += va( "jkx/impact/%s\n{\nDECAL_MACRO\n{\nblend blend\n"
							 "map %s\n}\n}\n",
							 marks[ i ], images[ 6 + i ].c_str( ) );
		}
		materials += WeaponIconStage( "e11", images[ 3 ] );
		materials += WeaponIconStage( "saber", images[ 4 ] );
		materials += WeaponIconStage( "baton", images[ 5 ] );
		if ( !bound || !PublishGeneratedFile( output, materials.c_str( ), materials.Length( ) ) ) {
			for ( int i = owned.Num( ) - 1; i >= 0; --i ) {
				fileSystem->RemoveFileChecked( owned[ i ] );
			}
			common->Warning( "jkxQ3Convert: weapon presentation materials could not be written" );
			return;
		}
	}
	if ( !ExportDempShell( assets ) ) {
		common->Warning( "jkxQ3Convert: DEMP2 shell export failed, check sphere, plasma and output slots" );
		return;
	}
	if ( !ExportDisruptorLines( assets ) ) {
		common->Warning( "jkxQ3Convert: disruptor line export failed, check line images and output slots" );
		return;
	}
	common->Printf( "jkxQ3Convert: exported JK2 charge, impact and weapon icon media\n" );
}

struct saberContact_t {
	const char *member;
	const char *shader;
};

static bool ExportSaberContacts( assetSet_t &assets, const idStr &output, const saberContact_t *cues, int count ) {
	idList<idStr>	  owned;
	idStr			  sounds;
	uint64_t		  outputBudget = 2u * 1024u * 1024u;
	uint64_t		  workBudget   = bspSettings_t( ).maximumReferences;
	bool			  success	   = true;
	for ( int cue = 0; success && cue < count; ++cue ) {
		sounds += va( "%s\n{\n", cues[ cue ].shader );
		for ( int i = 1; success && i <= 3; ++i ) {
			const idStr		 source = va( "sound/weapons/saber/%s%d.wav", cues[ cue ].member, i );
			idStr			 sample;
			assetReference_t reference;
			success = ResolveIcarusSound( assets, source, reference ) &&
					  BindRetailSound( assets, reference, sample, owned, 512u * 1024u, &outputBudget, &workBudget );
			if ( success ) {
				sounds += sample + "\n";
			}
		}
		sounds += "}\n";
	}
	if ( success && PublishGeneratedFile( output, sounds.c_str( ), sounds.Length( ) ) ) {
		return true;
	}
	for ( int i = 0; i < owned.Num( ); ++i ) {
		fileSystem->RemoveFile( owned[ i ] );
	}
	return false;
}

static void ExportSaberBounce( assetSet_t &assets ) {
	// Both titles ship the same three MP3s. Publish independently so a
	// missing optional bounce never rolls back the original contact bank.
	const idStr output = idStr( "sound/" ) + outputNamespace.assets + "_saber_bounce.sndshd";
	if ( !RefreshFileSlotAvailable( output ) ) {
		common->Printf( "jkxQ3Convert: saber bounce sound bundle already exists\n" );
		return;
	}
	const idStr			 shader = idStr( outputNamespace.assets ) + "/saber_bounce";
	const saberContact_t bounce = { "bounce", shader.c_str( ) };
	if ( !ExportSaberContacts( assets, output, &bounce, 1 ) ) {
		common->Warning( "jkxQ3Convert: could not export saber bounce sounds" );
		return;
	}
	common->Printf( "jkxQ3Convert: exported three retail saber bounce sounds\n" );
}

static void ExportOutcastSounds( const char *base, const char *const *samples, int count ) {
	assetSet_t assets;
	if ( !OpenSources( base, assets ) ) {
		return;
	}
	for ( int i = 0; i < count; ++i ) {
		const idStr member = idStr( "sound/" ) + samples[ i ];
		const idStr output = RetailWavePath( member );
#ifdef JKX_SETUP
		bool found = false;
		if ( !InstalledSound( output, found ) ) {
			common->Warning( "jkxQ3Convert: could not verify installed sound '%s'", output.c_str( ) );
			return;
		}
		if ( found ) {
			continue;
		}
#endif
		idFile_Memory audio;
		if ( !BuildCampaignSound( assets, member, audio ) ) {
			common->Warning( "jkxQ3Convert: missing Outcast sound '%s'", member.c_str( ) );
			return;
		}
		const int length = fileSystem->ReadFile( output, NULL );
		if ( length >= 0 ) {
			void	  *data = NULL;
			const bool same = length == audio.Length( ) && fileSystem->ReadFile( output, &data ) == length && data &&
							  !memcmp( data, audio.GetDataPtr( ), length );
			if ( data ) {
				fileSystem->FreeFile( data );
			}
			if ( !same ) {
				common->Warning( "jkxQ3Convert: conflicting Outcast sound '%s'", output.c_str( ) );
				return;
			}
		} else if ( fileSystem->ReadFile( output + ".pending", NULL ) >= 0 ||
					!PublishGeneratedFile( output, audio.GetDataPtr( ), audio.Length( ) ) ) {
			common->Warning( "jkxQ3Convert: could not export Outcast sound '%s'", member.c_str( ) );
			return;
		}
	}
}

static void ExportOutcastSaberSounds( const char *base ) {
	// Flight and MP impact playback address individual samples, independent of the contact shaders.
	static const char *const samples[] = { "weapons/saber/saberspin.wav", "weapons/saber/saberspin1.wav",
										   "weapons/saber/saberspin2.wav", "weapons/saber/saberspin3.wav",
										   "weapons/saber/saberhit.mp3" };
	ExportOutcastSounds( base, samples, sizeof( samples ) / sizeof( samples[ 0 ] ) );
}

static void ExportOutcastGameplaySounds( const char *base ) {
	// Loose conversions use the same sample names as the native media pack.
	static const char *const samples[] = { "interface/zoomstart.mp3",
										   "interface/zoomend.mp3",
										   "items/use_bacta.wav",
										   "weapons/melee/punch1.mp3",
										   "weapons/melee/punch2.mp3",
										   "weapons/melee/punch3.mp3",
										   "weapons/melee/punch4.mp3",
										   "weapons/force/lightning2.wav",
										   "chars/kyle/misc/pain25.mp3",
										   "chars/kyle/misc/pain50.mp3",
										   "chars/kyle/misc/pain75.mp3",
										   "chars/kyle/misc/pain100.mp3",
										   "chars/kyle/misc/pushed1.mp3",
										   "chars/kyle/misc/pushed2.mp3",
										   "chars/kyle/misc/pushed3.mp3",
										   "chars/kyle/misc/jump1.mp3",
										   "weapons/saber/saberhum2.wav",
										   "weapons/saber/saberhum3.wav",
										   "weapons/saber/saberhum4.wav",
										   "weapons/saber/saberhum5.wav",
										   "weapons/saber/saberhup2.mp3",
										   "weapons/saber/saberhup3.mp3",
										   "weapons/saber/saberhup4.mp3",
										   "weapons/saber/saberhup5.mp3",
										   "weapons/saber/saberhup6.mp3",
										   "weapons/saber/saberhup7.mp3",
										   "weapons/saber/saberhup8.mp3",
										   "weapons/saber/saberhup9.mp3",
										   "weapons/saber/enemy_saber_on.mp3",
										   "weapons/saber/enemy_saber_off.mp3",
										   "weapons/saber/bounce1.mp3",
										   "weapons/saber/bounce2.mp3",
										   "weapons/saber/bounce3.mp3",
										   "weapons/saber/saber_catch.mp3",
										   "weapons/blaster/reflect1.mp3",
										   "weapons/blaster/reflect2.mp3",
										   "weapons/blaster/reflect3.mp3",
										   "weapons/baton/idle.wav",
										   "effects/energy_crackle.wav",
										   "player/use_sentry.mp3" };
	ExportOutcastSounds( base, samples, sizeof( samples ) / sizeof( samples[ 0 ] ) );
}

static void ExportJK2SaberContacts( const char *base ) {
	assetSet_t assets;
	if ( !OpenSources( base, assets ) ) {
		return;
	}
	ExportSaberBounce( assets );
	const idStr output = "sound/saber_contacts.sndshd";
	if ( !RefreshFileSlotAvailable( output ) ) {
		common->Warning( "jkxQ3Convert: JK2 saber contact sound bundle already exists" );
		return;
	}
	const saberContact_t contacts[] = { { "saberhit", "saberhit" }, { "saberhitwall", "saberhitwall" } };
	if ( !ExportSaberContacts( assets, output, contacts, 2 ) ) {
		common->Warning( "jkxQ3Convert: could not export JK2 saber contact sounds" );
		return;
	}
	common->Printf( "jkxQ3Convert: exported six JK2 saber contact sounds\n" );
}

static void ExportJK2Duelist( const char *base, const char *actor, bool definitionOnly, bool meshOnly ) {
	const bool luke	  = idStr::Icmp( actor, "luke" ) == 0;
	const bool tavion = idStr::Icmp( actor, "tavion" ) == 0;
	const bool desann = idStr::Icmp( actor, "desann" ) == 0;
	assetSet_t assets;
	idDict	   npc;
	if ( !OpenSources( base, assets ) || !ReadNpcDefinition( assets, actor, npc ) ) {
		common->Warning( "jkxQ3Convert: missing retail NPC definition for %s", actor );
		return;
	}
	const bool		shadowtrooper = idStr::Icmp( npc.GetString( "class" ), "shadowtrooper" ) == 0;
	const bool		reborn	  = idStr::Icmp( npc.GetString( "class" ), "reborn" ) == 0;
	const char	   *rank	  = npc.GetString( "rank", "civilian" );
	const bool		acrobat	  = idStr::Icmp( rank, "crewman" ) == 0;
	const bool		forceUser = idStr::Icmp( rank, "ensign" ) == 0;
	const bool		fencer	  = idStr::Icmp( rank, "ltjg" ) == 0;
	const bool		boss	  = idStr::Icmp( rank, "lt" ) == 0;
	const idStr		modelDir  = idStr( "models/players/" ) + npc.GetString( "playerModel" );
	const idStr		stem	 = idStr( "" ) + actor;
	const idStr		model	  = modelDir + "/model.glm";
	const idStr		skin	  = modelDir + "/model_" + npc.GetString( "customSkin", "default" ) + ".skin";
	const char	   *skeleton  = "models/players/_humanoid/_humanoid.gla";
	idStr			joint;
	ravenRigidTag_t hand;
	if ( !ReadJK2SaberTag( assets, model.c_str( ), "*r_hand", joint, hand ) ) {
		common->Warning( "jkxQ3Convert: missing the retail saber hand tag for %s", actor );
		return;
	}
	idList<idStr> owned;
	const idStr	  meshStem = idStr( "models/jk2/" ) + actor;
	if ( meshOnly ) {
		ExportSkeletal( base, model.c_str( ), skeleton, stem.c_str( ), NULL, NULL, skin.c_str( ), 0.0f, false, &owned,
						NULL, NULL, NULL, 1, false, NULL, true, false, true );
		if ( owned.FindIndex( meshStem + ".md5mesh" ) >= 0 ) {
			common->Printf( "jkxQ3Convert: refreshed %s mesh\n", actor );
		}
		return;
	}
	if ( definitionOnly ) {
		if ( fileSystem->ReadFile( meshStem + ".md5mesh", NULL ) <= 0 ||
			 fileSystem->ReadFile( meshStem + ".q3anims", NULL ) <= 0 ) {
			common->Warning( "jkxQ3Convert: missing skeletal bundle for %s", actor );
			return;
		}
	} else {
		ExportSkeletal( base, model.c_str( ), skeleton, stem.c_str( ), NULL, NULL, skin.c_str( ), 0.0f, false, &owned,
						NULL, NULL, NULL, 1, false, NULL, true );
		if ( owned.Num( ) == 0 ) {
			return;
		}
	}

	struct gait_t {
		const char *alias;
		const char *clip;
		float		speed;
	};

	const gait_t		gaits[] = { { "idle", "BOTH_SABERFAST_STANCE", 0.0f },
									{ "walk", "BOTH_WALK2", npc.GetFloat( "walkSpeed" ) },
									{ "run", "BOTH_RUN2", npc.GetFloat( "runSpeed" ) },
									{ "pain", "BOTH_PAIN1", 0.0f },
									{ "death", "BOTH_DEATH1", 0.0f } };
	idStr				definition =
		va( "model %s_model\n{\nmesh models/jk2/%s.md5mesh\noffset ( 0 0 24 )\n", stem.c_str( ), stem.c_str( ) );
	AppendJK2ActorChannels( definition, true );
	bool success = true;
	for ( const gait_t &gait : gaits ) {
		const idStr clipStem = stem + "_" + gait.alias;
		if ( definitionOnly ) {
			if ( fileSystem->ReadFile( meshStem + "_" + gait.alias + ".md5anim", NULL ) <= 0 ) {
				common->Warning( "jkxQ3Convert: missing %s gait on %s", gait.alias, actor );
				return;
			}
		} else {
			const int before = owned.Num( );
			ExportSkeletal( base, model.c_str( ), skeleton, clipStem.c_str( ), NULL, gait.clip, NULL, gait.speed, false,
							&owned, NULL, NULL, NULL, 1, false, NULL, true );
			if ( before == owned.Num( ) ) {
				success = false;
				break;
			}
		}
		definition += va( "anim %s models/jk2/%s.md5anim\n", gait.alias, clipStem.c_str( ) );
	}
	definition += va( "}\nentityDef %s\n{\n\"inherit\" \"humanoid_death\"\n"
					  "\"spawnclass\" \"jkxJedi\"\n\"model\" \"%s_model\"\n"
					  "\"health\" \"%d\"\n\"team\" \"%d\"\n\"turn_rate\" \"%d\"\n"
					  "\"saber_style\" \"%d\"\n\"saber_butterfly\" \"%d\"\n"
					  "\"saber_tint\" \"%s\"\n\"def_saber_damage\" \"damage_%s_saber\"\n",
					  stem.c_str( ), stem.c_str( ), npc.GetInt( "health" ), luke ? 0 : 1, npc.GetInt( "yawSpeed" ),
					  tavion ? 5 : ( desann ? 4 : 0 ), tavion ? 1 : 0, luke ? "0.25 1 0.25" : "1 0.25 0.20", actor );
	definition += va( "\"npc_type\" \"%s\"\n\"npc_class\" \"%s\"\n", actor, npc.GetString( "class" ) );
	NPCProfileFields( npc, definition, false );
	definition += shadowtrooper ? "\"snd_footstep\" \"footstep_clank\"\n" : "\"snd_footstep\" \"footstep_boot\"\n";
	definition += va( "\"voice_profile\" \"%s\"\n", npc.GetString( "snd", actor ) );
	AppendDismemberProbabilities( definition, npc );
	const bool seniorRank = boss || idStr::Icmp( rank, "ltcomm" ) == 0 || idStr::Icmp( rank, "commander" ) == 0 ||
							idStr::Icmp( rank, "captain" ) == 0;
	definition += va( "\"hard_defense_think_msec\" \"%d\"\n", seniorRank ? 50 : 100 );
	int chanceScale = 5;
	if ( desann ) {
		chanceScale = 1;
		definition += "\"aggression_min\" \"5\"\n\"aggression_max\" \"20\"\n";
	} else if ( idStr::Icmp( rank, "ensign" ) == 0 ) {
		chanceScale = 2;
	} else if ( idStr::Icmp( rank, "civilian" ) == 0 || idStr::Icmp( rank, "crewman" ) == 0 ) {
		chanceScale = 0;
	}
	definition += va( "\"force_attack_chance_scale\" \"%d\"\n", chanceScale );
	// NPC_ParseParms leaves modelScale zero until it reads a non-default scale.
	const idVec3 lockScale = npc.GetVector( "profileAxes" );
	AppendNPCScaleSP( lockScale, definition );
	if ( lockScale.LengthSqr( ) > 0.0f ) {
		definition += va( "\"saberLockDistanceOffset\" \"%.8g\"\n", 8.0f * ( lockScale.Length( ) - 1.0f ) );
	}
	const int	width	   = npc.GetInt( "width", "16" );
	const int	height	   = npc.GetInt( "height", "64" );
	const char *navigation = width > 16 || height > 80 ? "aas48" : "aas32";
	definition += va( "\"fov\" \"%d\"\n\"use_aas\" \"%s\"\n\"mins\" \"%d %d 0\"\n\"maxs\" \"%d %d %d\"\n",
					  npc.GetInt( "hfov", "160" ), navigation, -width, -width, width, width, height );
	definition += "\"melee_range\" \"76\"\n"
				  "\"attackRange\" \"0 76\"\n\"tactical_rush\" \"1\"\n\"eye_height\" \"54\"\n"
				  "\"saber_equipped\" \"1\"\n\"snd_swing\" \"saber_swing\"\n"
				  "\"snd_saber_block\" \"saber_block\"\n\"snd_saber_on\" \"saber_on\"\n";
	// WP_SaberInitBladeData selects the maximum blade length by NPC class.
	if ( reborn || idStr::Icmp( npc.GetString( "class" ), "desann" ) == 0 ) {
		definition += va( "\"saberLengthMax\" \"%d\"\n", reborn ? 32 : 48 );
	}
	if ( shadowtrooper ) {
		definition += "\"health_per_skill\" \"0\"\n";
		definition += "\"force_jump_level\" \"3\"\n\"force_speed_level\" \"3\"\n";
		definition += "\"force_push_level\" \"3\"\n\"force_pull_level\" \"2\"\n";
		definition += "\"force_grip_level\" \"2\"\n\"force_lightning_level\" \"1\"\n";
		definition += "\"force_saber_throw_level\" \"2\"\n\"saber_defense\" \"3\"\n\"saber_offense\" \"3\"\n";
	} else if ( reborn ) {
		// Outcast WP_InitForcePowers and Jedi_AdjustSaberAnimLevel distinguish these ranks.
		definition += "\"health_per_skill\" \"0\"\n";
		definition += va( "\"force_jump_level\" \"%d\"\n\"force_speed_level\" \"%d\"\n",
						  fencer ? 0 : ( boss || acrobat ? 2 : 1 ), boss ? 2 : 1 );
		definition += va( "\"saber_defense\" \"%d\"\n\"saber_offense\" \"%d\"\n", boss || fencer ? 3 : 1,
						  boss ? 3 : ( fencer ? 2 : 1 ) );
		if ( boss || fencer || forceUser ) {
			definition += "\"force_push_level\" \"2\"\n";
		}
		if ( boss || fencer ) {
			definition += "\"force_saber_throw_level\" \"2\"\n";
		}
		if ( boss || forceUser ) {
			definition += "\"force_pull_level\" \"1\"\n";
		}
		if ( boss ) {
			definition += "\"force_grip_level\" \"2\"\n";
		}
	} else {
		definition += "\"force_push_level\" \"3\"\n\"force_speed_level\" \"3\"\n"
					  "\"force_saber_throw_level\" \"3\"\n\"force_jump_level\" \"3\"\n";
		definition += "\"saber_offense\" \"3\"\n\"saber_defense\" \"3\"\n";
		definition += va( "\"force_pull_level\" \"%d\"\n", tavion ? 2 : 3 );
	}
	if ( tavion ) {
		definition += "\"force_grip_level\" \"2\"\n\"force_lightning_level\" \"2\"\n";
	} else if ( desann ) {
		definition += "\"force_grip_level\" \"3\"\n\"force_lightning_level\" \"3\"\n";
	}
	definition += va( "\"saber_hand\" \"%s\"\n", joint.c_str( ) );
	definition += va( "\"saber_hand_origin\" \"%.9g %.9g %.9g\"\n", double( hand.origin[ 0 ] ),
					  double( hand.origin[ 1 ] ), double( hand.origin[ 2 ] ) );
	definition += "\"saber_hand_axis\" \"";
	for ( int row = 0; row < 3; ++row ) {
		definition += va( "%s%.9g %.9g %.9g", row == 0 ? "" : " ", double( hand.axis[ row ][ 0 ] ),
						  double( hand.axis[ row ][ 1 ] ), double( hand.axis[ row ][ 2 ] ) );
	}
	definition += va( "\"\n}\nentityDef damage_%s_saber\n{\n\"damage\" \"30\"\n\"saber_melee\" \"1\"\n}\n", actor );
	if ( !idStr::Icmp( actor, "shadowtrooper" ) ) {
		definition += R"def(entityDef shadow_pair
{
"title" "jk2"
"spawn_variants" "2"
}
entityDef shadow_pair_1
{
"inherit" "shadowtrooper"
}
entityDef shadow_pair_2
{
"inherit" "shadowtrooper2"
}
)def";
	}
	if ( tavion ) {
		definition += "entityDef player_pit\n{\n\"inherit\" \"player_kyle_saber\"\n"
					  "\"weapon_bits\" \"4\"\n\"current_weapon\" \"2\"\n"
					  "\"saber_offense\" \"3\"\n\"saber_defense\" \"3\"\n"
					  // Outcast WP_InitForcePowers player defaults for a standalone map.
					  "\"forcePower\" \"100\"\n\"force_jump_level\" \"2\"\n"
					  "\"saber_throw\" \"2\"\n\"force_heal_level\" \"2\"\n"
					  "\"force_push_level\" \"1\"\n\"force_pull_level\" \"1\"\n"
					  "\"force_speed_level\" \"2\"\n\"force_mindtrick_level\" \"2\"\n"
					  "\"force_grip_level\" \"2\"\n\"force_lightning_level\" \"1\"\n}\n";
	}
	const idStr output = idStr( "def/" ) + stem + ".def";
	if ( success && BindJK2ActorFootsteps( base, npc.GetString( "playerModel" ), stem, definition, true ) &&
		 BindJK2ActorFaces( definition ) && PublishWalkIKDefinition( output, definition ) ) {
		common->Printf( "jkxQ3Convert: exported %s and the retail attack library\n", actor );
		return;
	}
	for ( int i = owned.Num( ) - 1; i >= 0; --i ) {
		fileSystem->RemoveFileChecked( owned[ i ].c_str( ) );
	}
	common->Warning( "jkxQ3Convert: %s export failed", actor );
}

// WP_SetSaberModel selects three NPC models in addition to the player's hilt.
static void ExportJK2ForceCrystal( const char *base ) {
	const staticItem_t crystalModel = { "models/items/forcegem.md3" };
	const char *manifest = "models/jk2/forcegem.files";
	idStr			   icon;
	if ( !RefreshFileSlotAvailable( manifest ) ) {
		common->Warning( "jkxQ3Convert: Force crystal bundle already exists" );
		return;
	}
	assetSet_t			  assets;
	assetReference_t	  sample;
	idStrList			  owned;
	if ( !OpenSources( base, assets ) || !ResolveIcarusSound( assets, "sound/player/enlightenment.wav", sample ) ||
		 !crystalModel.Export( base, owned ) ) {
		common->Warning( "jkxQ3Convert: missing Force crystal resources" );
		return;
	}
	if ( BindRetailArt( assets, owned, "gfx/hud/forcegem_icon2.tga", icon, 1024u * 1024u ) ) {
		idStr sound;
		if ( BindRetailSound( assets, sample, sound, owned, 16u * 1024u * 1024u, NULL, NULL ) ) {
			// A reused model or sample belongs in the receipt but never in rollback.
			idStrList dependencies = owned;
			dependencies.AddUnique( crystalModel.Path( ) );
			dependencies.AddUnique( icon );
			dependencies.AddUnique( sound );
			idStr files;
			for ( int i = 0; i < dependencies.Num( ); ++i ) {
				files += dependencies[ i ] + "\n";
			}
			if ( PublishGeneratedFile( manifest, files.c_str( ), files.Length( ) ) ) {
				return;
			}
		}
	}
	for ( int i = 0; i < owned.Num( ); ++i ) {
		fileSystem->RemoveFileChecked( owned[ i ] );
	}
	common->Warning( "jkxQ3Convert: Force crystal export failed" );
}

static void ExportJK2JediHilts( const char *base ) {
	const char *descriptor = "def/jedi_hilts.def";
	const char *manifest   = "models/jk2/jedi_hilts.files";
	if ( !RefreshFileSlotAvailable( descriptor ) || !RefreshFileSlotAvailable( manifest ) ) {
		common->Warning( "jkxQ3Convert: Jedi hilt bundle already exists" );
		return;
	}
	assetSet_t assets;
	if ( !OpenSources( base, assets ) ) {
		return;
	}
	const char *const variants[] = { "luke", "desann", "reborn" };
	idList<idStr>	  owned;
	idStr			  declarations;
	bool			  success = true;
	for ( const char *variant : variants ) {
		const idStr		source = va( "models/weapons2/saber_%s/saber_w.glm", variant );
		const idStr		stem   = va( "saber_hilt_%s", variant );
		const idStr		mesh   = va( "models/jk2/%s.md5mesh", stem.c_str( ) );
		idStr			joint;
		ravenRigidTag_t flash;
		if ( !ReadJK2SaberTag( assets, source.c_str( ), "*flash", joint, flash, true ) ) {
			success = false;
			break;
		}
		ExportSkeletal( base, source.c_str( ), "*default", stem.c_str( ), NULL, NULL, "-", 0.0f, false, &owned );
		if ( owned.FindIndex( mesh ) < 0 ) {
			success = false;
			break;
		}
		declarations += va( "model %s_model\n{\nmesh %s\n}\nentityDef %s\n{\n\"model_world\" \"%s_model\"\n",
							stem.c_str( ), mesh.c_str( ), stem.c_str( ), stem.c_str( ) );
		AppendJK2SaberTag( declarations, "saber_flash", joint, flash );
		declarations += "}\n";
	}
	if ( success && PublishGeneratedFile( descriptor, declarations.c_str( ), declarations.Length( ) ) ) {
		owned.Append( descriptor );
		idStr files;
		for ( int i = 0; i < owned.Num( ); ++i ) {
			files += owned[ i ] + "\n";
		}
		if ( PublishGeneratedFile( manifest, files.c_str( ), files.Length( ) ) ) {
			common->Printf( "jkxQ3Convert: exported retail Jedi hilts\n" );
			return;
		}
	}
	for ( int i = owned.Num( ) - 1; i >= 0; --i ) {
		fileSystem->RemoveFileChecked( owned[ i ].c_str( ) );
	}
	common->Warning( "jkxQ3Convert: Jedi hilt export failed" );
}

static void ExportJK2PlayerSaber( const char *base ) {
	const idStr output		 = "def/player_saber.def";
	const idStr soundsPath	 = "sound/player_saber.sndshd";
	const idStr materialPath = "materials/jk2/saber_blade.mtr";
	const char *hilt		 = "models/weapons2/saber/saber_w.glm";
	const char *mesh		 = "models/jk2/saber_hilt.md5mesh";
	const idStr paths[]		 = { output, soundsPath, materialPath, idStr( mesh ) };
	for ( const idStr &path : paths ) {
		if ( fileSystem->ReadFile( path, NULL ) >= 0 || fileSystem->ReadFile( path + ".pending", NULL ) >= 0 ) {
			common->Warning( "jkxQ3Convert: player saber output already exists: %s", path.c_str( ) );
			return;
		}
	}
	if ( fileSystem->ReadFile( "def/saber_styles.def", NULL ) <= 0 ||
		 fileSystem->ReadFile( "def/kyle_presentation.def", NULL ) <= 0 ) {
		common->Warning( "jkxQ3Convert: player saber requires the Kyle presentation, directional and style bundles" );
		return;
	}
	assetSet_t assets;
	if ( !OpenSources( base, assets ) ) {
		return;
	}
	idStr			handJoint;
	idStr			flashJoint;
	ravenRigidTag_t hand;
	ravenRigidTag_t flash;
	if ( !ReadJK2SaberTag( assets, "models/players/kyle/model.glm", "*r_hand", handJoint, hand ) ||
		 !ReadJK2SaberTag( assets, hilt, "*flash", flashJoint, flash, true ) ) {
		common->Warning( "jkxQ3Convert: missing or invalid retail saber attachment tags" );
		return;
	}
	idList<idStr> owned;
	ExportSkeletal( base, hilt, "*default", "saber_hilt", NULL, NULL, "-", 0.0f, false, &owned );
	bool			  success = owned.Num( ) > 0;
	idStr			  sounds;
	const char *const names[]	   = { "swing", "block", "on", "off", "hum" };
	const char *const cues[]	   = { "saberhup1", "saberblock1", "saberon", "saberoff", "saberhum1" };
	uint64_t		  outputBudget = 2u * 1024u * 1024u;
	uint64_t		  workBudget   = bspSettings_t( ).maximumReferences;
	for ( int i = 0; success && i < 5; ++i ) {
		const idStr		 source = va( "sound/weapons/saber/%s.wav", cues[ i ] );
		// Animation events can already own the same swing sample in a loose export.
		assetReference_t reference;
		idStr			 sample;
		success = ResolveIcarusSound( assets, source.c_str( ), reference ) &&
				  BindRetailSound( assets, reference, sample, owned, 512u * 1024u, &outputBudget, &workBudget );
		if ( success ) {
			sounds += va( "saber_%s\n{\n%s%s\n}\n", names[ i ], i == 4 ? "looping\n" : "", sample.c_str( ) );
		}
	}
	if ( success ) {
		success = PublishGeneratedFile( soundsPath, sounds.c_str( ), sounds.Length( ) );
		if ( success ) {
			owned.Append( soundsPath );
		}
	}
	idStr			  bladeMaterials;
	const char *const colors[] = { "blue", "green", "red" };
	const char *const layers[] = { "core", "glow" };
	for ( int color = 0; success && color < 3; ++color ) {
		for ( int layer = 0; success && layer < 2; ++layer ) {
			const idStr sourceName =
				va( "gfx/effects/sabers/%s_%s.jpg", colors[ color ], layer == 0 ? "line" : "glow2" );
			idStr target;
			success = BindRetailArt( assets, owned, sourceName, target, 512u * 1024u );
			if ( success ) {
				bladeMaterials += va( "jkx/saber/%s_%s\n{\ntranslucent\nnoShadows\ntwoSided\n"
									  "{\nblend add\nclamp\nmap %s\ncolored\n}\n}\n",
									  colors[ color ], layers[ layer ], target.c_str( ) );
			}
		}
	}
	if ( success ) {
		success = PublishGeneratedFile( materialPath, bladeMaterials.c_str( ), bladeMaterials.Length( ) );
		if ( success ) {
			owned.Append( materialPath );
		}
	}
	idStr definition =
		"model saber_hilt_model\n{\nmesh models/jk2/saber_hilt.md5mesh\n}\n"
		"entityDef saber_view_style\n{\n\"viewoffset\" \"0 0 0\"\n}\n"
		"entityDef weapon_saber\n{\n\"weaponclass\" \"jkxWeaponSaber\"\n"
		"\"model_view\" \"saber_hilt_model\"\n\"model_world\" \"saber_hilt_model\"\n"
		"\"def_viewStyle\" \"saber_view_style\"\n\"def_viewStyle1\" \"saber_view_style\"\n"
		"\"ammoRequired\" \"0\"\n\"clipSize\" \"0\"\n\"zoomFov\" \"-1\"\n"
		"\"saber_native_presentation\" \"1\"\n"
		"\"saber_player_attack\" \"BOTH_A1_T__B_\"\n\"saber_player_directional\" \"1\"\n\"saber_player_styles\" \"1\"\n"
		"\"def_damage\" \"damage_saber_1\"\n"
		"\"snd_swing\" \"saber_swing\"\n\"snd_block\" \"saber_block\"\n"
		"\"snd_on\" \"saber_on\"\n\"snd_off\" \"saber_off\"\n\"snd_hum\" \"saber_hum\"\n"
		"\"inv_name\" \"#str_981127\"\n";
	definition += va( "\"joint_attach\" \"%s\"\n", handJoint.c_str( ) );
	AppendJK2SaberTag( definition, "saber_hand", handJoint, hand );
	AppendJK2SaberTag( definition, "saber_flash", flashJoint, flash );
	definition += "}\nentityDef player_kyle_saber\n{\n\"inherit\" \"player_kyle\"\n"
				  "\"model\" \"kyle_saber_style_model\"\n\"def_weapon2\" \"weapon_saber\"\n}\n";
	if ( success && PublishGeneratedFile( output, definition.c_str( ), definition.Length( ) ) ) {
		common->Printf( "jkxQ3Convert: exported retail hilt and production JK2 player saber declaration\n" );
		return;
	}
	for ( int i = owned.Num( ) - 1; i >= 0; --i ) {
		fileSystem->RemoveFileChecked( owned[ i ] );
	}
	common->Warning( "jkxQ3Convert: player saber export failed; incomplete owned outputs removed" );
}

// WP_SaberPositionUpdate and CG_RunLerpFrame animate the upper lumbar
// subtree in Outcast MP. Academy and both campaigns split one joint lower.
static const char playerChannelsJK2MP[] = "channel torso ( *upper_lumbar *Motion -*face )\n"
										  "channel legs ( *origin -*upper_lumbar -*Motion -*face )\n"
										  "channel head ( *face )\n";

// Outcast MP cg_players.c uses leg animation thresholds instead of SP's
// actor animsounds.cfg. Names in the Raven enum ranges may have no frames
// in the shipped animation table. Only bind thresholds the clip can cross.
static bool AppendJK2MultiplayerFootsteps( idStr &definition, const idDict &paths, const idDict &counts ) {
	static const char *const forward[] = { "BOTH_WALK1",
										   "BOTH_WALK2",
										   "BOTH_WALK3",
										   "BOTH_WALK4",
										   "BOTH_WALK5",
										   "BOTH_WALK6",
										   "BOTH_WALK7",
										   "BOTH_WALKTORUN1",
										   "BOTH_RUN1",
										   "BOTH_RUN1START",
										   "BOTH_RUN1STOP",
										   "BOTH_RUN2",
										   "BOTH_RUNINJURED1",
										   "BOTH_STRAFE_LEFT1",
										   "BOTH_STRAFE_RIGHT1",
										   "BOTH_RUNSTRAFE_LEFT1",
										   "BOTH_RUNSTRAFE_RIGHT1",
										   "BOTH_TURN_LEFT1",
										   "BOTH_TURN_RIGHT1",
										   "BOTH_TURNSTAND2",
										   "BOTH_TURNSTAND3",
										   "BOTH_TURNSTAND4",
										   "BOTH_TURNSTAND5",
										   "BOTH_RUNAWAY1",
										   "BOTH_WALKBACK1",
										   "LEGS_WALKBACK1" };
	static const char *const back[]	   = { "BOTH_WALKBACK2", "BOTH_RUNBACK1", "BOTH_RUNBACK2",
										   "LEGS_WALKBACK2", "LEGS_RUNBACK1", "LEGS_RUNBACK2" };
	static const char *const wall[]	   = { "BOTH_WALL_RUN_LEFT", "BOTH_WALL_RUN_RIGHT" };
	static const char *const flips[]   = { "BOTH_WALL_FLIP_LEFT", "BOTH_WALL_FLIP_RIGHT", "BOTH_WALL_FLIP_BACK1" };
	idDict					 steps;
	for ( const char *clip : forward ) {
		const int count = counts.GetInt( clip );
		if ( count > 3 ) {
			steps.Set( clip, count > 18 ? "frame 4 footstep\nframe 19 footstep\n" : "frame 4 footstep\n" );
		}
	}
	for ( const char *clip : back ) {
		const int count = counts.GetInt( clip );
		if ( count > 3 ) {
			steps.Set( clip, count > 9 ? "frame 4 footstep\nframe 10 footstep\n" : "frame 4 footstep\n" );
		}
	}
	for ( const char *clip : wall ) {
		const int offsets[] = { 2, 8, 12, 16 };
		idStr	  commands;
		for ( int offset : offsets ) {
			if ( counts.GetInt( clip ) > offset ) {
				commands += va( "frame %d footstep\n", offset + 1 );
			}
		}
		steps.Set( clip, commands );
	}
	// The MP client emits wall-run steps, but no steps on Kyle's SP flips.
	for ( const char *clip : flips ) {
		steps.Set( clip, "" );
	}
	const char *taunt = paths.GetString( "BOTH_ENGAGETAUNT" );
	if ( !*taunt || fileSystem->ReadFile( taunt, NULL ) <= 0 ) {
		common->Warning( "jkxQ3Convert: missing Outcast MP BOTH_ENGAGETAUNT" );
		return false;
	}
	definition += "model kyle_mp_model\n{\ninherit kyle_saber_style_model\n";
	// Rebind the same mesh so the inherited campaign channel assignments
	// are cleared before idDeclModelDef parses the multiplayer boundary.
	definition += "mesh models/jk2/kyle_gameplay.md5mesh\n";
	definition += playerChannelsJK2MP;
	definition += va( "anim BOTH_ENGAGETAUNT \"%s\"\n", taunt );
	if ( !AppendJK2FootstepClips( definition, paths, steps ) ) {
		return false;
	}
	definition += "}\n";
	return true;
}

static void ExportJK2SaberStyles( const char *base, bool refresh = false ) {
	const idStr descriptor = "def/saber_styles.def";
	if ( fileSystem->ReadFile( "def/saber_directions.def", NULL ) <= 0 ) {
		common->Warning( "jkxQ3Convert: export jk2-saber-directions before the medium and strong saber clips" );
		return;
	}
	if ( ( !refresh && fileSystem->ReadFile( descriptor, NULL ) >= 0 ) ||
		 fileSystem->ReadFile( descriptor + ".pending", NULL ) >= 0 ) {
		common->Warning( "jkxQ3Convert: saber stance bundle already exists" );
		return;
	}
	const char *const clips[] = { "BOTH_A2_BL_TR", "BOTH_A2_BR_TL", "BOTH_A2_TL_BR", "BOTH_A2_TR_BL", "BOTH_A2_T__B_",
								  "BOTH_A2__L__R", "BOTH_A2__R__L", "BOTH_A3_BL_TR", "BOTH_A3_BR_TL", "BOTH_A3_TL_BR",
								  "BOTH_A3_TR_BL", "BOTH_A3_T__B_", "BOTH_A3__L__R", "BOTH_A3__R__L" };
	idStr			  definition = "model kyle_saber_style_model\n{\ninherit kyle_saber_directional_model\n";
	idDict			  paths;
	idDict			  counts;
	if ( !ReadKyleGameplayClips( base, paths, &counts ) ) {
		return;
	}
	for ( const char *clip : clips ) {
		const char *path = paths.GetString( clip );
		if ( !path[ 0 ] ) {
			common->Warning( "jkxQ3Convert: missing gameplay animation %s", clip );
			return;
		}
		definition += va( "anim %s \"%s\"\n", clip, path );
	}
	definition += "}\n"
				  "entityDef damage_saber_1\n{\n"
				  "\"damage\" \"40\"\n\"noDynamicProtection\" \"1\"\n\"push\" \"0\"\n\"noDifficultyScale\" \"1\"\n}\n"
				  "entityDef damage_saber_2\n{\n\"inherit\" \"damage_saber_1\"\n\"damage\" \"60\"\n}\n"
				  "entityDef damage_saber_3\n{\n\"inherit\" \"damage_saber_1\"\n\"damage\" \"100\"\n}\n"
				  "entityDef damage_saber_contact\n{\n\"inherit\" \"damage_saber_1\"\n\"saberNoKill\" \"1\"\n}\n";
	if ( AppendJK2MultiplayerFootsteps( definition, paths, counts ) &&
		 PublishGeneratedFile( descriptor, definition, definition.Length( ) ) ) {
		common->Printf( "jkxQ3Convert: exported fourteen authored JK2 medium and strong directional saber clips\n" );
		return;
	}
	common->Warning( "jkxQ3Convert: saber stance export failed; incomplete owned outputs removed" );
}

static void ExportJK2KylePresentation( const char *base, bool refresh = false ) {
	const char *const output	 = "def/kyle_presentation.def";
	const char *const mesh		 = "models/players/kyle/model.glm";
	const char *const skeleton	 = "models/players/_humanoid/_humanoid.gla";
	const char *const nativeMesh = "models/jk2/kyle_gameplay.md5mesh";
	if ( ( !refresh && fileSystem->ReadFile( output, NULL ) >= 0 ) ||
		 fileSystem->ReadFile( idStr( output ) + ".pending", NULL ) >= 0 ) {
		common->Warning( "jkxQ3Convert: Kyle presentation output already exists" );
		return;
	}
	idDict paths;
	if ( !ReadKyleGameplayClips( base, paths ) || !paths.FindKey( "BOTH_STAND1" ) || !paths.FindKey( "BOTH_WALK1" ) ) {
		common->Warning( "jkxQ3Convert: incomplete Kyle gameplay rig or reference pose" );
		return;
	}
	if ( fileSystem->ReadFile( "sound/footsteps.sndshd", NULL ) <= 0 ) {
		common->Warning( "jkxQ3Convert: export jk2-npc-footsteps before jk2-kyle-presentation" );
		return;
	}
	idDict steps;
	if ( !ReadJK2AnimationSounds( base, "kyle", "boot", steps ) ) {
		return;
	}
	skeletalAttachment_t hand = { "*r_hand", idStr( ), vec3_origin, ang_zero };
	ExportSkeletal( base, mesh, skeleton, NULL, NULL, NULL, NULL, 0.0f, false, NULL, &hand );
	if ( hand.joint.Icmp( "rhang_tag_bone" ) != 0 ) {
		common->Warning( "jkxQ3Convert: Kyle's retail right-hand weapon tag is missing" );
		return;
	}
	const char *const clips[]	 = { "BOTH_STAND1",
									 "BOTH_RUN1",
									 "BOTH_RUN2",
									 "BOTH_WALKBACK1",
									 "BOTH_RUNBACK1",
									 "BOTH_STRAFE_LEFT1",
									 "BOTH_STRAFE_RIGHT1",
									 "BOTH_RUNSTRAFE_LEFT1",
									 "BOTH_RUNSTRAFE_RIGHT1",
									 "BOTH_CROUCH1IDLE",
									 "BOTH_CROUCH1WALK",
									 "BOTH_CROUCH1WALKBACK",
									 "BOTH_INAIR1",
									 "BOTH_INAIRBACK1",
									 "TORSO_WEAPONREADY2",
									 "TORSO_WEAPONREADY3",
									 "BOTH_ATTACK2",
									 "BOTH_ATTACK3",
									 "BOTH_DEATH1",
									 "BOTH_GUNSIT1",
									 "BOTH_BUTTON_HOLD",
									 "BOTH_BUTTON_RELEASE",
									 "TORSO_WEAPONIDLE2",
									 "TORSO_WEAPONIDLE3",
									 "BOTH_ATTACK4",
									 "TORSO_WEAPONREADY4",
									 "BOTH_THERMAL_READY",
									 "BOTH_THERMAL_THROW",
									 "TORSO_WEAPONREADY10",
									 "BOTH_STAND2",
									 "BOTH_SABERFAST_STANCE",
									 "BOTH_SABERSLOW_STANCE",
									 "BOTH_JUMP1",
									 "BOTH_JUMPBACK1",
									 "BOTH_JUMPLEFT1",
									 "BOTH_JUMPRIGHT1",
									 "BOTH_INAIRLEFT1",
									 "BOTH_INAIRRIGHT1",
									 "BOTH_LAND1",
									 "BOTH_LANDBACK1",
									 "BOTH_LANDLEFT1",
									 "BOTH_LANDRIGHT1",
									 "BOTH_FLIP_F",
									 "BOTH_FLIP_B",
									 "BOTH_FLIP_L",
									 "BOTH_FLIP_R",
									 "BOTH_FLIP_BACK1",
									 "BOTH_FLIP_BACK2",
									 "BOTH_FLIP_BACK3",
									 "BOTH_FORCEJUMP1",
									 "BOTH_FORCEJUMPBACK1",
									 "BOTH_FORCEJUMPLEFT1",
									 "BOTH_FORCEJUMPRIGHT1",
									 "BOTH_FORCEINAIR1",
									 "BOTH_FORCELAND1",
									 "BOTH_FORCELANDBACK1",
									 "BOTH_FORCELANDLEFT1",
									 "BOTH_FORCELANDRIGHT1",
									 "BOTH_WALL_RUN_RIGHT",
									 "BOTH_WALL_RUN_LEFT",
									 "BOTH_WALL_RUN_RIGHT_FLIP",
									 "BOTH_WALL_RUN_LEFT_FLIP",
									 "BOTH_WALL_RUN_RIGHT_STOP",
									 "BOTH_WALL_RUN_LEFT_STOP",
									 "BOTH_WALL_FLIP_RIGHT",
									 "BOTH_WALL_FLIP_LEFT",
									 "BOTH_WALL_FLIP_BACK1",
									 "BOTH_ROLL_F",
									 "BOTH_ROLL_B",
									 "BOTH_ROLL_L",
									 "BOTH_ROLL_R" };
	idStr definition = va( "model kyle_gameplay_model\n{\nmesh %s\n%sanim idle \"%s\"\n", nativeMesh, playerChannels,
						   paths.GetString( "BOTH_STAND1" ) );
	AppendJK2FootstepAnimation( definition, "BOTH_WALK1", va( "\"%s\"", paths.GetString( "BOTH_WALK1" ) ),
								steps.GetString( "BOTH_WALK1" ) );
	steps.Delete( "BOTH_WALK1" );
	for ( const char *clip : clips ) {
		const char *file = paths.GetString( clip );
		if ( !file[ 0 ] ) {
			common->Warning( "jkxQ3Convert: missing Kyle gameplay clip %s", clip );
			return;
		}
		AppendJK2FootstepAnimation( definition, clip, va( "\"%s\"", file ), steps.GetString( clip ) );
		steps.Delete( clip );
	}
	if ( !AppendJK2FootstepClips( definition, paths, steps ) ) {
		return;
	}
	// PM_HasAnimation skips optional STAND3 and STAND4 variations absent
	// from the retail Outcast humanoid library.
	static const char *const idles[] = { "BOTH_STAND1IDLE1", "BOTH_STAND2IDLE1", "BOTH_STAND2IDLE2", "BOTH_STAND3IDLE1",
										 "BOTH_STAND4IDLE1" };
	for ( const char *clip : idles ) {
		const char *file = paths.GetString( clip );
		if ( *file ) {
			definition += va( "anim %s \"%s\"\n", clip, file );
		}
	}
	const char *faces[] = { "FACE_ALERT", "FACE_DEAD",	"FACE_FROWN", "FACE_SMILE",
							"FACE_TALK1", "FACE_TALK2", "FACE_TALK3", "FACE_TALK4" };
	for ( const char *pose : faces ) {
		const char *file = paths.GetString( pose );
		if ( !*file || fileSystem->ReadFile( file, NULL ) <= 0 ) {
			common->Warning( "jkxQ3Convert: missing Kyle face pose %s", pose );
			return;
		}
		definition += va( "anim %s \"%s\"\n", pose, file );
	}
	if ( !BindCombatPoses( definition, 0, paths ) ) {
		return;
	}
	char handBinding[ 512 ];
	idStr::snPrintf( handBinding, sizeof( handBinding ),
					 "}\nentityDef kyle_presentation\n{\n\"model\" \"kyle_gameplay_model\"\n"
					 "\"weapon_joint\" \"%s\"\n\"weapon_offset\" \"%.9g %.9g %.9g\"\n"
					 "\"weapon_angles\" \"%.9g %.9g %.9g\"\n}\n",
					 hand.joint.c_str( ), double( hand.offset.x ), double( hand.offset.y ), double( hand.offset.z ),
					 double( hand.angles.pitch ), double( hand.angles.yaw ), double( hand.angles.roll ) );
	definition += handBinding;
	definition += "entityDef player_kyle\n{\n\"inherit_presentation\" \"kyle_presentation\"\n"
				  "\"inherit\" \"player_humanoid\"\n\"terrain_foot_placement\" \"1\"\n}\n";
	if ( PublishWalkIKDefinition( output, definition ) ) {
		common->Printf( "jkxQ3Convert: exported Kyle gameplay animation channels and retail right-hand tag\n" );
		return;
	}
	common->Warning( "jkxQ3Convert: Kyle presentation export failed; incomplete owned outputs removed" );
}

static void ExportJK2PlayerE11( const char *base ) {
	static const char *const inputs[]  = { "sound/weapons/blaster/fire.mp3", "sound/weapons/blaster/alt_fire.mp3",
										   "sound/weapons/blaster/select.mp3", "sound/weapons/w_pkup.wav" };
	static const char *const shaders[] = { "e11_player_fire", "e11_player_alt_fire", "e11_player_select",
										   "e11_player_pickup" };
	static const char *const outputs[] = { "sound/e11_player.sndshd", "def/e11_player.def" };
	if ( fileSystem->ReadFile( "def/e11_view.def", NULL ) <= 0 ||
		 fileSystem->ReadFile( "models/jk2/e11_world.md5mesh", NULL ) <= 0 ||
		 fileSystem->ReadFile( "def/e11_effects.def", NULL ) <= 0 ) {
		common->Warning(
			"jkxQ3Convert: export jk2-e11-view, jk2-e11-effects and jk2-shuttle-guards before jk2-player-e11" );
		return;
	}
	for ( const char *output : outputs ) {
		if ( fileSystem->ReadFile( output, NULL ) >= 0 ||
			 fileSystem->ReadFile( idStr( output ) + ".pending", NULL ) >= 0 ) {
			common->Warning( "jkxQ3Convert: player E-11 asset already exists: %s", output );
			return;
		}
	}
	assetSet_t assets;
	if ( !OpenSources( base, assets, bspSettings_t( ) ) ) {
		common->Warning( "jkxQ3Convert: cannot open retail E-11 sounds" );
		return;
	}
	uint64_t outputBudget = 1024u * 1024u;
	uint64_t workBudget	  = bspSettings_t( ).maximumReferences;
	idStrList owned;
	idStr	  sound;
	bool	  success = true;
	for ( int i = 0; i < 4; ++i ) {
		assetReference_t reference;
		idStr			 sample;
		if ( !ResolveIcarusSound( assets, inputs[ i ], reference ) ||
			 !BindRetailSound( assets, reference, sample, owned, 256u * 1024u, &outputBudget, &workBudget ) ) {
			success = false;
			break;
		}
		sound += va( "%s\n{\n%s\n}\n", shaders[ i ], sample.c_str( ) );
	}
	static const char definition[] =
		"entityDef player_bryar_e11\n{\n\"inherit\" \"player_bryar\"\n"
		"\"def_weapon1\" \"weapon_e11\"\n}\n"
		"entityDef item_e11\n{\n\"weapon_physics\" \"1\"\n\"spawnclass\" \"idMoveableItem\"\n"
		"\"model\" \"models/jk2/weapons2/blaster_r/blaster_w.lwo\"\n"
		"\"inv_weapon\" \"weapon_e11\"\n\"inv_ammo_blaster\" \"15\"\n"
		"\"inv_name\" \"#str_107400\"\n\"snd_acquire\" \"e11_player_pickup\"\n"
		"\"triggerbounds\" \"32 32 24\"\n\"mins\" \"-7 -2 -4\"\n\"maxs\" \"16 3 8\"\n"
		"\"spin\" \"0\"\n\"respawn\" \"0\"\n\"no_respawn\" \"1\"\n}\n"
		"entityDef e11_view_style\n{\n\"viewoffset\" \"-1 0 1\"\n}\n"
		"entityDef weapon_e11\n{\n\"inherit\" \"weapon_blaster\"\n"
		"\"weaponclass\" \"jkxWeaponE11\"\n\"model_view\" \"e11_view_model\"\n"
		"\"model_world\" \"e11_world_model\"\n\"joint_attach\" \"PST_ATTACHER\"\n"
		"\"joint_view_barrel\" \"tag_flash\"\n\"joint_view_flash\" \"tag_flash\"\n"
		"\"def_viewStyle\" \"e11_view_style\"\n\"def_viewStyle1\" \"e11_view_style\"\n"
		"\"launchFromBarrel\" \"1\"\n\"flashViewOffset\" \"0 0 0\"\n\"flashColor\" \"0.75 0.1 0.1\"\n"
		"\"flashRadius\" \"75\"\n\"flashTime\" \"0.03\"\n"
		"\"zoomFov\" \"-1\"\n\"clipSize\" \"0\"\n\"ammoType\" \"ammo_blaster\"\n\"ammoRequired\" \"1\"\n"
		"\"fireRate\" \"0.35\"\n\"altFireRate\" \"0.15\"\n\"spread\" \"0.5\"\n\"altSpread\" \"1.5\"\n"
		"\"def_hitscan\" \"\"\n\"def_projectile\" \"e11_player_projectile\"\n"
		"\"def_altprojectile\" \"e11_player_projectile\"\n"
		"\"def_npcprojectile\" \"projectile_e11_guard\"\n\"def_npcaltprojectile\" \"projectile_e11_guard\"\n"
		"\"snd_fire\" \"e11_player_fire\"\n\"snd_alt_fire\" \"e11_player_alt_fire\"\n"
		"\"snd_raise\" \"e11_player_select\"\n"
		"\"fx_muzzleflash\" \"effects/jk2/e11_flash.fx\"\n"
		"\"fx_altmuzzleflash\" \"effects/jk2/e11_flash.fx\"\n"
		"\"fx_muzzleflash_world\" \"\"\n\"fx_altmuzzleflash_world\" \"\"\n}\n"
		"entityDef e11_player_projectile\n{\n\"corpse_impacts\" \"1\"\n\"inherit\" "
		"\"e11_bolt_projectile\"\n"
		"\"def_damage\" \"damage_e11_player\"\n\"def_splash_damage\" \"\"\n"
		"\"velocity\" \"2300 0 0\"\n\"fuse\" \"10\"\n\"snd_fly\" \"\"\n}\n"
		"entityDef damage_e11_player\n{\n\"impact_push\" \"300\"\n\"inherit\" \"damage_blaster\"\n"
		"\"damage\" \"20\"\n\"scaleEntityDamage\" \"1\"\n}\n";
	if ( success && PublishGeneratedFile( outputs[ 0 ], sound.c_str( ), sound.Length( ) ) ) {
		owned.Append( outputs[ 0 ] );
		if ( PublishGeneratedFile( outputs[ 1 ], definition, sizeof( definition ) - 1 ) ) {
			owned.Append( outputs[ 1 ] );
			if ( BindWeaponPickup( base, assets, "models/weapons2/blaster_r/blaster_w.glm", workBudget, outputBudget,
								   owned ) ) {
				common->Printf( "jkxQ3Convert: exported native player E-11 definition and four retail cues\n" );
				return;
			}
		}
	}
	for ( int i = owned.Num( ) - 1; i >= 0; --i ) {
		if ( !fileSystem->RemoveFileChecked( owned[ i ] ) ) {
			common->Warning( "jkxQ3Convert: cannot remove failed E-11 player output '%s'", owned[ i ].c_str( ) );
		}
	}
	common->Warning( "jkxQ3Convert: player E-11 export failed" );
}

static void ExportJK2PlayerBaton( const char *base ) {
	static const char *const cues[]	   = { "fire", "hit" };
	static const char *const sources[] = { "sound/weapons/baton/fire.mp3", "sound/weapons/baton/flesh_impact.wav" };
	const char				*definitionPath = "def/player_baton.def";
	const char				*soundPath		= "sound/player_baton.sndshd";
	const char				*weapon			= "models/weapons2/stun_baton/baton_w.glm";
	if ( fileSystem->ReadFile( definitionPath, NULL ) >= 0 || fileSystem->ReadFile( soundPath, NULL ) >= 0 ||
		 fileSystem->ReadFile( "models/jk2/baton_world.md5mesh", NULL ) >= 0 ||
		 fileSystem->ReadFile( "models/jk2/baton_pickup.lwo", NULL ) >= 0 ) {
		common->Warning( "jkxQ3Convert: player baton bundle already exists" );
		return;
	}
	idList<idStr> owned;
	bool		  success = ExportTaggedWeaponView( base, JK2_VIEW_BATON, &owned );
	if ( success ) {
		const int before = owned.Num( );
		ExportSkeletal( base, weapon, "*default", "baton_world", NULL, NULL, "-", 0.0f, false, &owned );
		success = owned.Num( ) > before;
	}
	if ( success ) {
		const int before = owned.Num( );
		ExportSkeletal( base, weapon, "*default", "baton_pickup", NULL, NULL, "-", 0.0f, false, &owned, NULL, NULL,
						NULL, 1, true );
		success = owned.Num( ) > before;
	}
	assetSet_t assets;
	success = success && OpenSources( base, assets );
	idStr	 sounds;
	uint64_t outputBudget = 1024u * 1024u;
	uint64_t workBudget	  = bspSettings_t( ).maximumReferences;
	for ( int i = 0; success && i < 2; ++i ) {
		const idStr		 cue	= idStr( "baton_" ) + cues[ i ];
		idStr			 output;
		assetReference_t reference;
		success = ResolveIcarusSound( assets, sources[ i ], reference ) &&
				  BindRetailSound( assets, reference, output, owned, 256u * 1024u, &outputBudget, &workBudget );
		if ( success ) {
			sounds += va( "%s\n{\n%s\n}\n", cue.c_str( ), output.c_str( ) );
		}
	}
	if ( success ) {
		success = PublishGeneratedFile( soundPath, sounds.c_str( ), sounds.Length( ) );
		if ( success ) {
			owned.Append( soundPath );
		}
	}
	const char definition[] =
		"model baton_world_model\n{\nmesh models/jk2/baton_world.md5mesh\n}\n"
		"entityDef baton_view_style\n{\n\"viewoffset\" \"0 0 0\"\n}\n"
		"entityDef weapon_baton\n{\n\"inherit\" \"weapon_blaster\"\n\"weaponclass\" \"jkxWeaponBaton\"\n"
		"\"model_view\" \"baton_view_model\"\n\"model_world\" \"baton_world_model\"\n"
		"\"joint_attach\" \"PST_ATTACHER\"\n\"def_viewStyle\" \"baton_view_style\"\n"
		"\"def_viewStyle1\" \"baton_view_style\"\n\"clipSize\" \"0\"\n\"ammoType\" \"\"\n"
		"\"ammoRequired\" \"0\"\n\"zoomFov\" \"-1\"\n\"fireRate\" \"0.4\"\n\"altFireRate\" \"0.4\"\n"
		"\"def_projectile\" \"\"\n\"def_altprojectile\" \"\"\n\"def_hitscan\" \"\"\n"
		"\"snd_fire\" \"baton_fire\"\n\"snd_hit\" \"baton_hit\"\n}\n"
		"entityDef damage_baton\n{\n\"damage\" \"20\"\n\"noDifficultyScale\" \"1\"\n"
		"\"noDynamicProtection\" \"1\"\n}\n"
		"entityDef item_baton\n{\n\"spawnclass\" \"idItem\"\n"
		"\"model\" \"models/jk2/baton_pickup.lwo\"\n\"inv_weapon\" \"weapon_baton\"\n"
		"\"inv_name\" \"#str_981117\"\n\"mins\" \"-8 -8 0\"\n\"maxs\" \"8 8 12\"\n"
		"\"spin\" \"0\"\n\"no_respawn\" \"1\"\n}\n"
		"entityDef player_kyle_baton\n{\n\"inherit\" \"player_kyle\"\n"
		"\"def_weapon12\" \"weapon_baton\"\n}\n";
	if ( success && PublishGeneratedFile( definitionPath, definition, sizeof( definition ) - 1 ) ) {
		common->Printf( "jkxQ3Convert: exported optional JK2 player stun baton bundle\n" );
		return;
	}
	for ( int i = owned.Num( ) - 1; i >= 0; --i ) {
		fileSystem->RemoveFileChecked( owned[ i ] );
	}
	common->Warning( "jkxQ3Convert: player stun baton export failed" );
}

static void ExportJK2PlayerBowcaster( const char *base ) {
	if ( fileSystem->ReadFile( "def/player_thermal.def", NULL ) <= 0 ) {
		common->Warning( "jkxQ3Convert: export jk2-player-thermal before the Bowcaster bundle" );
		return;
	}
	const idStr definitionPath = "def/player_bowcaster.def";
	const idStr soundPath	   = "sound/player_bowcaster.sndshd";
	const idStr materialPath   = "materials/jk2/bowcaster.mtr";
	const idStr effectPath	   = "effects/jk2/bowcaster_impact.fx";
	const idStr worldPath	   = "models/jk2/bowcaster_world.md5mesh";
	const idStr outputs[]	   = { definitionPath, soundPath, materialPath, effectPath, worldPath };
	for ( const idStr &path : outputs ) {
		if ( fileSystem->ReadFile( path, NULL ) >= 0 || fileSystem->ReadFile( path + ".pending", NULL ) >= 0 ) {
			common->Warning( "jkxQ3Convert: player Bowcaster bundle already exists: %s", path.c_str( ) );
			return;
		}
	}
	assetSet_t assets;
	if ( !OpenSources( base, assets ) ) {
		return;
	}
	idList<idStr> owned;
	bool		  success = ExportTaggedWeaponView( base, JK2_VIEW_BOWCASTER, &owned );
	if ( success ) {
		const int before = owned.Num( );
		ExportSkeletal( base, "models/weapons2/bowcaster/bowcaster_w.glm", "*default", "bowcaster_world", NULL, NULL,
						"-", 0.0f, false, &owned );
		success = owned.Num( ) > before;
	}
	const char *const imageSources[] = { "gfx/effects/sabers/green_line.jpg", "gfx/effects/whiteflare.jpg",
										 "gfx/hud/w_icon_bowcaster.tga" };
	idStr			  bindings[ 3 ];
	success						   = success && BindWeaponImages( assets, owned, imageSources, bindings );
	const char *const cueNames[]   = { "fire", "alt_fire", "charge", "ricochet", "hit_wall", "select" };
	const char *const cueSources[] = { "fire.mp3",	   "alt_fire.mp3", "altcharge.mp3",
									   "bc_ricco.mp3", "hit_wall.mp3", "select.mp3" };
	idStr			  sounds;
	uint64_t		  outputBudget = 4u * 1024u * 1024u;
	uint64_t		  workBudget   = bspSettings_t( ).maximumReferences;
	for ( int i = 0; success && i < 6; ++i ) {
		assetReference_t source;
		const idStr		 retail = idStr( "sound/weapons/bowcaster/" ) + cueSources[ i ];
		idStr			 sample;
		success = ResolveIcarusSound( assets, retail.c_str( ), source ) &&
				  BindRetailSound( assets, source, sample, owned, 512u * 1024u, &outputBudget, &workBudget );
		if ( success ) {
			sounds += va( "bowcaster_%s\n{\n%s\n}\n", cueNames[ i ], sample.c_str( ) );
		}
	}
	const idStr		  materials	  = va( "jkx/bowcaster/line\n"
										"{\n"
										"translucent\n"
										"noShadows\n"
										"twoSided\n"
										"{\n"
										"blend add\n"
										"map %s\n"
										"colored\n"
										"}\n"
										"}\n"
										"jkx/bowcaster/flare\n"
										"{\n"
										"translucent\n"
										"noShadows\n"
										"twoSided\n"
										"{\n"
										"blend add\n"
										"map %s\n"
										"clamp\n"
										"colored\n"
										"}\n"
										"}\n"
										"",
										bindings[ 0 ].c_str( ), bindings[ 1 ].c_str( ) ) +
									WeaponIconStage( "bowcaster", bindings[ 2 ] );
	const char		  effect[]	  = "effect effects/jk2/bowcaster_impact\n"
									"{\n"
									"size 64\n"
									"shake \"shock\" { duration 0.5,0.8 ravenShake ( 0.2 0.5 50 50 ) }\n"
									"spawner \"impact\"\n"
									"{\n"
									"count 1,1\n"
									"sprite\n"
									"{\n"
									"duration 0.2,0.2\n"
									"blend add\n"
									"material \"jkx/bowcaster/flare\"\n"
									"start { size { point 14,14 } fade { point 1 } tint { point 0.2,0.8,0.1 } }\n"
									"end { size { point 28,28 } fade { point 0 } }\n"
									"}\n"
									"}\n"
									"}\n"
									"";
	const idStr		  textPaths[] = { soundPath, materialPath, effectPath };
	const char *const texts[]	  = { sounds.c_str( ), materials.c_str( ), effect };
	for ( int i = 0; success && i < 3; ++i ) {
		success = PublishGeneratedFile( textPaths[ i ], texts[ i ], strlen( texts[ i ] ) );
		if ( success ) {
			owned.Append( textPaths[ i ] );
		}
	}
	// Reproduce the historical feature/jkx native green axial bolt profile.
	// Charge/cost/spread and the five 0.65-damped ricochets match 1b7f5a605.
	const char definitions[] = "model bowcaster_world_model\n"
							   "{\n"
							   "mesh models/jk2/bowcaster_world.md5mesh\n"
							   "}\n"
							   "entityDef bowcaster_view_style\n"
							   "{\n"
							   "\"viewoffset\" \"0 0 0\"\n"
							   "}\n"
							   "entityDef player_kyle_bowcaster\n"
							   "{\n"
							   "\"inherit\" \"player_kyle_thermal\"\n"
							   "\"def_weapon4\" \"weapon_bowcaster\"\n"
							   "}\n"
							   "entityDef weapon_bowcaster\n"
							   "{\n"
							   "\"inherit\" \"weapon_blaster\"\n"
							   "\"weaponclass\" \"jkxWeaponBowcaster\"\n"
							   "\"model_view\" \"bowcaster_view_model\"\n"
							   "\"model_view_strogg\" \"bowcaster_view_model\"\n"
							   "\"model_world\" \"bowcaster_world_model\"\n"
							   "\"joint_attach\" \"PST_ATTACHER\"\n"
							   "\"joint_view_barrel\" \"tag_flash\"\n"
							   "\"joint_view_flash\" \"tag_flash\"\n"
							   "\"launchFromBarrel\" \"1\"\n"
							   "\"def_viewStyle\" \"bowcaster_view_style\"\n"
							   "\"def_viewStyle1\" \"bowcaster_view_style\"\n"
							   "\"clipSize\" \"0\"\n"
							   "\"ammoType\" \"\"\n"
							   "\"ammoRequired\" \"0\"\n"
							   "\"power_cell_ammo\" \"1\"\n"
							   "\"zoomFov\" \"-1\"\n"
							   "\"fireRate\" \"0.75\"\n"
							   "\"altFireRate\" \"0.4\"\n"
							   "\"def_projectile\" \"bowcaster_projectile\"\n"
							   "\"def_altprojectile\" \"bowcaster_alt_projectile\"\n"
							   "\"def_hitscan\" \"\"\n"
							   "\"def_althitscan\" \"\"\n"
							   "\"snd_fire\" \"bowcaster_fire\"\n"
							   "\"snd_alt_fire\" \"bowcaster_alt_fire\"\n"
							   "\"snd_charge\" \"bowcaster_charge\"\n"
							   "\"snd_raise\" \"bowcaster_select\"\n"
							   "\"inv_icon\" \"textures/jk2/bowcaster_icon\"\n"
							   "\"inv_name\" \"#str_981123\"\n"
							   "\"flashColor\" \"0.1 0.8 0.1 1\"\n"
							   "\"flashRadius\" \"100\"\n"
							   "\"flashTime\" \"0.035\"\n"
							   "\"primary_flash_color\" \"0.1 0.8 0.1\"\n"
							   "\"alt_flash_color\" \"0.1 0.8 0.1\"\n"
							   "\"fx_muzzleflash\" \"\"\n"
							   "\"fx_altmuzzleflash\" \"\"\n"
							   "\"fx_muzzleflash_world\" \"\"\n"
							   "\"fx_altmuzzleflash_world\" \"\"\n"
							   "}\n"
							   "entityDef bowcaster_damage\n"
							   "{\n\"impact_push\" \"300\"\n\"blast_push\" \"1800\"\n"
							   "\"damage\" \"45\"\n"
							   "\"noDifficultyScale\" \"1\"\n"
							   "}\n"
							   "entityDef bowcaster_projectile\n"
							   "{\n\"corpse_impacts\" \"1\"\n"
							   "\"inherit\" \"projectile_blaster\"\n"
							   "\"spawnclass\" \"jkxBoltProjectile\"\n"
							   "\"def_bolt\" \"bowcaster_bolt\"\n"
							   "\"def_damage\" \"bowcaster_damage\"\n"
							   "\"def_splash_damage\" \"\"\n"
							   "\"velocity\" \"1300 0 0\"\n"
							   "\"gravity\" \"0\"\n"
							   "\"fuse\" \"10\"\n"
							   "\"detonate_on_fuse\" \"1\"\n"
							   "\"detonate_on_world\" \"1\"\n"
							   "\"detonate_on_actor\" \"1\"\n"
							   "\"bounce\" \"0\"\n"
							   "\"bounce_count\" \"0\"\n"
							   "\"model\" \"\"\n"
							   "\"model_tracer\" \"\"\n"
							   "\"fx_fly\" \"\"\n"
							   "\"snd_fly\" \"\"\n"
							   "\"snd_tracer\" \"\"\n"
							   "\"fx_impact\" \"effects/jk2/bowcaster_impact.fx\"\n"
							   "\"snd_explode\" \"bowcaster_hit_wall\"\n"
							   "\"mins\" \"-2 -2 -2\"\n"
							   "\"maxs\" \"2 2 2\"\n"
							   "\"mtr_light_shader\" \"lights/defaultPointLight\"\n"
							   "\"light_radius\" \"48\"\n"
							   "\"light_color\" \"0.1 0.8 0.1\"\n"
							   "}\n"
							   "entityDef bowcaster_alt_projectile\n"
							   "{\n"
							   "\"inherit\" \"bowcaster_projectile\"\n"
							   "\"bowcaster_alt\" \"1\"\n"
							   "\"bounce\" \"0.65\"\n"
							   "\"bounce_count\" \"5\"\n"
							   "\"detonate_on_world\" \"0\"\n"
							   "\"detonate_on_fuse\" \"0\"\n"
							   "\"snd_ricochet\" \"bowcaster_ricochet\"\n"
							   "}\n"
							   "entityDef bowcaster_bolt\n"
							   "{\n"
							   "\"layers\" \"1\"\n"
							   "\"layer0_extent\" \"8 -24 3\"\n"
							   "\"layer0_color\" \"1 1 1 1\"\n"
							   "\"layer0_material\" \"jkx/bowcaster/line\"\n"
							   "}\n"
							   "";
	if ( success && PublishGeneratedFile( definitionPath, definitions, sizeof( definitions ) - 1 ) ) {
		common->Printf( "jkxQ3Convert: exported optional JK2 player Bowcaster bundle\n" );
		return;
	}
	for ( int i = owned.Num( ) - 1; i >= 0; --i ) {
		fileSystem->RemoveFileChecked( owned[ i ] );
	}
	common->Warning( "jkxQ3Convert: player Bowcaster export failed; incomplete owned outputs removed" );
}

static bool PublishRepeaterBlast( const idStr &path, bool concussion ) {
	const char blast[] = "{\nsize 128\n"
						 "shake \"shock\" { duration 0.5,0.8 ravenShake ( %s 300 400 ) }\n"
						 "spawner \"blast\"\n{\ncount 1,1\nsprite\n{\nduration 0.35,0.35\nblend add\n"
						 "material \"jkx/repeater/shock\"\nstart { size { point 28,28 } fade { point 1 } }\n"
						 "end { size { point 84,84 } fade { point 0 } }\n}\n}\n}\n";
	idStr	   name	   = path;
	name.StripFileExtension( );
	const idStr effect = "effect " + name + "\n" + va( blast, concussion ? "3 12" : "2 4" );
	return PublishGeneratedFile( path, effect.c_str( ), effect.Length( ) );
}

static void ExportJK2PlayerRepeater( const char *base ) {
	const idStr defPath		  = "def/player_repeater.def";
	const idStr soundPath	  = "sound/player_repeater.sndshd";
	const idStr materialPath  = "materials/jk2/repeater.mtr";
	const idStr worldPath	  = "models/jk2/repeater_world.md5mesh";
	const idStr effectPath	   = "effects/jk2/repeater_concussion.fx";
	const idStr concussionPath = "effects/jk3/concussion_explosion.fx";
	const idStr outputPaths[]  = { defPath, soundPath, materialPath, worldPath, effectPath, concussionPath };
	for ( const idStr &path : outputPaths ) {
		if ( fileSystem->ReadFile( path, NULL ) >= 0 || fileSystem->ReadFile( path + ".pending", NULL ) >= 0 ) {
			common->Warning( "jkxQ3Convert: player repeater bundle already exists: %s", path.c_str( ) );
			return;
		}
	}
	assetSet_t assets;
	if ( !OpenSources( base, assets ) ) {
		return;
	}
	idList<idStr> owned;
	bool		  success = ExportTaggedWeaponView( base, JK2_VIEW_REPEATER, &owned );
	if ( success ) {
		const int before = owned.Num( );
		ExportSkeletal( base, "models/weapons2/heavy_repeater/heavy_repeater_w.glm", "*default", "repeater_world", NULL,
						NULL, "-", 0.0f, false, &owned );
		success = owned.Num( ) > before;
	}

	const char *const imageSources[] = { "gfx/misc/spark.jpg", "gfx/effects/flare1.jpg", "gfx/effects/whiteflare.jpg",
										 "gfx/effects/shock_ball.jpg", "gfx/hud/w_icon_repeater.tga" };
	idStr			  bindings[ 5 ];
	success						   = success && BindWeaponImages( assets, owned, imageSources, bindings );
	const char *const cueNames[]   = { "fire", "alt_fire", "hit_wall", "alt_explode", "select" };
	const char *const cueSources[] = { "fire.wav", "alt_fire.mp3", "hit_wall.mp3", "alt_explode.mp3", "select.mp3" };
	idStr			  sounds;
	uint64_t		  outputBudget = 4u * 1024u * 1024u;
	uint64_t		  workBudget   = bspSettings_t( ).maximumReferences;
	for ( int i = 0; success && i < 5; ++i ) {
		const idStr		 sourceName = "sound/weapons/repeater/" + idStr( cueSources[ i ] );
		idStr			 sample;
		assetReference_t source;
		success = ResolveIcarusSound( assets, sourceName, source ) &&
				  BindRetailSound( assets, source, sample, owned, 512u * 1024u, &outputBudget, &workBudget );
		if ( success ) {
			sounds += va( "repeater_%s\n{\n%s\n}\n", cueNames[ i ], sample.c_str( ) );
		}
	}
	if ( success ) {
		success = PublishGeneratedFile( soundPath, sounds.c_str( ), sounds.Length( ) );
		if ( success ) {
			owned.Append( soundPath );
		}
	}

	const char *const layerNames[] = { "spark", "flare", "whiteflare", "shock" };
	idStr			  materials;
	for ( int i = 0; i < 4; ++i ) {
		materials += va( "jkx/repeater/%s\n{\ntranslucent\nnoShadows\ntwoSided\n"
						 "{\nblend add\nmap %s\nclamp\ncolored\n}\n}\n",
						 layerNames[ i ], bindings[ i ].c_str( ) );
	}
	materials += WeaponIconStage( "repeater", bindings[ 4 ] );
	if ( success ) {
		success = PublishGeneratedFile( materialPath, materials.c_str( ), materials.Length( ) );
		if ( success ) {
			owned.Append( materialPath );
		}
	}

	// Retail weapons.dat specifies the two costs and fire periods. Native
	// bounds/colors below use the authored repeater EFX and g_weapon.cpp.
	const char definition[] =
		"model repeater_world_model\n{\nmesh models/jk2/repeater_world.md5mesh\n}\n"
		"entityDef repeater_view_style\n{\n\"viewoffset\" \"0 0 0\"\n}\n"
		"entityDef player_kyle_repeater\n{\n\"inherit\" \"player_kyle\"\n"
		"\"def_weapon5\" \"weapon_repeater\"\n}\n"
		"entityDef weapon_repeater\n{\n\"inherit\" \"weapon_blaster\"\n\"weaponclass\" \"jkxWeaponRepeater\"\n"
		"\"model_view\" \"repeater_view_model\"\n\"model_view_strogg\" \"repeater_view_model\"\n"
		"\"model_world\" \"repeater_world_model\"\n\"joint_attach\" \"PST_ATTACHER\"\n"
		"\"joint_view_barrel\" \"tag_flash\"\n\"joint_view_flash\" \"tag_flash\"\n\"launchFromBarrel\" \"1\"\n"
		"\"def_viewStyle\" \"repeater_view_style\"\n\"def_viewStyle1\" \"repeater_view_style\"\n"
		"\"clipSize\" \"0\"\n\"ammoType\" \"\"\n\"ammoRequired\" \"0\"\n\"metal_bolt_ammo\" \"1\"\n"
		"\"zoomFov\" \"-1\"\n\"fireRate\" \"0.05\"\n\"altFireRate\" \"0.8\"\n"
		"\"def_projectile\" \"repeater_primary_projectile\"\n\"def_altprojectile\" "
		"\"repeater_alt_projectile\"\n"
		"\"def_hitscan\" \"\"\n\"def_althitscan\" \"\"\n"
		"\"snd_fire\" \"repeater_fire\"\n\"snd_alt_fire\" \"repeater_alt_fire\"\n"
		"\"snd_raise\" \"repeater_select\"\n\"inv_icon\" \"textures/jk2/repeater_icon\"\n"
		"\"inv_name\" \"#str_981118\"\n"
		"\"flashColor\" \"1 0.7 0.2 1\"\n\"flashRadius\" \"125\"\n\"flashTime\" \"0.035\"\n"
		"\"primary_flash_color\" \"1 0.7 0.2\"\n\"alt_flash_color\" \"0.3 0.3 1\"\n"
		"\"fx_muzzleflash\" \"\"\n\"fx_altmuzzleflash\" \"\"\n"
		"\"fx_muzzleflash_world\" \"\"\n\"fx_altmuzzleflash_world\" \"\"\n}\n"
		"entityDef repeater_primary_projectile\n{\n\"corpse_impacts\" \"1\"\n\"inherit\" "
		"\"projectile_blaster\"\n"
		"\"spawnclass\" \"jkxBoltProjectile\"\n\"def_bolt\" \"repeater_primary_bolt\"\n"
		"\"def_damage\" \"repeater_primary_damage\"\n\"def_splash_damage\" \"\"\n"
		"\"velocity\" \"1600 0 0\"\n\"gravity\" \"0\"\n\"fuse\" \"10\"\n\"detonate_on_fuse\" \"0\"\n"
		"\"detonate_on_world\" \"1\"\n\"detonate_on_actor\" \"1\"\n\"shield_reflectable\" \"1\"\n"
		"\"model\" \"\"\n\"model_tracer\" \"\"\n\"fx_fly\" \"\"\n\"snd_fly\" \"\"\n\"snd_tracer\" \"\"\n"
		"\"fx_impact\" \"\"\n\"snd_explode\" \"repeater_hit_wall\"\n"
		"\"mtr_light_shader\" \"lights/defaultPointLight\"\n\"light_radius\" \"48\"\n\"light_color\" \"1 0.7 0.2\"\n"
		"\"mins\" \"-1 -1 -1\"\n\"maxs\" \"1 1 1\"\n}\n"
		"entityDef repeater_alt_projectile\n{\n\"inherit\" \"repeater_primary_projectile\"\n"
		"\"def_bolt\" \"repeater_alt_bolt\"\n\"repeater_alt\" \"1\"\n\"shield_reflectable\" \"0\"\n"
		"\"def_damage\" \"repeater_alt_damage\"\n\"def_splash_damage\" \"repeater_alt_damage\"\n"
		"\"velocity\" \"1100 0 0\"\n\"gravity\" \"1\"\n"
		"\"mins\" \"-3 -3 -3\"\n\"maxs\" \"3 3 3\"\n"
		"\"light_radius\" \"96\"\n\"light_color\" \"0.3 0.3 1\"\n\"snd_explode\" \"repeater_alt_explode\"\n"
		"\"fx_impact\" \"effects/jk2/repeater_concussion.fx\"\n}\n"
		"entityDef repeater_primary_damage\n{\n\"impact_push\" \"300\"\n\"blast_push\" "
		"\"1800\"\n\"damage\" \"8\"\n\"noDifficultyScale\" \"1\"\n}\n"
		"entityDef repeater_alt_damage\n{\n\"impact_push\" \"300\"\n\"blast_push\" \"1800\"\n\"damage\" "
		"\"60\"\n\"radius\" \"128\"\n\"noDifficultyScale\" \"1\"\n}\n"
		"entityDef repeater_primary_bolt\n{\n\"layers\" \"3\"\n"
		"\"layer0_sprite\" \"1\"\n\"layer0_extent\" \"0 0 1.6\"\n\"layer0_color\" \"1 1 1 0.9\"\n"
		"\"layer0_material\" \"jkx/repeater/spark\"\n"
		"\"layer1_sprite\" \"1\"\n\"layer1_extent\" \"0 0 6\"\n\"layer1_color\" \"1 0.7 0.2 0.15\"\n"
		"\"layer1_material\" \"jkx/repeater/spark\"\n"
		"\"layer2_sprite\" \"1\"\n\"layer2_extent\" \"0 0 9.5\"\n\"layer2_color\" \"1 0.7 0.2 0.15\"\n"
		"\"layer2_material\" \"jkx/repeater/flare\"\n}\n"
		"entityDef repeater_alt_bolt\n{\n\"layers\" \"3\"\n"
		"\"layer0_sprite\" \"1\"\n\"layer0_extent\" \"0 0 28\"\n\"layer0_color\" \"0.3 0.3 1 1\"\n"
		"\"layer0_material\" \"jkx/repeater/whiteflare\"\n"
		"\"layer1_sprite\" \"1\"\n\"layer1_extent\" \"0 0 34\"\n\"layer1_color\" \"0.15 0.15 0.5 1\"\n"
		"\"layer1_material\" \"jkx/repeater/flare\"\n"
		"\"layer2_sprite\" \"1\"\n\"layer2_extent\" \"0 0 13\"\n\"layer2_color\" \"1 1 1 1\"\n"
		"\"layer2_material\" \"jkx/repeater/shock\"\n}\n";
	// Keep the existing blast art. Only the Academy concussion weapon
	// adds a view flash, so give its replicated effect a distinct name.
	const idStr paths[] = { effectPath, concussionPath };
	for ( const idStr &path : paths ) {
		if ( !success ) {
			break;
		}
		success = PublishRepeaterBlast( path, path == concussionPath );
		if ( success ) {
			owned.Append( path );
		}
	}
	if ( success && PublishGeneratedFile( defPath, definition, sizeof( definition ) - 1 ) ) {
		common->Printf( "jkxQ3Convert: exported native JK2 player Heavy Repeater bundle\n" );
		return;
	}
	for ( int i = owned.Num( ) - 1; i >= 0; --i ) {
		fileSystem->RemoveFileChecked( owned[ i ] );
	}
	common->Warning( "jkxQ3Convert: player Heavy Repeater export failed" );
}

static void ExportJK2PlayerRocket( const char *base ) {
	const idStr defPath		 = "def/player_rocket.def";
	const idStr soundPath	 = "sound/player_rocket.sndshd";
	const idStr materialPath = "materials/jk2/rocket.mtr";
	const idStr effectPath	 = "effects/jk2/rocket_explosion.fx";
	if ( fileSystem->ReadFile( "def/player_flechette.def", NULL ) <= 0 ) {
		common->Warning( "jkxQ3Convert: export jk2-player-flechette before the rocket bundle" );
		return;
	}
	const idStr outputPaths[] = { defPath, soundPath, materialPath, effectPath };
	for ( const idStr &path : outputPaths ) {
		if ( fileSystem->ReadFile( path, NULL ) >= 0 || fileSystem->ReadFile( path + ".pending", NULL ) >= 0 ) {
			common->Warning( "jkxQ3Convert: player rocket bundle already exists: %s", path.c_str( ) );
			return;
		}
	}
	assetSet_t assets;
	if ( !OpenSources( base, assets ) ) {
		return;
	}
	idList<idStr> owned;
	bool		  success = ExportTaggedWeaponView( base, JK2_VIEW_ROCKET, &owned );
	if ( success ) {
		const int before = owned.Num( );
		ExportSkeletal( base, "models/weapons2/merr_sonn/merr_sonn_w.glm", "*default", "rocket_world", NULL, NULL, "-",
						0.0f, false, &owned );
		success = owned.Num( ) > before &&
				  ExportStaticMd3( base, "models/weapons2/merr_sonn/projectile.md3", "rocket_projectile", &owned );
	}

	const char *const imageSources[] = { "gfx/effects/whiteglow.jpg", "gfx/hud/w_icon_merrsonn.tga" };
	idStr			  bindings[ 2 ];
	success = success && BindWeaponImages( assets, owned, imageSources, bindings );

	struct cue_t {
		const char *source;
		const char *name;
		bool		loop;
	};

	const cue_t cues[] = { { "fire.mp3", "fire", false },		 { "alt_fire.mp3", "alt_fire", false },
						   { "hit_wall.mp3", "impact", false },	 { "lock.mp3", "lock", false },
						   { "missleloop.wav", "flight", true }, { "select.mp3", "select", false } };
	idStr		sounds;
	uint64_t	outputBudget = 4u * 1024u * 1024u;
	uint64_t	workBudget	 = bspSettings_t( ).maximumReferences;
	for ( const cue_t &cue : cues ) {
		if ( !success ) {
			break;
		}
		const idStr		 name	= "sound/weapons/rocket/" + idStr( cue.source );
		idStr			 sample;
		assetReference_t source;
		success = ResolveIcarusSound( assets, name, source ) &&
				  BindRetailSound( assets, source, sample, owned, 512u * 1024u, &outputBudget, &workBudget );
		if ( success ) {
			sounds += va( "rocket_%s\n{\n%s%s\n}\n", cue.name, cue.loop ? "looping\n" : "", sample.c_str( ) );
		}
	}
	const idStr		  materials	  = va( "jkx/rocket/glow\n{\ntranslucent\nnoShadows\ntwoSided\n"
										"{\nblend add\nmap %s\nclamp\ncolored\n}\n}\n",
										bindings[ 0 ].c_str( ) ) +
									WeaponIconStage( "rocket", bindings[ 1 ] );
	const char		  effect[]	  = "effect effects/jk2/rocket_explosion\n{\nsize 160\n"
									"spawner \"blast\"\n{\ncount 1,1\nsprite\n{\nduration 0.4,0.4\nblend add\n"
									"material \"jkx/rocket/glow\"\nstart { size { point 36,36 } fade { point 1 } }\n"
									"end { size { point 96,96 } fade { point 0 } }\n}\n}\n}\n";
	const idStr		  textPaths[] = { soundPath, materialPath, effectPath };
	const char *const texts[]	  = { sounds.c_str( ), materials.c_str( ), effect };
	for ( int i = 0; success && i < 3; ++i ) {
		success = PublishGeneratedFile( textPaths[ i ], texts[ i ], strlen( texts[ i ] ) );
		if ( success ) {
			owned.Append( textPaths[ i ] );
		}
	}
	// Retail SP g_weapon.cpp specifies 100 direct and 100 splash damage
	// in a 160-unit radius, with alternate flight starting at half speed.
	const char definition[] =
		"model rocket_world_model\n{\nmesh models/jk2/rocket_world.md5mesh\n}\n"
		"entityDef rocket_view_style\n{\n\"viewoffset\" \"0 0 0\"\n}\n"
		"entityDef player_kyle_rocket\n{\n\"inherit\" \"player_kyle_flechette\"\n"
		"\"def_weapon8\" \"weapon_rocket\"\n\"ammo_rocketlauncher\" \"0\"\n"
		"\"max_ammo_rocketlauncher\" \"10\"\n}\n"
		"entityDef weapon_rocket\n{\n\"inherit\" \"weapon_blaster\"\n"
		"\"weaponclass\" \"jkxWeaponRocket\"\n"
		"\"model_view\" \"rocket_view_model\"\n\"model_view_strogg\" \"rocket_view_model\"\n"
		"\"model_world\" \"rocket_world_model\"\n\"joint_attach\" \"PST_ATTACHER\"\n"
		"\"joint_view_barrel\" \"tag_flash\"\n\"joint_view_flash\" \"tag_flash\"\n\"launchFromBarrel\" \"1\"\n"
		"\"def_viewStyle\" \"rocket_view_style\"\n\"def_viewStyle1\" \"rocket_view_style\"\n"
		"\"clipSize\" \"0\"\n\"ammoType\" \"ammo_rocketlauncher\"\n\"ammoRequired\" \"1\"\n"
		"\"zoomFov\" \"-1\"\n\"fireRate\" \"0.6\"\n\"altFireRate\" \"1\"\n"
		"\"def_projectile\" \"rocket_projectile\"\n\"def_altprojectile\" \"rocket_guided\"\n"
		"\"def_hitscan\" \"\"\n\"def_althitscan\" \"\"\n"
		"\"snd_fire\" \"rocket_fire\"\n\"snd_alt_fire\" \"rocket_alt_fire\"\n"
		"\"snd_lock\" \"rocket_lock\"\n\"snd_raise\" \"rocket_select\"\n"
		"\"inv_icon\" \"textures/jk2/rocket_icon\"\n\"inv_name\" \"#str_981120\"\n"
		"\"flashColor\" \"1 1 0.5 1\"\n\"flashRadius\" \"125\"\n\"flashTime\" \"0.045\"\n"
		"\"fx_muzzleflash\" \"\"\n\"fx_altmuzzleflash\" \"\"\n"
		"\"fx_muzzleflash_world\" \"\"\n\"fx_altmuzzleflash_world\" \"\"\n}\n"
		"entityDef rocket_projectile\n{\n\"corpse_impacts\" \"1\"\n\"inherit\" \"projectile_blaster\"\n"
		"\"spawnclass\" \"idProjectile\"\n\"model\" \"models/jk2/rocket_projectile.lwo\"\n"
		"\"model_tracer\" \"\"\n\"fx_fly\" \"\"\n\"snd_tracer\" \"\"\n"
		"\"def_damage\" \"rocket_damage\"\n\"def_splash_damage\" \"rocket_damage\"\n"
		"\"speed\" \"900\"\n\"gravity\" \"0\"\n\"mass\" \"10\"\n"
		"\"mins\" \"-3 -3 -3\"\n\"maxs\" \"3 3 3\"\n"
		"\"fuse\" \"10\"\n\"detonate_on_fuse\" \"0\"\n"
		"\"detonate_on_world\" \"1\"\n\"detonate_on_actor\" \"1\"\n\"bounce_count\" \"0\"\n"
		"\"snd_fly\" \"rocket_flight\"\n\"snd_explode\" \"rocket_impact\"\n"
		"\"fx_impact\" \"\"\n\"detonate_fx_only\" \"1\"\n"
		"\"fx_detonate\" \"effects/explosions/surface/medium.fx\"\n"
		"\"mtr_light_shader\" \"lights/defaultPointLight\"\n\"light_radius\" \"125\"\n"
		"\"light_color\" \"1 1 0.5\"\n}\n"
		"entityDef rocket_guided\n{\n\"inherit\" \"rocket_projectile\"\n"
		"\"spawnclass\" \"idGuidedProjectile\"\n\"speed\" \"450\"\n"
		"\"turn_max\" \"160\"\n\"min_dist\" \"128\"\n}\n"
		"entityDef rocket_damage\n{\n\"impact_push\" \"300\"\n\"blast_push\" \"1800\"\n\"damage\" "
		"\"100\"\n\"radius\" \"160\"\n"
		"\"noDifficultyScale\" \"1\"\n}\n";
	if ( success && PublishGeneratedFile( defPath, definition, sizeof( definition ) - 1 ) ) {
		common->Printf( "jkxQ3Convert: exported native JK2 player rocket launcher bundle\n" );
		return;
	}
	for ( int i = owned.Num( ) - 1; i >= 0; --i ) {
		fileSystem->RemoveFileChecked( owned[ i ] );
	}
	common->Warning( "jkxQ3Convert: player rocket launcher export failed" );
}

struct weaponStage_t {
	const char *source;
	const char *name;
};

template<int N>
static bool BindWeaponStages( assetSet_t &assets, idStrList &owned, const char *weapon,
							  const weaponStage_t ( &stages )[ N ], idStr &materials ) {
	for ( const weaponStage_t &stage : stages ) {
		idStr path;
		if ( !BindRetailArt( assets, owned, stage.source, path, 512u * 1024u ) ) {
			return false;
		}
		if ( !idStr::Cmp( stage.name, "icon" ) ) {
			materials += WeaponIconStage( weapon, path );
		} else {
			materials += va( "jkx/%s/%s\n{\ntranslucent\nnoShadows\ntwoSided\n"
							 "{\nblend add\nmap %s\nclamp\ncolored\n}\n}\n",
							 weapon, stage.name, path.c_str( ) );
		}
	}
	return true;
}

static void ExportJK2PlayerDEMP2( const char *base ) {
	if ( fileSystem->ReadFile( "def/player_rocket.def", NULL ) <= 0 ) {
		common->Warning( "jkxQ3Convert: export jk2-player-rocket before the DEMP2 bundle" );
		return;
	}
	const idStr definition	 = "def/player_demp2.def";
	const idStr soundPath	 = "sound/player_demp2.sndshd";
	const idStr materialPath = "materials/jk2/demp2.mtr";
	const idStr impactPath	 = "effects/jk2/demp2_impact.fx";
	const idStr pulsePath	 = "effects/jk2/demp2_pulse.fx";
	const idStr worldPath	 = "models/jk2/demp2_world.md5mesh";
	const idStr outputs[]	 = { definition, soundPath, materialPath, impactPath, pulsePath, worldPath };
	for ( const idStr &path : outputs ) {
		if ( !RefreshFileSlotAvailable( path ) ) {
			common->Warning( "jkxQ3Convert: player DEMP2 bundle already exists: %s", path.c_str( ) );
			return;
		}
	}
	assetSet_t assets;
	if ( !OpenSources( base, assets ) ) {
		return;
	}
	idList<idStr> owned;
	bool		  success = ExportTaggedWeaponView( base, JK2_VIEW_DEMP2, &owned );
	if ( success ) {
		const int before = owned.Num( );
		ExportSkeletal( base, "models/weapons2/demp2/demp2_w.glm", "*default", "demp2_world", NULL, NULL, "-", 0.0f,
						false, &owned );
		success = owned.Num( ) > before;
	}

	const weaponStage_t images[] = { { "gfx/misc/lightningflash.jpg", "flash" },
									 { "gfx/effects/whiteflare.jpg", "flare" },
									 { "gfx/misc/blueline.jpg", "arc" },
									 { "gfx/exp/xelecimpact1.jpg", "impact" },
									 { "gfx/hud/w_icon_demp2.tga", "icon" } };
	idStr			  materials;
	success = success && BindWeaponStages( assets, owned, "demp2", images, materials );

	struct dempCue_t {
		const char *source;
		const char *name;
	};

	const dempCue_t cues[] = {
		{ "sound/weapons/demp2/fire.mp3", "fire" },		   { "sound/weapons/demp2/altfire.mp3", "alt_fire" },
		{ "sound/weapons/demp2/altcharge.mp3", "charge" }, { "sound/weapons/demp2/hitwall.mp3", "hit" },
		{ "sound/weapons/demp2/select.mp3", "select" },	   { "sound/weapons/w_pkup.wav", "pickup" } };
	idStr	 sounds;
	uint64_t outputBudget = 4u * 1024u * 1024u;
	uint64_t workBudget	  = bspSettings_t( ).maximumReferences;
	for ( const dempCue_t &cue : cues ) {
		if ( !success ) {
			break;
		}
		idStr			 sample;
		assetReference_t source;
		success = ResolveIcarusSound( assets, cue.source, source ) &&
				  BindRetailSound( assets, source, sample, owned, 512u * 1024u, &outputBudget, &workBudget );
		if ( success ) {
			sounds += va( "demp2_%s\n{\n%s\n}\n", cue.name, sample.c_str( ) );
		}
	}
	// The retail projectile EFX uses two sprites and no mesh. Native additive
	// sprites retain those images; impact uses the first source animation frame.
	const char impact[] =
		"effect effects/jk2/demp2_impact\n{\nsize 64\nspawner \"impact\"\n{\ncount 1,1\nsprite\n{\n"
		"duration 0.35,0.35\nblend add\nmaterial \"jkx/demp2/impact\"\n"
		"start { size { point 20,20 } fade { point 1 } }\nend { size { point 42,42 } fade { point 0 } }\n}\n}\n}\n";
	const char pulse[] =
		"effect effects/jk2/demp2_pulse\n{\nsize 256\nspawner \"pulse\"\n{\ncount 1,1\nsprite\n{\n"
		"duration 0.30,0.30\nblend add\nmaterial \"jkx/demp2/flare\"\n"
		"start { size { point 32,32 } fade { point 1 } }\nend { size { point 160,160 } fade { point 0 } }\n}\n}\n}\n";
	const idStr		  textPaths[] = { soundPath, materialPath, impactPath, pulsePath };
	const char *const texts[]	  = { sounds.c_str( ), materials.c_str( ), impact, pulse };
	for ( int i = 0; success && i < 4; ++i ) {
		success = PublishGeneratedFile( textPaths[ i ], texts[ i ], strlen( texts[ i ] ) );
		if ( success ) {
			owned.Append( textPaths[ i ] );
		}
	}
	// weapons.dat: 8/10 base energy, 450/1200 ms. The native weapon owns
	// charge/cost policy. Projectile damage follows the historical JKX port.
	static const char decls[] =
		"model demp2_world_model\n{\nmesh models/jk2/demp2_world.md5mesh\n}\n"
		"entityDef player_kyle_demp2\n{\n\"inherit\" \"player_kyle_rocket\"\n"
		"\"def_weapon6\" \"weapon_demp2\"\n}\n"
		"entityDef demp2_view_style\n{\n\"viewoffset\" \"0 0 0\"\n}\n"
		"entityDef weapon_demp2\n{\n\"inherit\" \"weapon_blaster\"\n\"weaponclass\" \"jkxWeaponDEMP2\"\n"
		"\"model_view\" \"demp2_view_model\"\n\"model_view_strogg\" \"demp2_view_model\"\n"
		"\"model_world\" \"demp2_world_model\"\n\"joint_attach\" \"PST_ATTACHER\"\n"
		"\"joint_view_barrel\" \"tag_flash\"\n\"joint_view_flash\" \"tag_flash\"\n\"launchFromBarrel\" \"1\"\n"
		"\"def_viewStyle\" \"demp2_view_style\"\n\"def_viewStyle1\" \"demp2_view_style\"\n"
		"\"clipSize\" \"0\"\n\"ammoType\" \"\"\n\"ammoRequired\" \"0\"\n\"power_cell_ammo\" \"1\"\n"
		"\"zoomFov\" \"-1\"\n\"fireRate\" \"0.45\"\n\"altFireRate\" \"1.2\"\n"
		"\"def_projectile\" \"demp2_projectile\"\n\"def_altprojectile\" \"demp2_alt_projectile\"\n"
		"\"def_hitscan\" \"\"\n\"def_althitscan\" \"\"\n"
		"\"snd_fire\" \"demp2_fire\"\n\"snd_alt_fire\" \"demp2_alt_fire\"\n"
		"\"snd_charge\" \"demp2_charge\"\n\"snd_raise\" \"demp2_select\"\n"
		"\"inv_icon\" \"textures/jk2/demp2_icon\"\n\"inv_name\" \"#str_981121\"\n"
		"\"flashColor\" \"0.6 0.6 1 1\"\n\"flashRadius\" \"125\"\n\"flashTime\" \"0.05\"\n"
		"\"primary_flash_color\" \"0.6 0.6 1\"\n\"alt_flash_color\" \"0.55 0.8 1\"\n"
		"\"fx_muzzleflash\" \"\"\n\"fx_altmuzzleflash\" \"\"\n"
		"\"fx_muzzleflash_world\" \"\"\n\"fx_altmuzzleflash_world\" \"\"\n}\n"
		"entityDef item_demp2\n{\n\"weapon_physics\" \"1\"\n\"spawnclass\" \"idMoveableItem\"\n"
		"\"model\" \"models/jk2/demp2_world.md5mesh\"\n\"inv_weapon\" \"weapon_demp2\"\n"
		"\"inv_ammo_powercell\" \"50\"\n"
		"\"inv_icon\" \"textures/jk2/demp2_icon\"\n\"inv_name\" \"#str_981121\"\n"
		"\"mins\" \"-10 -10 -2\"\n\"maxs\" \"10 10 12\"\n\"triggerbounds\" \"32 32 24\"\n"
		"\"snd_acquire\" \"demp2_pickup\"\n\"spin\" \"0\"\n\"respawn\" \"0\"\n\"no_respawn\" \"1\"\n}\n"
		"entityDef demp2_projectile\n{\n\"corpse_impacts\" \"1\"\n\"inherit\" \"projectile_blaster\"\n"
		"\"spawnclass\" \"jkxBoltProjectile\"\n\"def_bolt\" \"demp2_bolt\"\n"
		"\"def_damage\" \"demp2_damage\"\n\"def_splash_damage\" \"\"\n"
		"\"velocity\" \"1800 0 0\"\n\"gravity\" \"0\"\n\"fuse\" \"10\"\n\"detonate_on_fuse\" \"0\"\n"
		"\"detonate_on_world\" \"1\"\n\"detonate_on_actor\" \"1\"\n\"shield_reflectable\" \"0\"\n"
		"\"model\" \"\"\n\"model_tracer\" \"\"\n\"fx_fly\" \"\"\n\"snd_fly\" \"\"\n\"snd_tracer\" \"\"\n"
		"\"fx_impact\" \"effects/jk2/demp2_impact.fx\"\n\"snd_explode\" \"demp2_hit\"\n"
		"\"mtr_light_shader\" \"lights/defaultPointLight\"\n\"light_radius\" \"48\"\n\"light_color\" \"0.6 0.6 1\"\n"
		"\"mins\" \"-2 -2 -2\"\n\"maxs\" \"2 2 2\"\n}\n"
		"entityDef demp2_alt_projectile\n{\n\"inherit\" \"demp2_projectile\"\n\"demp2_alt\" \"1\"\n"
		"\"def_bolt\" \"demp2_alt_bolt\"\n\"def_damage\" \"demp2_pulse_damage\"\n"
		"\"def_splash_damage\" \"demp2_pulse_damage\"\n\"light_radius\" \"96\"\n\"light_color\" \"0.55 0.8 1\"\n"
		"\"fx_impact\" \"effects/jk2/demp2_pulse.fx\"\n\"fx_detonate\" "
		"\"effects/jk2/demp2_pulse.fx\"\n}\n"
		"entityDef demp2_damage\n{\n\"impact_push\" \"300\"\n\"blast_push\" \"1800\"\n\"damage\" "
		"\"15\"\n\"noDifficultyScale\" \"1\"\n\"demp\" \"1\"\n}\n"
		"entityDef demp2_pulse_damage\n{\n\"inherit\" \"demp2_damage\"\n\"radius\" \"256\"\n}\n"
		"entityDef demp2_bolt\n{\n\"layers\" \"2\"\n"
		"\"layer0_sprite\" \"1\"\n\"layer0_extent\" \"0 0 8.5\"\n\"layer0_color\" \"0.85 0.85 1 1\"\n"
		"\"layer0_material\" \"jkx/demp2/flash\"\n"
		"\"layer1_sprite\" \"1\"\n\"layer1_extent\" \"0 0 22.5\"\n\"layer1_color\" \"0.15 0 0.4 1\"\n"
		"\"layer1_material\" \"jkx/demp2/flare\"\n}\n"
		"entityDef demp2_alt_bolt\n{\n\"inherit\" \"demp2_bolt\"\n\"layers\" \"3\"\n"
		"\"layer2_sprite\" \"1\"\n\"layer2_extent\" \"0 0 13\"\n\"layer2_color\" \"0.55 0.8 1 0.7\"\n"
		"\"layer2_material\" \"jkx/demp2/arc\"\n}\n";
	if ( success && PublishGeneratedFile( definition, decls, sizeof( decls ) - 1 ) ) {
		common->Printf( "jkxQ3Convert: exported native JK2 player DEMP2 bundle\n" );
		return;
	}
	for ( int i = owned.Num( ) - 1; i >= 0; --i ) {
		fileSystem->RemoveFileChecked( owned[ i ] );
	}
	common->Warning( "jkxQ3Convert: player DEMP2 export failed" );
}

#include "Q3Thermal.inl"
#include "Q3DisruptorRings.inl"

static bool PublishThermalDefinition( assetSet_t &assets ) {
	const char decls[] =
		"model thermal_world_model\n{\nmesh models/jk2/thermal_world.md5mesh\n}\n"
		"entityDef player_kyle_thermal\n{\n\"inherit\" \"player_kyle_demp2\"\n"
		"\"def_weapon9\" \"weapon_thermal\"\n}\n"
		"entityDef thermal_view_style\n{\n\"viewoffset\" \"0 0 0\"\n}\n"
		"entityDef weapon_thermal\n{\n\"inherit\" \"weapon_blaster\"\n\"weaponclass\" \"jkxWeaponThermal\"\n"
		"\"model_view\" \"thermal_view_model\"\n\"model_view_strogg\" \"thermal_view_model\"\n"
		"\"model_world\" \"thermal_world_model\"\n\"joint_attach\" \"PST_ATTACHER\"\n"
		"\"joint_view_barrel\" \"tag_flash\"\n\"joint_view_flash\" \"tag_flash\"\n\"launchFromBarrel\" \"1\"\n"
		"\"def_viewStyle\" \"thermal_view_style\"\n\"def_viewStyle1\" \"thermal_view_style\"\n"
		"\"clipSize\" \"0\"\n\"ammoType\" \"\"\n\"ammoRequired\" \"0\"\n\"thermal_ammo\" \"1\"\n\"zoomFov\" "
		"\"-1\"\n"
		"\"fireRate\" \"0.8\"\n\"altFireRate\" \"0.4\"\n\"def_hitscan\" \"\"\n\"def_althitscan\" \"\"\n"
		"\"def_projectile\" \"thermal_projectile\"\n\"def_altprojectile\" \"thermal_impact_projectile\"\n"
		"\"snd_fire\" \"thermal_fire\"\n\"snd_alt_fire\" \"thermal_fire\"\n"
		"\"snd_charge\" \"thermal_charge\"\n\"snd_raise\" \"thermal_select\"\n"
		"\"inv_icon\" \"textures/jk2/thermal_icon\"\n\"inv_name\" \"#str_981122\"\n"
		"\"flashRadius\" \"0\"\n\"fx_muzzleflash\" \"\"\n\"fx_altmuzzleflash\" \"\"\n"
		"\"fx_muzzleflash_world\" \"\"\n\"fx_altmuzzleflash_world\" \"\"\n}\n"
		"entityDef ammo_thermal\n{\n\"spawnclass\" \"idItem\"\n"
		"\"model\" \"models/jk2/thermal_ammo.lwo\"\n\"inv_ammo_thermal\" \"4\"\n"
		"\"inv_weapon\" \"weapon_thermal\"\n\"inv_name\" \"#str_981122\"\n"
		"\"mins\" \"-16 -16 0\"\n\"maxs\" \"16 16 16\"\n\"triggerbounds\" \"32 32 24\"\n"
		"\"spin\" \"0\"\n\"respawn\" \"0\"\n\"no_respawn\" \"1\"\n}\n"
		"entityDef weapon_thermal_pickup\n{\n\"inherit\" \"ammo_thermal\"\n"
		"\"model\" \"models/jk2/thermal_world.md5mesh\"\n\"inv_ammo_thermal\" \"50\"\n}\n"
		"entityDef thermal_projectile\n{\n\"corpse_impacts\" \"0\"\n\"inherit\" \"projectile_grenade\"\n"
		"\"spawnclass\" \"jkxThermalProjectile\"\n\"model\" \"models/jk2/thermal_projectile.lwo\"\n"
		"\"speed\" \"900\"\n\"velocity\" \"900 0 0\"\n\"gravity\" \"1\"\n\"fuse\" \"4\"\n\"fuse_atrest\" "
		"\"0\"\n\"fuse_random\" \"0\"\n\"no_contents\" \"0\"\n\"health\" "
		"\"15\"\n\"snd_warning\" \"thermal_warning\"\n"
		"\"detonate_on_fuse\" \"1\"\n\"detonate_on_world\" \"0\"\n\"detonate_on_actor\" \"1\"\n"
		"\"bounce\" \"0.65\"\n\"bounce_count\" \"-1\"\n\"mins\" \"-4 -4 -4\"\n\"maxs\" \"4 4 4\"\n"
		"\"def_damage\" \"thermal_direct\"\n\"def_splash_damage\" \"thermal_damage\"\n"
		"\"snd_fly\" \"thermal_flight\"\n\"snd_bounce\" \"thermal_bounce\"\n\"snd_explode\" "
		"\"thermal_explode\"\n"
		"\"fx_fly\" \"\"\n\"fx_impact\" \"\"\n\"detonate_fx_only\" \"1\"\n"
		"\"fx_detonate\" \"effects/explosions/surface/medium.fx\"\n}\n"
		"entityDef thermal_impact_projectile\n{\n\"inherit\" \"thermal_projectile\"\n"
		"\"thermal_alt\" \"1\"\n\"detonate_on_world\" \"1\"\n}\n"
		"entityDef thermal_direct\n{\n\"inherit\" \"thermal_damage\"\n\"damage\" \"100\"\n}\nentityDef "
		"thermal_damage\n{\n\"impact_push\" \"300\"\n\"blast_push\" \"1800\"\n\"damage\" "
		"\"90\"\n\"radius\" \"128\"\n\"noDifficultyScale\" \"1\"\n}\n";
	idStr text = decls;
	return ThermalShockwave( assets, text ) && PublishGeneratedFile( "def/player_thermal.def", text, text.Length( ) );
}

static void ExportJK2PlayerThermal( const char *base ) {
	if ( fileSystem->ReadFile( "def/player_demp2.def", NULL ) <= 0 ) {
		common->Warning( "jkxQ3Convert: export jk2-player-demp2 before the thermal bundle" );
		return;
	}
	const idStr definition	  = "def/player_thermal.def";
	const idStr soundsPath	  = "sound/player_thermal.sndshd";
	const idStr materialsPath = "materials/jk2/thermal.mtr";
	const idStr effectPath	  = "effects/jk2/thermal_explosion.fx";
	const idStr worldPath	  = "models/jk2/thermal_world.md5mesh";
	const idStr slots[]		  = { definition, soundsPath, materialsPath, effectPath, worldPath };
	for ( const idStr &slot : slots ) {
		if ( !RefreshFileSlotAvailable( slot ) ) {
			common->Warning( "jkxQ3Convert: thermal bundle output already exists: %s", slot.c_str( ) );
			return;
		}
	}
	assetSet_t assets;
	if ( !OpenSources( base, assets ) ) {
		return;
	}
	idList<idStr> owned;
	bool		  success = ExportTaggedWeaponView( base, JK2_VIEW_THERMAL, &owned );
	if ( success ) {
		const int before = owned.Num( );
		ExportSkeletal( base, "models/weapons2/thermal/thermal_w.glm", "*default", "thermal_world", NULL, NULL, "-",
						0.0f, false, &owned );
		success = owned.Num( ) > before;
	}
	if ( success ) {
		success = ExportStaticMd3( base, "models/weapons2/thermal/thermal_proj.md3", "thermal_projectile", &owned ) &&
				  ExportStaticMd3( base, "models/weapons2/thermal/thermal_pu.md3", "thermal_ammo", &owned );
	}

	const weaponStage_t	 images[] = { { "gfx/misc/exp02_2.jpg", "fire" },
									  { "gfx/misc/exp02_3.jpg", "fire2" },
									  { "gfx/misc/steam.jpg", "smoke" },
									  { "gfx/misc/shockwave.jpg", "shockwave" },
									  { "gfx/hud/w_icon_thermal.tga", "icon" } };
	idStr				 materials;
	success = success && BindWeaponStages( assets, owned, "thermal", images, materials );

	struct thermalCue_t {
		const char *source;
		const char *name;
		bool		loop;
	};

	const thermalCue_t cues[] = { { "fire.mp3", "fire", false },	   { "charge.mp3", "charge", false },
								  { "select.mp3", "select", false },   { "explode.mp3", "explode", false },
								  { "bounce1.mp3", "bounce1", false }, { "bounce2.mp3", "bounce2", false },
								  { "thermloop.wav", "flight", true }, { "warning.mp3", "warning", false } };
	idStr			   sounds;
	uint64_t		   outputBudget = 8u * 1024u * 1024u;
	uint64_t		   workBudget	= bspSettings_t( ).maximumReferences;
	idStr			   bounce;
	for ( const thermalCue_t &cue : cues ) {
		if ( !success ) {
			break;
		}
		const idStr		 sourceName = idStr( "sound/weapons/thermal/" ) + cue.source;
		idStr			 sample;
		assetReference_t source;
		success = ResolveIcarusSound( assets, sourceName, source ) &&
				  BindRetailSound( assets, source, sample, owned, 512u * 1024u, &outputBudget, &workBudget );
		if ( success ) {
			if ( !idStr::Cmpn( cue.name, "bounce", 6 ) ) {
				bounce += sample + "\n";
			}
			sounds += va( "thermal_%s\n{\n%s%s\n}\n", cue.name, cue.loop ? "looping\n" : "", sample.c_str( ) );
		}
	}
	sounds += "thermal_bounce\n{\n" + bounce + "}\n";
	const char		  effect[]	  = "effect effects/jk2/thermal_explosion\n{\nsize 256\n"
									"spawner \"fire\"\n{\ncount 3,3\nsprite\n{\nduration 0.7,0.7\nblend add\n"
									"material \"jkx/thermal/fire\"\nstart { size { point 22,22 } fade { point 1 } }\n"
									"end { size { point 58,58 } fade { point 0 } }\n}\n}\n"
									"spawner \"smoke\"\n{\ncount 3,3\nsprite\n{\nduration 2,2\nblend add\n"
									"material \"jkx/thermal/smoke\"\nstart { size { point 8,8 } fade { point 0.5 } }\n"
									"end { size { point 64,64 } fade { point 0 } }\n}\n}\n"
									"spawner \"shockwave\"\n{\ncount 1,1\nsprite\n{\nduration 0.4,0.4\nblend add\n"
									"material \"jkx/thermal/shockwave\"\nstart { size { point 1,1 } fade { point 1 } }\n"
									"end { size { point 125,125 } fade { point 0 } }\n}\n}\n}\n";
	const idStr		  textPaths[] = { soundsPath, materialsPath, effectPath };
	const char *const texts[]	  = { sounds.c_str( ), materials.c_str( ), effect };
	for ( int i = 0; success && i < 3; ++i ) {
		success = PublishGeneratedFile( textPaths[ i ], texts[ i ], strlen( texts[ i ] ) );
		if ( success ) {
			owned.Append( textPaths[ i ] );
		}
	}
	if ( success && PublishThermalDefinition( assets ) ) {
		common->Printf( "jkxQ3Convert: exported native JK2 player thermal detonator bundle\n" );
		return;
	}
	for ( int i = owned.Num( ) - 1; i >= 0; --i ) {
		fileSystem->RemoveFileChecked( owned[ i ] );
	}
	common->Warning( "jkxQ3Convert: player thermal export failed" );
}

static bool PublishDisruptorDefinition( assetSet_t &assets ) {
	const char decls[] =
		"model disruptor_world_model\n{\nmesh models/jk2/disruptor_world.md5mesh\n}\n"
		"entityDef player_kyle_disruptor\n{\n\"inherit\" \"player_kyle_bowcaster\"\n"
		"\"def_weapon3\" \"weapon_disruptor\"\n}\n"
		"entityDef disruptor_smoke\n{\n\"spawnclass\" \"jkxDisruptorSmoke\"\n}\n"
		"entityDef disruptor_view_style\n{\n\"viewoffset\" \"0 0 0\"\n}\n"
		"entityDef weapon_disruptor\n{\n\"inherit\" \"weapon_blaster\"\n\"weaponclass\" \"jkxWeaponDisruptor\"\n"
		"\"disruptor\" \"1\"\n\"power_cell_ammo\" \"1\"\n"
		"\"model_view\" \"disruptor_view_model\"\n\"model_view_strogg\" \"disruptor_view_model\"\n"
		"\"model_world\" \"disruptor_world_model\"\n\"joint_attach\" \"PST_ATTACHER\"\n"
		"\"joint_view_barrel\" \"tag_flash\"\n\"joint_view_flash\" \"tag_flash\"\n\"launchFromBarrel\" \"0\"\n"
		"\"def_viewStyle\" \"disruptor_view_style\"\n\"def_viewStyle1\" \"disruptor_view_style\"\n"
		"\"clipSize\" \"0\"\n\"ammoType\" \"\"\n\"ammoRequired\" \"0\"\n\"zoomFov\" \"30\"\n"
		"\"fireRate\" \"0.6\"\n\"altFireRate\" \"1.3\"\n"
		"\"def_hitscan\" \"disruptor_hitscan\"\n\"def_althitscan\" \"disruptor_alt_hitscan\"\n"
		"\"def_projectile\" \"\"\n\"def_altprojectile\" \"\"\n"
		"\"snd_fire\" \"disruptor_fire\"\n\"snd_alt_fire\" \"disruptor_alt_fire\"\n"
		"\"snd_charge\" \"disruptor_charge\"\n\"snd_raise\" \"disruptor_select\"\n"
		"\"snd_zoomin\" \"disruptor_zoom_start\"\n\"snd_zoomout\" \"disruptor_zoom_end\"\n"
		"\"inv_icon\" \"textures/jk2/disruptor_icon\"\n\"inv_name\" \"#str_981124\"\n"
		"\"flashRadius\" \"64\"\n\"flashColor\" \"1 0.7 0.2\"\n"
		"\"primary_flash_color\" \"1 0.7 0.2\"\n\"alt_flash_color\" \"1 0.7 0.2\"\n"
		"\"mtr_flashShader\" \"jkx/disruptor/flash\"\n"
		"\"fx_muzzleflash\" \"\"\n\"fx_altmuzzleflash\" \"\"\n"
		"\"fx_muzzleflash_world\" \"\"\n\"fx_altmuzzleflash_world\" \"\"\n}\n"
		"entityDef weapon_disruptor_pickup\n{\n\"spawnclass\" \"idItem\"\n"
		"\"model\" \"models/jk2/disruptor_world.md5mesh\"\n\"inv_weapon\" \"weapon_disruptor\"\n"
		"\"inv_ammo_powercell\" \"50\"\n\"inv_name\" \"#str_981124\"\n"
		"\"inv_icon\" \"textures/jk2/disruptor_icon\"\n"
		"\"mins\" \"-10 -10 -2\"\n\"maxs\" \"10 10 12\"\n\"triggerbounds\" \"32 32 24\"\n"
		"\"spin\" \"0\"\n\"respawn\" \"0\"\n\"no_respawn\" \"1\"\n}\n"
		"entityDef disruptor_hitscan\n{\n\"impact_push\" \"300\"\n\"def_damage\" \"disruptor_damage\"\n"
		"\"range\" \"8192\"\n\"penetrate\" \"0\"\n\"trace_size\" \"0\"\n"
		"\"tracerchance\" \"1\"\n\"fx_tracer\" \"effects/jk2/disruptor_tracer.fx\"\n"
		"\"fx_impact\" \"effects/jk2/disruptor_impact.fx\"\n}\n"
		"entityDef disruptor_alt_hitscan\n{\n\"inherit\" \"disruptor_hitscan\"\n"
		"\"def_damage\" \"disruptor_alt_damage\"\n}\n"
		"entityDef disruptor_damage\n{\n\"impact_push\" \"300\"\n\"blast_push\" \"1800\"\n\"damage\" "
		"\"14\"\n\"noDifficultyScale\" \"1\"\n}\n"
		"entityDef disruptor_alt_damage\n{\n\"impact_push\" \"300\"\n\"blast_push\" \"1800\"\n\"damage\" "
		"\"12\"\n\"noDifficultyScale\" \"1\"\n}\n";
	idStr declarations = decls;
	return DisruptorRings( assets, declarations ) &&
		   PublishGeneratedFile( "def/player_disruptor.def", declarations.c_str( ), declarations.Length( ) );
}

static void ExportJK2PlayerDisruptor( const char *base ) {
	if ( fileSystem->ReadFile( "def/player_bowcaster.def", NULL ) <= 0 ) {
		common->Warning( "jkxQ3Convert: export jk2-player-bowcaster before the disruptor bundle" );
		return;
	}
	const idStr definition	 = "def/player_disruptor.def";
	const idStr soundPath	 = "sound/player_disruptor.sndshd";
	const idStr materialPath = "materials/jk2/disruptor.mtr";
	const idStr tracerPath	 = "effects/jk2/disruptor_tracer.fx";
	const idStr impactPath	 = "effects/jk2/disruptor_impact.fx";
	const idStr worldPath	 = "models/jk2/disruptor_world.md5mesh";
	const idStr outputs[]	 = { definition, soundPath, materialPath, tracerPath, impactPath, worldPath };
	for ( const idStr &path : outputs ) {
		if ( !RefreshFileSlotAvailable( path ) ) {
			common->Warning( "jkxQ3Convert: disruptor bundle output already exists: %s", path.c_str( ) );
			return;
		}
	}
	assetSet_t assets;
	if ( !OpenSources( base, assets ) ) {
		return;
	}
	idList<idStr> owned;
	bool		  success = ExportTaggedWeaponView( base, JK2_VIEW_DISRUPTOR, &owned );
	if ( success ) {
		const int before = owned.Num( );
		ExportSkeletal( base, "models/weapons2/disruptor/disruptor_w.glm", "*default", "disruptor_world", NULL, NULL,
						"-", 0.0f, false, &owned );
		success = owned.Num( ) > before;
	}

	const weaponStage_t	   images[] = { { "gfx/effects/sabers/orange_line.jpg", "beam" },
										{ "gfx/effects/smoketrail.jpg", "smoke" },
										{ "gfx/effects/whiteflare.jpg", "impact" },
										{ "gfx/effects/bryarfrontflash.jpg", "flash" },
										{ "gfx/hud/w_icon_disruptor.tga", "icon" } };
	idStr				   materials;
	for ( const weaponStage_t &image : images ) {
		if ( !success ) {
			break;
		}
		idStr path;
		success = BindRetailArt( assets, owned, image.source, path, 512u * 1024u );
		if ( !success ) {
			break;
		}
		if ( !idStr::Cmp( image.name, "icon" ) ) {
			materials += WeaponIconStage( "disruptor", path );
		} else if ( !idStr::Cmp( image.name, "smoke" ) ) {
			// Both gfx2.shader definitions stretch and scroll two additive passes.
			materials += va( "jkx/disruptor/smoke\n{\ntranslucent\nnoShadows\ntwoSided\n"
							 "{\nblend add\nmap %s\nvertexColor\nscale 1, 0.7\nscroll 0, time * -0.2\n}\n"
							 "{\nblend add\nmap %s\nvertexColor\nscale 1, 0.3\nscroll 0, time * -0.3\n}\n}\n",
							 path.c_str( ), path.c_str( ) );
		} else {
			materials += va( "jkx/disruptor/%s\n{\ntranslucent\nnoShadows\ntwoSided\n"
							 "{\nblend add\nmap %s\nclamp\ncolored\n}\n}\n",
							 image.name, path.c_str( ) );
		}
	}

	struct disruptorCue_t {
		const char *source;
		const char *name;
		bool		loop;
	};

	const disruptorCue_t cues[] = { { "fire.mp3", "fire", false },		   { "alt_fire.mp3", "alt_fire", false },
									{ "altcharge.mp3", "charge", false },  { "select.mp3", "select", false },
									{ "hit_wall.mp3", "hit", false },	   { "zoomstart.mp3", "zoom_start", false },
									{ "zoomloop.wav", "zoom_loop", true }, { "zoomend.mp3", "zoom_end", false } };
	idStr				 sounds;
	uint64_t			 outputBudget = 8u * 1024u * 1024u;
	uint64_t			 workBudget	  = bspSettings_t( ).maximumReferences;
	for ( const disruptorCue_t &cue : cues ) {
		if ( !success ) {
			break;
		}
		const idStr		 sourceName = idStr( "sound/weapons/disruptor/" ) + cue.source;
		idStr			 sample;
		assetReference_t source;
		success = ResolveIcarusSound( assets, sourceName, source ) &&
				  BindRetailSound( assets, source, sample, owned, 512u * 1024u, &outputBudget, &workBudget );
		if ( success ) {
			sounds += va( "disruptor_%s\n{\n%s%s\n}\n", cue.name, cue.loop ? "looping\n" : "", sample.c_str( ) );
		}
	}
	// Historical Arsenal uses an orange line. Native BSE binds its length to the hitscan endpoint.
	const char tracer[] = "effect effects/jk2/disruptor_tracer\n{\nsize 3\n"
						  "spawner \"beam\"\n{\ncount 1,1\nlocked\nline\n{\nduration 0.12,0.12\nblend add\n"
						  "material \"jkx/disruptor/beam\"\nstart { size { point 2 } tint { point 1,1,1 } "
						  "length { line 0,0,0,0,0,0 useEndOrigin } }\n"
						  "motion { fade { envelope linear } length { envelope linear } }\n}\n}\n}\n";
	const char impact[] =
		"effect effects/jk2/disruptor_impact\n{\nsize 32\n"
		"sound \"impact_audio\" { soundShader \"disruptor_hit\" }\n"
		"spawner \"impact\"\n{\ncount 1,1\nsprite\n{\nduration 0.3,0.3\nblend add\n"
		"material \"jkx/disruptor/impact\"\nstart { size { point 12,12 } tint { point 1,0.3,0.1 } fade { point 1 } }\n"
		"motion { size { envelope linear } fade { envelope linear } }\n"
		"end { size { point 3,3 } fade { point 0 } }\n}\n}\n}\n";
	const idStr		  textPaths[] = { soundPath, materialPath, tracerPath, impactPath };
	const char *const texts[]	  = { sounds.c_str( ), materials.c_str( ), tracer, impact };
	for ( int i = 0; success && i < 4; ++i ) {
		success = PublishGeneratedFile( textPaths[ i ], texts[ i ], strlen( texts[ i ] ) );
		if ( success ) {
			owned.Append( textPaths[ i ] );
		}
	}
	if ( success && PublishDisruptorDefinition( assets ) ) {
		common->Printf( "jkxQ3Convert: exported native JK2 player disruptor bundle\n" );
		return;
	}
	for ( int i = owned.Num( ) - 1; i >= 0; --i ) {
		fileSystem->RemoveFileChecked( owned[ i ] );
	}
	common->Warning( "jkxQ3Convert: player disruptor export failed" );
}

static idStr PlayerDeployableDecl( bool pack ) {
	const char *name		 = pack ? "detpack" : "tripmine";
	const char *previous	 = pack ? "tripmine" : "disruptor";
	const int	slot		 = pack ? 11 : 10;
	const int	label		 = pack ? 981126 : 981125;
	idStr		declarations = va( "model %s_world_model\n{\nmesh models/jk2/%s_world.md5mesh\n}\n", name, name );
	declarations += va( "entityDef player_kyle_%s\n{\n\"inherit\" \"player_kyle_%s\"\n"
						"\"def_weapon%d\" \"weapon_%s\"\n}\n",
						name, previous, slot, name );
	declarations += va( "entityDef %s_view_style\n{\n\"viewoffset\" \"0 0 0\"\n}\n", name );
	declarations += va( "entityDef weapon_%s\n{\n\"inherit\" \"weapon_blaster\"\n"
						"\"weaponclass\" \"%s\"\n\"%s_ammo\" \"1\"\n"
						"\"model_view\" \"%s_view_model\"\n\"model_view_strogg\" \"%s_view_model\"\n"
						"\"model_world\" \"%s_world_model\"\n\"joint_attach\" \"PST_ATTACHER\"\n"
						"\"joint_view_barrel\" \"tag_flash\"\n\"joint_view_flash\" \"tag_flash\"\n"
						"\"def_viewStyle\" \"%s_view_style\"\n\"def_viewStyle1\" \"%s_view_style\"\n"
						"\"clipSize\" \"0\"\n\"ammoType\" \"\"\n\"ammoRequired\" \"0\"\n\"zoomFov\" \"-1\"\n"
						"\"fireRate\" \"0.8\"\n\"altFireRate\" \"0.4\"\n\"def_hitscan\" \"\"\n\"def_althitscan\" \"\"\n"
						"\"def_projectile\" \"%s_projectile\"\n\"def_altprojectile\" \"%s_%s\"\n"
						"\"snd_fire\" \"%s_fire\"\n\"snd_alt_fire\" \"%s_fire\"\n\"snd_raise\" \"%s_select\"\n"
						"\"inv_icon\" \"textures/jk2/%s_icon\"\n\"inv_name\" \"#str_%d\"\n"
						"\"flashRadius\" \"0\"\n\"fx_muzzleflash\" \"\"\n\"fx_altmuzzleflash\" \"\"\n"
						"\"fx_muzzleflash_world\" \"\"\n\"fx_altmuzzleflash_world\" \"\"\n}\n",
						name, pack ? "jkxWeaponDetPack" : "jkxWeaponTripMine", name, name, name, name, name, name, name,
						name, pack ? "projectile" : "proximity_projectile", name, name, name, name, label );
	declarations += va( "entityDef ammo_%s\n{\n\"spawnclass\" \"idItem\"\n"
						"\"model\" \"models/jk2/%s_ammo.lwo\"\n\"inv_ammo_%s\" \"3\"\n"
						"\"inv_weapon\" \"weapon_%s\"\n\"inv_name\" \"#str_%d\"\n"
						"\"mins\" \"-8 -8 0\"\n\"maxs\" \"8 8 16\"\n\"triggerbounds\" \"32 32 24\"\n"
						"\"spin\" \"0\"\n\"respawn\" \"0\"\n\"no_respawn\" \"1\"\n}\n",
						name, name, name, name, label );
	declarations += va( "entityDef weapon_%s_pickup\n{\n\"inherit\" \"ammo_%s\"\n"
						"\"model\" \"models/jk2/%s_world.md5mesh\"\n\"inv_ammo_%s\" \"50\"\n}\n",
						name, name, name, name );
	declarations +=
		va( "entityDef %s_projectile\n{\n\"corpse_impacts\" \"1\"\n\"inherit\" \"projectile_grenade\"\n"
			"\"spawnclass\" \"jkxDeployedCharge\"\n\"deploy\" \"%d\"\n"
			"\"model\" \"models/jk2/%s_deployed.lwo\"\n\"speed\" \"%d\"\n\"velocity\" \"%d 0 0\"\n"
			"\"gravity\" \"1\"\n\"fuse\" \"300\"\n\"detonate_on_fuse\" \"0\"\n"
			"\"detonate_on_world\" \"0\"\n\"detonate_on_actor\" \"1\"\n\"detonate_on_death\" \"1\"\n"
			"\"health\" \"5\"\n\"mins\" \"-3 -3 -3\"\n\"maxs\" \"3 3 3\"\n"
			"\"def_damage\" \"%s_damage\"\n\"def_splash_damage\" \"%s_damage\"\n"
			"\"snd_explode\" \"%s_explode\"\n\"snd_bounce\" \"%s_stick\"\n\"snd_fly\" \"\"\n"
			"\"snd_warning\" \"%s_warning\"\n%s\"fx_fly\" \"\"\n\"fx_impact\" \"\"\n\"detonate_fx_only\" \"1\"\n"
			"\"fx_detonate\" \"effects/explosions/surface/medium.fx\"\n"
			"\"mtr_trip_beam\" \"jkx/tripmine/beam\"\n}\n",
			name, pack ? 2 : 1, name, pack ? 500 : 250, pack ? 500 : 250, name, name, name, name, name,
			pack ? "" : "\"snd_hum\" \"tripmine_hum\"\n" );
	if ( !pack ) {
		declarations += "entityDef tripmine_proximity_projectile\n{\n\"inherit\" "
						"\"tripmine_projectile\"\n\"proximity\" \"1\"\n}\n";
	}
	declarations += va( "entityDef %s_damage\n{\n\"impact_push\" \"300\"\n\"blast_push\" "
						"\"1800\"\n\"damage\" \"100\"\n\"radius\" \"200\"\n\"noDifficultyScale\" \"1\"\n%s}\n",
						name, pack ? "" : "\"arenaSplash\" \"1\"\n" );
	return declarations;
}

static void ExportJK2PlayerDeployable( const char *base, bool pack ) {
	const char *name	 = pack ? "detpack" : "tripmine";
	const char *previous = pack ? "tripmine" : "disruptor";
	if ( fileSystem->ReadFile( va( "def/player_%s.def", previous ), NULL ) <= 0 ||
		 fileSystem->ReadFile( "effects/jk2/thermal_explosion.fx", NULL ) <= 0 ) {
		common->Warning( "jkxQ3Convert: export jk2-player-%s before the %s bundle", previous, name );
		return;
	}
	const idStr definition	 = va( "def/player_%s.def", name );
	const idStr soundPath	 = va( "sound/player_%s.sndshd", name );
	const idStr materialPath = va( "materials/jk2/%s.mtr", name );
	idStr		iconPath;
	const idStr worldPath	 = va( "models/jk2/%s_world.md5mesh", name );
	const idStr deployedPath = va( "models/jk2/%s_deployed.lwo", name );
	const idStr outputs[]	 = { definition, soundPath, materialPath, worldPath, deployedPath };
	for ( const idStr &path : outputs ) {
		if ( !RefreshFileSlotAvailable( path ) ) {
			common->Warning( "jkxQ3Convert: %s bundle output already exists: %s", name, path.c_str( ) );
			return;
		}
	}
	assetSet_t assets;
	if ( !OpenSources( base, assets ) ) {
		return;
	}
	idList<idStr> owned;
	bool		  success = ExportTaggedWeaponView( base, pack ? JK2_VIEW_DETPACK : JK2_VIEW_TRIPMINE, &owned );
	// Surface export uses va() repeatedly and can wrap its temporary ring
	// before the last material is named. Own the stems for the whole call.
	const idStr	  worldStem	   = idStr( name ) + "_world";
	const idStr	  deployedStem = idStr( name ) + "_deployed";
	const idStr	  ammoStem	   = idStr( name ) + "_ammo";
	const char	 *worldSource =
		pack ? "models/weapons2/detpack/det_pack_w.glm" : "models/weapons2/laser_trap/laser_trap_w.glm";
	if ( success ) {
		const int before = owned.Num( );
		ExportSkeletal( base, worldSource, "*default", worldStem, NULL, NULL, "-", 0.0f, false, &owned );
		success = owned.Num( ) > before;
	}
	if ( success ) {
		const int before = owned.Num( );
		const char *projectileSource = pack ? "models/weapons2/detpack/det_pack_proj.glm" : worldSource;
		// idProjectile has no animator. Export the rigid projectile as a static model.
		ExportSkeletal( base, projectileSource, "*default", deployedStem, NULL, NULL, "-", 0.0f, false, &owned, NULL,
						NULL, NULL, 1, true );
		success = owned.Num( ) > before;
	}
	if ( success ) {
		success = ExportStaticMd3(
			base, pack ? "models/weapons2/detpack/det_pack_pu.md3" : "models/weapons2/laser_trap/laser_trap_pu.md3",
			ammoStem, &owned );
	}
	if ( success ) {
		const idStr member = va( "gfx/hud/w_icon_%s.tga", name );
		success			   = BindRetailArt( assets, owned, member, iconPath, 512u * 1024u );
	}
	idStr materials;
	if ( success && !pack ) {
		idStr beamPath;
		success = BindRetailArt( assets, owned, "gfx/misc/whiteline2.jpg", beamPath, 512u * 1024u );
		if ( success ) {
			materials = "jkx/tripmine/beam\n{\ntranslucent\nnoShadows\ntwoSided\n"
						"{\nblend add\nmap " +
						beamPath +
						"\nzeroclamp\n"
						"rotate 0.25\ncenterScale 0, 1\nred 0\ngreen 0\nblue 0.12\n}\n"
						"{\nblend add\nmap " +
						beamPath +
						"\nzeroclamp\n"
						"rotate 0.25\ncenterScale 0, 10\nred 0.05\ngreen 0.05\nblue 0.15\n}\n}\n";
		}
	}
	// Both icons receive native GUI materials; no game-world emission is added.
	materials += va( "textures/jk2/%s_icon\n{\nnoShadows\n{\nblend blend\nmap %s\n}\n}\n", name, iconPath.c_str( ) );

	struct deployCue_t {
		const char *source;
		const char *alias;
		bool		loop;
	};

	const deployCue_t cues[] = { { "fire.mp3", "fire", false },		  { "stick.mp3", "stick", false },
								 { "warning.mp3", "warning", false }, { "select.mp3", "select", false },
								 { "explode.mp3", "explode", false }, { "hum_loop.wav", "hum", true } };
	idStr			  sounds;
	uint64_t		  outputBudget = 8u * 1024u * 1024u;
	uint64_t		  workBudget   = bspSettings_t( ).maximumReferences;
	for ( int i = 0; success && i < ( pack ? 5 : 6 ); ++i ) {
		assetReference_t   source;
		const deployCue_t &cue		  = cues[ i ];
		const char		  *directory  = pack || i == 3 || i == 4 ? "detpack" : "laser_trap";
		const idStr		   sourceName = va( "sound/weapons/%s/%s", directory, cue.source );
		idStr			   sample;
		success = ResolveIcarusSound( assets, sourceName, source ) &&
				  BindRetailSound( assets, source, sample, owned, 512u * 1024u, &outputBudget, &workBudget );
		if ( success ) {
			sounds += va( "%s_%s\n{\n%s%s\n}\n", name, cue.alias, cue.loop ? "looping\n" : "", sample.c_str( ) );
		}
	}
	const idStr		  textPaths[] = { soundPath, materialPath };
	const char *const texts[]	  = { sounds.c_str( ), materials.c_str( ) };
	for ( int i = 0; success && i < 2; ++i ) {
		success = PublishGeneratedFile( textPaths[ i ], texts[ i ], strlen( texts[ i ] ) );
		if ( success ) {
			owned.Append( textPaths[ i ] );
		}
	}
	const idStr declarations = PlayerDeployableDecl( pack );
	if ( success && PublishGeneratedFile( definition, declarations.c_str( ), declarations.Length( ) ) ) {
		common->Printf( "jkxQ3Convert: exported native JK2 player %s bundle\n", name );
		return;
	}
	for ( int i = owned.Num( ) - 1; i >= 0; --i ) {
		fileSystem->RemoveFileChecked( owned[ i ] );
	}
	common->Warning( "jkxQ3Convert: player %s export failed", name );
}

static void ExportJK2ArsenalPickups( const char *base ) {
	const staticItem_t rocketsModel	  = { "models/items/rockets.md3" };
	const char *const  dependencies[] = {
		"def/player_repeater.def",	"def/player_flechette.def", "def/player_rocket.def",
		"def/player_demp2.def",		"def/player_thermal.def",	"def/player_bowcaster.def",
		"def/player_disruptor.def", "def/player_tripmine.def",	"def/player_detpack.def",
		"def/player_baton.def",		"def/e11_player.def",		"sound/jk2/weapons/w_pkup.wav" };
	for ( const char *dependency : dependencies ) {
		if ( !HasArsenalAsset( dependency ) ) {
			common->Warning( "jkxQ3Convert: arsenal pickup dependency is missing: %s", dependency );
			return;
		}
	}
	const idStr output		 = "def/arsenal_pickups.def";
	idStr		iconPath;
	const idStr materialPath = "materials/jk2/arsenal_pickups.mtr";
	const idStr paths[]		 = { output, materialPath };
	for ( const idStr &path : paths ) {
		if ( !RefreshFileSlotAvailable( path ) ) {
			common->Warning( "jkxQ3Convert: arsenal pickup output already exists: %s", path.c_str( ) );
			return;
		}
	}
	idList<idStr>		  owned;
	bool				  success = rocketsModel.Export( base, owned );
	assetSet_t			  assets;
	success				 = success && OpenSources( base, assets ) &&
						   BindRetailArt( assets, owned, "gfx/hud/rockets.tga", iconPath, 512u * 1024u );
	const idStr material = "textures/jk2/arsenal_rockets_icon\n{\nnoShadows\n"
						   "{\nblend blend\nmap " +
						   iconPath + "\n}\n}\n";
	if ( success && PublishGeneratedFile( materialPath, material.c_str( ), material.Length( ) ) ) {
		owned.Append( materialPath );
	} else {
		success = false;
	}

	struct pickup_t {
		const char *name;
		const char *model;
		const char *pool;
		int			label;
	};

	const pickup_t missing[] = { { "bowcaster", "bowcaster", "powercell", 981123 },
								 { "repeater", "repeater", "metal_bolts", 981118 },
								 { "flechette", "flechette", "metal_bolts", 981119 },
								 { "rocket", "rocket", "rocketlauncher", 981120 } };
	idStr		   declarations;
	for ( const pickup_t &pickup : missing ) {
		declarations += va( "entityDef weapon_%s_pickup\n{\n\"spawnclass\" \"idItem\"\n"
							"\"model\" \"models/jk2/%s_world.md5mesh\"\n\"inv_weapon\" \"weapon_%s\"\n"
							"\"inv_ammo_%s\" \"50\"\n\"inv_name\" \"#str_%d\"\n"
							"\"inv_icon\" \"textures/jk2/%s_icon\"\n\"snd_acquire\" \"e11_player_pickup\"\n"
							"\"mins\" \"-10 -10 -2\"\n\"maxs\" \"10 10 12\"\n\"triggerbounds\" \"32 32 24\"\n"
							"\"spin\" \"0\"\n\"respawn\" \"0\"\n\"no_respawn\" \"1\"\n}\n",
							pickup.name, pickup.model, pickup.name, pickup.pool, pickup.label, pickup.name );
	}
	declarations +=
		"entityDef ammo_rockets\n{\n\"spawnclass\" \"idItem\"\n"
		"\"model\" \"" +
		rocketsModel.Path( ) +
		"\"\n\"inv_ammo_rocketlauncher\" \"3\"\n"
		"\"inv_icon\" \"textures/jk2/arsenal_rockets_icon\"\n\"inv_name\" \"#str_981120\"\n"
		"\"mins\" \"-8 -8 0\"\n\"maxs\" \"8 8 16\"\n\"triggerbounds\" \"32 32 24\"\n"
		"\"snd_acquire\" \"e11_player_pickup\"\n\"spin\" \"0\"\n\"respawn\" \"0\"\n\"no_respawn\" \"1\"\n}\n";

	struct sourcePickup_t {
		const char *name;
		const char *parent;
		int			slot;
		int			count;
		bool		ammoOnly;
	};

	// Historical commit1b7f5a605 admitted these ten weapon and four ammunition classes.
	// Source aliases isolate adapted pickup behavior from qualified dropped-item classes.
	const sourcePickup_t aliases[] = { { "weapon_disruptor", "weapon_disruptor_pickup", 3, 50, false },
									   { "weapon_bowcaster", "weapon_bowcaster_pickup", 4, 50, false },
									   { "weapon_repeater", "weapon_repeater_pickup", 5, 50, false },
									   { "weapon_demp2", "item_demp2", 6, 50, false },
									   { "weapon_flechette", "weapon_flechette_pickup", 7, 50, false },
									   { "weapon_rocket", "weapon_rocket_pickup", 8, 50, false },
									   { "weapon_thermal", "weapon_thermal_pickup", 9, 50, false },
									   { "weapon_tripmine", "weapon_tripmine_pickup", 10, 50, false },
									   { "weapon_detpack", "weapon_detpack_pickup", 11, 50, false },
									   { "weapon_baton", "item_baton", 12, 50, false },
									   { "ammo_rockets", "ammo_rockets", 8, 3, true },
									   { "ammo_thermal", "ammo_thermal", 9, 4, true },
									   { "ammo_tripmine", "ammo_tripmine", 10, 3, true },
									   { "ammo_detpack", "ammo_detpack", 11, 3, true } };
	for ( const sourcePickup_t &alias : aliases ) {
		declarations += va( "entityDef source_%s\n{\n\"inherit\" \"%s\"\n"
							"\"spawnclass\" \"jkxArsenalPickup\"\n\"arsenal_slot\" \"%d\"\n"
							"\"arsenal_ammo_only\" \"%d\"\n\"count\" \"%d\"\n"
							"\"spin\" \"0\"\n\"respawn\" \"0\"\n\"no_respawn\" \"1\"\n}\n",
							alias.name, alias.parent, alias.slot, alias.ammoOnly ? 1 : 0, alias.count );
	}
	if ( success && PublishGeneratedFile( output, declarations.c_str( ), declarations.Length( ) ) ) {
		common->Printf( "jkxQ3Convert: exported 14 JK2 source arsenal pickup aliases and native rocket ammunition\n" );
		return;
	}
	for ( int i = owned.Num( ) - 1; i >= 0; --i ) {
		fileSystem->RemoveFileChecked( owned[ i ] );
	}
	common->Warning( "jkxQ3Convert: source arsenal pickup export failed" );
}

static void ExportJK2PlayerFlechette( const char *base ) {
	const idStr defPath		 = "def/player_flechette.def";
	const idStr soundPath	 = "sound/player_flechette.sndshd";
	const idStr materialPath = "materials/jk2/flechette.mtr";
	const idStr effectPath	 = "effects/jk2/flechette_blast.fx";
	if ( fileSystem->ReadFile( "def/player_repeater.def", NULL ) <= 0 ) {
		common->Warning( "jkxQ3Convert: export jk2-player-repeater before the flechette bundle" );
		return;
	}
	const idStr outputPaths[] = { defPath, soundPath, materialPath, effectPath };
	for ( const idStr &path : outputPaths ) {
		if ( fileSystem->ReadFile( path, NULL ) >= 0 || fileSystem->ReadFile( path + ".pending", NULL ) >= 0 ) {
			common->Warning( "jkxQ3Convert: player flechette bundle already exists: %s", path.c_str( ) );
			return;
		}
	}
	assetSet_t assets;
	if ( !OpenSources( base, assets ) ) {
		return;
	}
	idList<idStr> owned;
	bool		  success = ExportTaggedWeaponView( base, JK2_VIEW_FLECHETTE, &owned );
	if ( success ) {
		const int before = owned.Num( );
		ExportSkeletal( base, "models/weapons2/golan_arms/golan_arms_w.glm", "*default", "flechette_world", NULL, NULL,
						"-", 0.0f, false, &owned );
		success =
			owned.Num( ) > before &&
			ExportStaticMd3( base, "models/weapons2/golan_arms/projectilemain.md3", "flechette_pellet", &owned ) &&
			ExportStaticMd3( base, "models/weapons2/golan_arms/projectile.md3", "flechette_grenade", &owned );
	}
	const char *const imageSources[] = { "gfx/effects/whiteglow.jpg", "gfx/hud/w_icon_flechette.tga" };
	idStr			  bindings[ 2 ];
	success						= success && BindWeaponImages( assets, owned, imageSources, bindings );
	const char *const sources[] = { "fire.mp3",		 "alt_fire.mp3",   "ricochet1.wav",
									"ricochet2.wav", "shot_death.mp3", "select.mp3" };
	const char *const cues[]	= { "fire", "alt_fire", "ricochet1", "ricochet2", "explode", "select" };
	idStr			  ricochets;
	idStr			  sounds;
	uint64_t		  outputBudget = 4u * 1024u * 1024u;
	uint64_t		  workBudget   = bspSettings_t( ).maximumReferences;
	for ( int i = 0; success && i < 6; ++i ) {
		const idStr		 name	= "sound/weapons/flechette/" + idStr( sources[ i ] );
		idStr			 sample;
		assetReference_t source;
		success = ResolveIcarusSound( assets, name, source ) &&
				  BindRetailSound( assets, source, sample, owned, 512u * 1024u, &outputBudget, &workBudget );
		if ( success ) {
			if ( i == 2 || i == 3 ) {
				ricochets += sample + "\n";
			} else {
				sounds += va( "flechette_%s\n{\n%s\n}\n", cues[ i ], sample.c_str( ) );
			}
		}
	}
	sounds += "flechette_ricochet\n{\n" + ricochets + "}\n";
	const idStr		  materials		= va( "jkx/flechette/glow\n{\ntranslucent\nnoShadows\ntwoSided\n"
										  "{\nblend add\nmap %s\nclamp\ncolored\n}\n}\n",
										  bindings[ 0 ].c_str( ) ) +
									  WeaponIconStage( "flechette", bindings[ 1 ] );
	const char		  effect[]		= "effect effects/jk2/flechette_blast\n{\nsize 128\n"
									  "spawner \"flash\"\n{\ncount 1,1\nsprite\n{\nduration 0.25,0.25\nblend add\n"
									  "material \"jkx/flechette/glow\"\nstart { size { point 28,28 } fade { point 1 } }\n"
									  "end { size { point 80,80 } fade { point 0 } }\n}\n}\n}\n";
	const idStr textPaths[]	  = { soundPath, materialPath, effectPath };
	const char *const texts[]		= { sounds.c_str( ), materials.c_str( ), effect };
	for ( int i = 0; success && i < 3; ++i ) {
		success = PublishGeneratedFile( textPaths[ i ], texts[ i ], strlen( texts[ i ] ) );
		if ( success ) {
			owned.Append( textPaths[ i ] );
		}
	}

	// The retail SP weapons.dat and g_weapon.cpp define one shared reserve,
	// six primary pellets and a pair of timed secondary grenades.
	const char definition[] =
		"model flechette_world_model\n{\nmesh models/jk2/flechette_world.md5mesh\n}\n"
		"entityDef flechette_view_style\n{\n\"viewoffset\" \"0 0 0\"\n}\n"
		"entityDef player_kyle_flechette\n{\n\"inherit\" \"player_kyle_repeater\"\n"
		"\"def_weapon7\" \"weapon_flechette\"\n}\n"
		"entityDef weapon_flechette\n{\n\"inherit\" \"weapon_repeater\"\n"
		"\"weaponclass\" \"jkxWeaponFlechette\"\n\"flechette\" \"1\"\n"
		"\"model_view\" \"flechette_view_model\"\n\"model_view_strogg\" \"flechette_view_model\"\n"
		"\"model_world\" \"flechette_world_model\"\n"
		"\"def_viewStyle\" \"flechette_view_style\"\n\"def_viewStyle1\" \"flechette_view_style\"\n"
		"\"fireRate\" \"0.55\"\n\"altFireRate\" \"0.4\"\n"
		"\"def_projectile\" \"flechette_pellet\"\n\"def_altprojectile\" \"flechette_grenade\"\n"
		"\"snd_fire\" \"flechette_fire\"\n\"snd_alt_fire\" \"flechette_alt_fire\"\n"
		"\"snd_raise\" \"flechette_select\"\n\"inv_icon\" \"textures/jk2/flechette_icon\"\n"
		"\"inv_name\" \"#str_981119\"\n"
		"\"flashColor\" \"1 0.55 0.2 1\"\n\"primary_flash_color\" \"1 0.55 0.2\"\n"
		"\"alt_flash_color\" \"1 0.55 0.2\"\n}\n"
		"entityDef flechette_pellet\n{\n\"inherit\" \"repeater_primary_projectile\"\n"
		"\"def_bolt\" \"flechette_bolt\"\n\"flechette_pellet\" \"1\"\n"
		"\"model\" \"models/jk2/flechette_pellet.lwo\"\n"
		"\"def_damage\" \"flechette_pellet_damage\"\n"
		"\"velocity\" \"3500 0 0\"\n\"gravity\" \"0\"\n"
		"\"bounce\" \"0.25\"\n\"bounce_count\" \"2\"\n"
		"\"detonate_on_world\" \"0\"\n\"detonate_on_actor\" \"1\"\n"
		"\"snd_ricochet\" \"flechette_ricochet\"\n\"snd_explode\" \"\"\n"
		"\"light_radius\" \"24\"\n\"light_color\" \"1 0.55 0.2\"\n}\n"
		"entityDef flechette_grenade\n{\n\"corpse_impacts\" \"1\"\n\"inherit\" \"projectile_blaster\"\n"
		"\"spawnclass\" \"idProjectile\"\n\"flechette_grenade\" \"1\"\n"
		"\"model\" \"models/jk2/flechette_grenade.lwo\"\n"
		"\"model_tracer\" \"\"\n\"fx_fly\" \"\"\n\"snd_fly\" \"\"\n"
		"\"def_damage\" \"flechette_grenade_damage\"\n\"def_splash_damage\" \"flechette_grenade_damage\"\n"
		"\"velocity\" \"950 0 0\"\n\"gravity\" \"1\"\n\"mass\" \"4\"\n"
		"\"mins\" \"-3 -3 -3\"\n\"maxs\" \"3 3 3\"\n"
		"\"bounce\" \"0.5\"\n\"bounce_count\" \"-1\"\n"
		"\"detonate_on_world\" \"0\"\n\"detonate_on_actor\" \"1\"\n\"detonate_on_fuse\" \"1\"\n"
		"\"fuse\" \"1.5\"\n\"fuse_random\" \"2\"\n"
		"\"snd_ricochet\" \"flechette_ricochet\"\n\"snd_explode\" \"flechette_explode\"\n"
		"\"fx_impact\" \"\"\n\"detonate_fx_only\" \"1\"\n"
		"\"fx_detonate\" \"effects/explosions/surface/medium.fx\"\n}\n"
		"entityDef flechette_pellet_damage\n{\n\"impact_push\" \"300\"\n\"blast_push\" "
		"\"1800\"\n\"damage\" \"15\"\n\"noDifficultyScale\" \"1\"\n}\n"
		"entityDef flechette_grenade_damage\n{\n\"impact_push\" \"300\"\n\"blast_push\" "
		"\"1800\"\n\"damage\" \"20\"\n\"radius\" \"128\"\n"
		"\"noDifficultyScale\" \"1\"\n}\n"
		"entityDef flechette_bolt\n{\n\"layers\" \"1\"\n"
		"\"layer0_sprite\" \"1\"\n\"layer0_extent\" \"0 0 4\"\n\"layer0_color\" \"1 0.55 0.2 0.55\"\n"
		"\"layer0_material\" \"jkx/flechette/glow\"\n}\n";
	if ( success && PublishGeneratedFile( defPath, definition, sizeof( definition ) - 1 ) ) {
		common->Printf( "jkxQ3Convert: exported native JK2 player Golan Arms flechette bundle\n" );
		return;
	}
	for ( int i = owned.Num( ) - 1; i >= 0; --i ) {
		fileSystem->RemoveFileChecked( owned[ i ] );
	}
	common->Warning( "jkxQ3Convert: player flechette export failed" );
}

// OBJ uses a common index for v/vt/vn here. Preserve per-surface groups and
// shader names, without requiring a scene conversion or a retail texture pack.
static bool FlushInspectionText( idFile &file, idStr &text, uint64_t &remaining ) {
	const int bytes = text.Length( );
	if ( uint64_t( bytes ) > remaining || file.Write( text.c_str( ), bytes ) != bytes ) {
		return false;
	}
	remaining -= bytes;
	text.Empty( );
	return true;
}

static bool WriteInspectionMesh( const bspView_t &bsp, int index, const char *stem, idFile &obj, idFile &mtl,
								 const lwoSettings_t &settings, int &vertices, int &faces ) {

	geometrySettings_t geometry = settings.geometry;
	idList<bool>	   declared;
	declared.SetNum( bsp.RecordCount( LUMP_SHADERS ) );
	for ( int i = 0; i < declared.Num( ); ++i ) {
		declared[ i ] = false;
	}
	uint64_t	  remaining = settings.outputLimit;
	idStr		  chunk		= va( "# Raven BSP inspection mesh; OBJ Y up\nmtllib %s.mtl\n", stem );
	const int	  first		= index < 0 ? 0 : index;
	const int	  end		= index < 0 ? bsp.RecordCount( LUMP_MODELS ) : index + 1;
	surfaceMesh_t mesh;
	for ( int section = first; section < end; ++section ) {
		bspModel_t model;
		if ( !bsp.ReadModel( section, model ) ) {
			return false;
		}
		chunk += va( "o bsp_model_%d\n", section );
		for ( int i = model.firstSurface; i < model.firstSurface + model.surfaceCount; ++i ) {
			geometryDiagnostic_t diagnostic;
			if ( !DecodeSurface( bsp, i, geometry, mesh, diagnostic ) ) {
				return false;
			}
			geometry.limits.maximumReferences -= diagnostic.referencesProcessed;
			if ( !mesh.renderable || mesh.indices.Num( ) == 0 ) {
				continue;
			}
			for ( const char *c = mesh.shader.name; *c; ++c ) {
				if ( static_cast<unsigned char>( *c ) < 33 || *c == '#' || *c == '\\' ) {
					return false;
				}
			}
			if ( !declared[ mesh.source.shader ] ) {
				idStr entry = va( "newmtl %s\nKd 0.8 0.8 0.8\n\n", mesh.shader.name );
				if ( !FlushInspectionText( mtl, entry, remaining ) ) {
					return false;
				}
				declared[ mesh.source.shader ] = true;
			}
			chunk += va( "g surface_%d\nusemtl %s\n", i, mesh.shader.name );
			for ( int j = 0; j < mesh.vertices.Num( ); ++j ) {
				const meshVertex_t &v = mesh.vertices[ j ];
				chunk += va( "v %.9g %.9g %.9g\nvt %.9g %.9g\nvn %.9g %.9g %.9g\n", v.xyz[ 0 ], v.xyz[ 2 ], -v.xyz[ 1 ],
							 v.st[ 0 ], 1.0 - double( v.st[ 1 ] ), v.normal[ 0 ], v.normal[ 2 ], -v.normal[ 1 ] );
				if ( chunk.Length( ) >= 65536 && !FlushInspectionText( obj, chunk, remaining ) ) {
					return false;
				}
			}
			for ( int j = 0; j < mesh.indices.Num( ); j += 3 ) {
				const int		   *idx = &mesh.indices[ j ];
				const meshVertex_t &v	= mesh.vertices[ idx[ 0 ] ];
				const float		   *b	= mesh.vertices[ idx[ 1 ] ].xyz;
				const float		   *c	= mesh.vertices[ idx[ 2 ] ].xyz;
				const idVec3		ab( b[ 0 ] - v.xyz[ 0 ], b[ 1 ] - v.xyz[ 1 ], b[ 2 ] - v.xyz[ 2 ] );
				const idVec3		ac( c[ 0 ] - v.xyz[ 0 ], c[ 1 ] - v.xyz[ 1 ], c[ 2 ] - v.xyz[ 2 ] );
				const bool			flip = ab.Cross( ac ) * idVec3( v.normal[ 0 ], v.normal[ 1 ], v.normal[ 2 ] ) < 0;
				const int			p	 = vertices + idx[ 0 ] + 1;
				const int			q	 = vertices + idx[ flip ? 2 : 1 ] + 1;
				const int			r	 = vertices + idx[ flip ? 1 : 2 ] + 1;
				chunk += va( "f %d/%d/%d %d/%d/%d %d/%d/%d\n", p, p, p, q, q, q, r, r, r );
				if ( chunk.Length( ) >= 65536 && !FlushInspectionText( obj, chunk, remaining ) ) {
					return false;
				}
			}
			vertices += mesh.vertices.Num( );
			faces += mesh.indices.Num( ) / 3;
		}
	}
	return faces > 0 && FlushInspectionText( obj, chunk, remaining ) && obj.Sync( ) && mtl.Sync( );
}

#include "Q3MeshInspection.inl"

// Outcast g_bot.c and ai_util.c. Keep chat as authored lines with %s and %a placeholders.
static bool ReadBotText( assetSet_t &assets, const char *path, idList<byte> &bytes, idLexer &lexer ) {
	assetReference_t file;
	if ( !assets.Find( path, file ) || !assets.Read( file, bytes, 131072 ) || !bytes.Num( ) ||
		 memchr( bytes.Ptr( ), 0, bytes.Num( ) ) ) {
		return false;
	}
	bytes.Append( 0 );
	lexer.SetFlags( LEXFL_ONLYSTRINGS | LEXFL_ALLOWPATHNAMES | LEXFL_NOERRORS | LEXFL_NOWARNINGS |
					LEXFL_NOSTRINGCONCAT | LEXFL_NOSTRINGESCAPECHARS );
	return lexer.LoadMemory( reinterpret_cast<const char *>( bytes.Ptr( ) ), bytes.Num( ) - 1, path );
}

static bool BotPersonality( assetSet_t &assets, const char *path, idStr &decl ) {
	idList<byte> bytes;
	idLexer		 lexer;
	if ( !ReadBotText( assets, path, bytes, lexer ) || bytes.Num( ) > 131072 ) {
		return false;
	}
	return ReadBotPersonality( lexer, decl );
}

static bool CompleteBotCuts( const idStr &root ) {
	for ( const limbMeshes_t &cut : humanoidCuts ) {
		if ( fileSystem->ReadFile( root + cut.limbSuffix + ".md5mesh", NULL ) <= 0 ||
			 fileSystem->ReadFile( root + cut.bodySuffix + ".md5mesh", NULL ) <= 0 ) {
			return false;
		}
	}
	return true;
}

// Several profiles share a body but have different equipment and voices.
// Keep the network entity identity separate from the model declaration.
static bool ExportBotBody( const char *base, const idDict &entry, idStr &definitions, idStrList &models,
						   const char *teamSkin = NULL ) {
	idStr model = entry.GetString( "model" );
	model.ToLower( );
	const int	slash = model.Find( '/' );
	const idStr skin  = teamSkin
							? idStr( teamSkin )
							: ( slash < 0 ? idStr( "default" ) : model.Mid( slash + 1, model.Length( ) - slash - 1 ) );
	if ( slash >= 0 ) {
		model.CapLength( slash );
	}
	if ( !idGameDirPolicy::IsPortableSegment( model ) || !idGameDirPolicy::IsPortableSegment( skin ) ) {
		return false;
	}
	const bool	academy = outputNamespace.academy;
	const idStr stem	= idStr( academy ? "mp3bot_" : "mpbot_" ) + model + "_" + skin;
	const idStr folder	= idStr( "models/players/" ) + model + "/";
	const idStr mesh	= outputNamespace.Assets( "models" ) + stem + ".md5mesh";
	const idStr binding = outputNamespace.Assets( "models" ) + stem + ".q3anims";
	const bool	cached	= fileSystem->ReadFile( mesh, NULL ) > 0;
	const idStr root	= outputNamespace.Assets( "models" ) + stem;
	// Older exports skipped separations with only one cap. Restore cached
	// player bodies in place without replacing their animation libraries.
	if ( !cached || !CompleteBotCuts( root ) ) {
		idStrList	owned;
		const idStr glm		 = folder + "model.glm";
		const idStr material = folder + "model_" + skin + ".skin";
		ExportSkeletal( base, glm.c_str( ), "models/players/_humanoid/_humanoid.gla", stem.c_str( ), NULL, NULL,
						material.c_str( ), 0.0f, academy, &owned, NULL, NULL, NULL, 1, false, NULL, true, false,
						cached );
		if ( owned.FindIndex( mesh ) < 0 ) {
			common->Warning( "jkxQ3Convert: could not bind bot %s with %s", glm.c_str( ), material.c_str( ) );
			return false;
		}
	}
	if ( fileSystem->ReadFile( binding, NULL ) <= 0 ) {
		common->Warning( "jkxQ3Convert: missing bot animation binding %s", binding.c_str( ) );
		return false;
	}
	const char				*name	  = entry.GetString( "id" );
	static const char *const colors[] = { "red", "orange", "yellow", "green", "blue", "purple" };
	const int				 color	  = entry.GetInt( "color1", "4" );
	if ( color < 0 || color >= 6 ) {
		return false;
	}
	if ( models.FindIndex( stem ) < 0 ) {
		models.Append( stem );
		definitions += va( "model %s_model\n{\ninherit %s\nmesh %s\n", stem.c_str( ),
						   academy ? "jaden_model" : "kyle_mp_model", mesh.c_str( ) );
		definitions += academy ? playerChannels : playerChannelsJK2MP;
		definitions += "}\n";
	}
	// Team skins share the original player definition and voice profile.
	if ( teamSkin ) {
		return true;
	}
	definitions += va( "entityDef \"player_bot_%s%s\" {\n\"inherit\" \"%s\"\n\"model\" "
					   "\"%s_model\"\n\"saber_color\" \"%s\"\n}\n",
					   academy ? "jk3_" : "", name, academy ? "player_academy_mp" : "player_outcast_mp", stem.c_str( ),
					   colors[ color ] );
	return true;
}

// Outcast CG_LoadClientInfo: resolve the model's voice directory and
// fall back per cue, so one missing pain sample does not replace a voice.
static bool ExportBotVoice( assetSet_t &assets, const idDict &entry, idStr &defs, idStr &shaders, idStrList &samples,
							idStr &duelSounds, idStr &teamSounds ) {
	idStr model = entry.GetString( "model" );
	model.ToLower( );
	const int slash = model.Find( '/' );
	if ( slash >= 0 ) {
		model.CapLength( slash );
	}
	if ( !idGameDirPolicy::IsPortableSegment( model ) ) {
		return false;
	}
	idStr			 directory = idStr( "chars/" ) + model + "/misc";
	idStr			 cfg	   = idStr( "models/players/" ) + model + "/sounds.cfg";
	assetReference_t source;
	idStr			 alternate;
	bool			 female = false;
	if ( outputNamespace.academy && !assets.Find( cfg, source ) ) {
		cfg = idStr( "models/players/" ) + model + "/sounds_default.cfg";
	}
	if ( assets.Find( cfg, source ) ) {
		idLexer		 lexer;
		idList<byte> bytes;
		idToken		 path;
		idToken		 gender;
		if ( !ReadBotText( assets, cfg, bytes, lexer ) || !lexer.ReadToken( &path ) || !lexer.ReadToken( &gender ) ||
			 ( outputNamespace.academy ? !idGameDirPolicy::IsPortableSegment( path )
									   : path.Icmpn( "chars/", 6 ) != 0 ) ||
			 path.Find( ".." ) >= 0 || path.Find( '\\' ) >= 0 || path.Length( ) > 96 ) {
			return false;
		}
		directory = outputNamespace.academy ? idStr( "chars/" ) + path + "/misc" : idStr( path );
		directory.ToLower( );
		if ( outputNamespace.academy ) {
			alternate = path;
			alternate.ToLower( );
		}
		female = gender.Icmp( "f" ) == 0;
	}
	const char *fallback = female ? "chars/mp_generic_female/misc" : "chars/mp_generic_male/misc";

	struct cue_t {
		const char *key;
		const char *sample;
		int			count;
		bool		duel = false;
	};

	static const cue_t cues[] = { { "death", "death", 3 },
								  { "jump", "jump1", 1 },
								  { "pain_small", "pain25", 1 },
								  { "pain_medium", "pain50", 1 },
								  { "pain_large", "pain75", 1 },
								  { "pain_huge", "pain100", 1 },
								  { "falling", "falling1", 1 },
								  { "choke", "choke", 3 },
								  { "gasp", "gasp", 1 },
								  { "land", "land1", 1 },
								  { "taunt", "taunt", 1 },
								  // Academy CG_LoadClientInfo looks up each number separately,
								  // trying the character and then the gender-specific default.
								  { "anger", "anger", 3, true },
								  { "victory", "victory", 3, true },
								  { "taunt", "taunt", 3, true },
								  { "deflect", "deflect", 3, true },
								  { "gloat", "gloat", 3, true } };
	const char *name = entry.GetString( "id" );
	defs += va( "entityDef \"voice_player_bot_%s%s\" {\n", outputNamespace.academy ? "jk3_" : "", name );
	// CG_LoadClientInfo selects team calls from the character before
	// falling back to the gender-specific generic bank. Publish both
	// mode banks here so changing modes never requires a map conversion.
	const int commonCount = int( sizeof( cues ) / sizeof( cues[ 0 ] ) );
	for ( int slot = 0;; ++slot ) {
		const bool	team  = slot >= commonCount;
		const char *token = team && outputNamespace.academy ? TeamSpeakerToken( slot - commonCount ) : NULL;
		if ( team && !token ) {
			break;
		}
		const cue_t cue = team ? cue_t{ token, token, 1 } : cues[ slot ];
		if ( cue.duel && !outputNamespace.academy ) {
			continue;
		}
		idStr waves;
		for ( int i = 1; i <= cue.count; i++ ) {
			idStr leaf = cue.sample;
			if ( cue.count > 1 ) {
				leaf += va( "%d", i );
			}
			const char *paths[] = { directory.c_str( ), team && !alternate.IsEmpty( ) ? alternate.c_str( ) : NULL,
									fallback };
			bool		found	= false;
			for ( const char *path : paths ) {
				if ( !path ) {
					continue;
				}
				const idStr member = idStr( "sound/" ) + path + "/" + leaf;
				if ( !assets.Find( member + ".wav", source ) && !assets.Find( member + ".mp3", source ) ) {
					continue;
				}
				const idStr wave = outputNamespace.Assets( "sound" ) + "mpbot/" + path + "/" + leaf + ".wav";
				if ( samples.FindIndex( wave ) < 0 ) {
					if ( samples.Num( ) >= ( outputNamespace.academy ? 1024 : 512 ) ||
						 ( fileSystem->ReadFile( wave, NULL ) <= 0 &&
						   !ExportResolvedSound( assets, source, wave, 2u * 1024u * 1024u, NULL, NULL ) ) ) {
						return false;
					}
					samples.Append( wave );
				}
				// Explicit speaker requests address a numbered death or choke
				// directly. Keep the existing random group for ordinary events.
				if ( !cue.duel && cue.count > 1 ) {
					const idStr single = va( "%smp/voice/%s/%s", outputNamespace.assets, name, leaf.c_str( ) );
					defs += va( "\"snd_%s\" \"%s\"\n", leaf.c_str( ), single.c_str( ) );
					shaders += "\"" + single + "\"\n{\nminDistance 80\nmaxDistance 1200\nvolumeDb 0\n" + wave + "\n}\n";
				}
				if ( cue.duel || team ) {
					// Keep an absent numbered slot absent. EV_TAUNT retries
					// a different family before using the plain taunt.
					idStr &bank = team ? teamSounds : duelSounds;
					bank += va( "\"%smp/voice/%s/%s\"\n{\nminDistance 80\nmaxDistance 1200\nvolumeDb 0\n%s\n}\n",
								outputNamespace.assets, name, leaf.c_str( ), wave.c_str( ) );
				} else {
					waves += wave + "\n";
				}
				found = true;
				break;
			}
			if ( !found && team ) {
				common->Warning( "jkxQ3Convert: missing team voice %s/%s", name, leaf.c_str( ) );
				return false;
			}
			if ( !found && !cue.duel ) {
				common->Printf( "jkxQ3Convert: absent player cue %s/%s\n", name, leaf.c_str( ) );
			}
		}
		if ( !waves.IsEmpty( ) ) {
			const idStr shader = va( "%smp/voice/%s/%s", outputNamespace.assets, name, cue.key );
			defs += va( "\"snd_%s\" \"%s\"\n", cue.key, shader.c_str( ) );
			shaders += idStr( "\"" ) + shader + "\"\n{\nminDistance 80\nmaxDistance 1200\nvolumeDb 0\n" + waves + "}\n";
		}
	}
	defs += "}\n";
	return true;
}

// The Academy player menu scans skins with matching icons. Players may
// choose families and alternate skins which have no bot personality.
static bool ExportPlayerAppearances( const char *base, assetSet_t &assets, idStrList &models, idStrList &samples,
									 idStrList &owned, idStr &duelSounds, idStr &teamSounds ) {
	idList<assetReference_t> files;
	if ( !assets.List( "models/players", ".skin", files, bspSettings_t( ), true ) ) {
		return false;
	}
	idStr	  mappings = "entityDef jk3mp_appearances {\n";
	idStr	  bodies;
	idStr	  voices;
	idStr	  shaders;
	idStrList speakers;
	for ( int i = 0; i < files.Num( ); ++i ) {
		idStr path = files[ i ].name;
		path.ToLower( );
		path.StripLeadingOnce( "models/players/" );
		const int slash = path.Find( '/' );
		if ( slash <= 0 ) {
			continue;
		}
		const idStr model = path.Left( slash );
		idStr		part  = path.c_str( ) + slash + 1;
		part.StripFileExtension( );
		const idStr		 folder = "models/players/" + model + "/";
		assetReference_t ref;
		const bool		 modular = !model.Icmpn( "jedi_", 5 ) && assets.Find( folder + "playerchoice.txt", ref );
		if ( modular ) {
			if ( part != "model_default" ) {
				continue;
			}
			part = "parts";
		} else if ( !part.StripLeadingOnce( "model_" ) || !assets.Find( folder + "icon_" + part + ".jpg", ref ) ) {
			continue;
		}
		if ( !idGameDirPolicy::IsPortableSegment( model ) || !idGameDirPolicy::IsPortableSegment( part ) ) {
			return false;
		}
		const idStr stem = "mp3bot_" + model + "_" + part;
		if ( models.FindIndex( stem ) >= 0 ) {
			continue;
		}
		idDict entry;
		entry.Set( "model", model );
		entry.Set( "id", "human_" + model );
		if ( !modular && !ExportBotBody( base, entry, bodies, models, part.c_str( ) ) ) {
			return false;
		}
		const idStr declaration = ( modular ? model : stem ) + "_model";
		mappings += va( "\"%s/%s\" \"%s\"\n", model.c_str( ), part.c_str( ), declaration.c_str( ) );
		if ( speakers.FindIndex( model ) < 0 ) {
			if ( !ExportBotVoice( assets, entry, voices, shaders, samples, duelSounds, teamSounds ) ) {
				return false;
			}
			speakers.Append( model );
		}
	}
	mappings += "}\n";
	// CG_NewClientInfo overrides menu choices with class skins. They need
	// neither a portrait nor a modular playerchoice.txt combination.
	idList<siegeClass_t> classes;
	if ( !ReadSiegeDefinitions( assets, classes, NULL ) ) {
		return false;
	}
	idStr siege = "entityDef jk3mp_siege_appearances {\n";
	idStr classBodies;
	for ( int i = 0; i < classes.Num( ); ++i ) {
		const idStr &model = classes[ i ].forcedModel;
		const idStr &part  = classes[ i ].forcedSkin;
		if ( model.IsEmpty( ) || part.IsEmpty( ) ) {
			continue;
		}
		const idStr		 stem = "mp3bot_" + model + "_" + part;
		assetReference_t skin;
		if ( models.FindIndex( stem ) >= 0 ||
			 !assets.Find( "models/players/" + model + "/model_" + part + ".skin", skin ) ) {
			// A missing skin (reborn/forceuser) retains the normal family fallback.
			continue;
		}
		idDict entry;
		entry.Set( "model", model );
		if ( !ExportBotBody( base, entry, classBodies, models, part.c_str( ) ) ) {
			return false;
		}
		siege += va( "\"%s/%s\" \"%s_model\"\n", model.c_str( ), part.c_str( ), stem.c_str( ) );
	}
	siege += "}\n";
	return PublishArenaDecl( "sound/jk3mp_players.sndshd", shaders, owned ) &&
		   PublishArenaDecl( "def/jk3mp_players.def", mappings + bodies + voices + siege + classBodies, owned );
}

static bool ExportArenaHudArt( assetSet_t &assets, idStrList &owned, idStr &materials, const idStr &source, bool additive ) {
	idStr path;
	if ( !ExportHudImage( assets, owned, source, path ) ) {
		return false;
	}
	idStr leaf;
	source.ExtractFileName( leaf );
	leaf.StripFileExtension( );
	materials += outputNamespace.assets;
	materials += "/classic/" + leaf + "\n{\nnoShadows\n{\n";
	materials += additive ? "blend add\n" : "blend blend\n";
	materials += "clamp\nmap " + path + "\ncolored\n}\n}\n";
	return true;
}

static bool ExportArenaPickupSounds( assetSet_t &assets, const idStr &prefix, idStrList &owned ) {
	// Both bg_itemlist tables use the same seven pickup cues. Only Academy
	// uses the empty shield converter sound for the portable E-Web.
	static const char *const cues[] = { "player/pickupshield", "player/pickuphealth",	   "player/pickupenergy",
										"player/boon",		   "player/enlightenment",	   "player/ysalimari",
										"weapons/w_pkup",	   "interface/shieldcon_empty" };
	idStr					 shaders;
	for ( const char *cue : cues ) {
		if ( !outputNamespace.academy && !idStr::Icmp( cue, "interface/shieldcon_empty" ) ) {
			continue;
		}
		const idStr		 member = idStr( "sound/" ) + cue;
		const idStr		 wave	= outputNamespace.Assets( "sound" ) + "mpitem/" + cue + ".wav";
		assetReference_t source;
		if ( ( !assets.Find( member + ".wav", source ) && !assets.Find( member + ".mp3", source ) ) ||
			 ( fileSystem->ReadFile( wave, NULL ) <= 0 &&
			   !ExportResolvedSound( assets, source, wave, 2u * 1024u * 1024u, NULL, NULL ) ) ) {
			common->Warning( "jkxQ3Convert: missing pickup sample %s", member.c_str( ) );
			return false;
		}
		shaders += "\"" + prefix + "/pickup/" + cue + "\"\n{\n" + wave + "\n}\n";
	}
	return PublishArenaDecl( "sound/" + prefix + "_pickups.sndshd", shaders, owned );
}

static bool ExportEnlightenment( assetSet_t &assets, idStrList &owned ) {
	idStr materials;
	return ExportArenaHudArt( assets, owned, materials, "gfx/misc/mp_light_enlight_disable.jpg", false ) &&
		   ExportArenaHudArt( assets, owned, materials, "gfx/misc/mp_dark_enlight_disable.jpg", false ) &&
		   PublishArenaDecl( outputNamespace.Assets( "materials" ) + "enlightenment.mtr", materials, owned );
}

static bool ExportDisconnectIcon( assetSet_t &assets, idStrList &owned ) {
	idStr materials;
	return ExportArenaHudArt( assets, owned, materials, "gfx/2d/net.jpg", false ) &&
		   PublishArenaDecl( outputNamespace.Assets( "materials" ) + "disconnect.mtr", materials, owned );
}

static bool ExportForceArt( assetSet_t &assets, idStrList &owned, idStr &materials, const idStr &leaf, bool selector ) {
	const idStr source = selector ? "gfx/mp/" + leaf + ".tga" : "gfx/menus/" + leaf + ".jpg";
	return ExportArenaHudArt( assets, owned, materials, source, !selector );
}

static bool ExportForceStars( assetSet_t &assets, idStrList &owned ) {
	idStr materials;
	if ( !outputNamespace.academy ) {
		// Academy already publishes these with its campaign HUD. The
		// original Outcast campaign uses a different set of seven images.
		static const char *const icons[] = { "lt_heal",		 "speed",		  "push",	  "pull",		"lt_telepathy",
											 "dk_grip",		 "dk_l1",		  "dk_rage",  "lt_protect", "lt_absorb",
											 "lt_healother", "dk_forceother", "dk_drain", "sight" };
		for ( const char *icon : icons ) {
			if ( !ExportForceArt( assets, owned, materials, idStr( "f_icon_" ) + icon, true ) ) {
				return false;
			}
		}
	}
	for ( int i = 0; i <= 8; ++i ) {
		// UI_InitForceShaders uses the same star for both free states.
		for ( int filled = i == 0 ? 1 : 0; filled <= 1; ++filled ) {
			const idStr leaf = va( "force%s%d", filled ? "star" : "circle", i );
			if ( !ExportForceArt( assets, owned, materials, leaf, false ) ) {
				return false;
			}
		}
	}
	return PublishArenaDecl( outputNamespace.Assets( "materials" ) + "force_stars.mtr", materials, owned ) &&
		   ExportForceLabels( assets, outputNamespace.academy, owned );
}

static bool BuildForceTemplates( assetSet_t &assets, const idStr &prefix, idStr &decl ) {
	decl = idStr( "entityDef " ) + prefix + "_forcecfg {\n";
	for ( const char *side : { "light", "dark" } ) {
		idList<assetReference_t> files;
		if ( !assets.List( idStr( "forcecfg/" ) + side, ".fcf", files ) ) {
			return false;
		}
		for ( int i = 0; i < files.Num( ); ++i ) {
			idStr name;
			idStr( files[ i ].name ).ExtractFileBase( name );
			idList<byte> bytes;
			if ( !jkx::ForceTemplateName( name ) || !assets.Read( files[ i ], bytes, 8191 ) ||
				 !jkx::ValidForceTemplate( reinterpret_cast<const char *>( bytes.Ptr( ) ), bytes.Num( ) ) ) {
				common->Warning( "jkxQ3Convert: invalid Force preset %s", files[ i ].name );
				continue;
			}
			bytes.SetNum( 23 );
			bytes[ 22 ] = 0;
			decl += va( "\t\"%s/%s\" \"%s\"\n", side, name.c_str( ), reinterpret_cast<const char *>( bytes.Ptr( ) ) );
		}
	}
	decl += "}\n";
	return true;
}

static bool ExportForceTemplates( assetSet_t &assets, const idStr &prefix, idStrList &owned ) {
	idStr decl;
	return BuildForceTemplates( assets, prefix, decl ) &&
		   PublishArenaDecl( idStr( "def/" ) + prefix + "_forcecfg.def", decl, owned );
}

// A cached mesh from a previous roster does not prove that the selected
// source archives contain the model or any of its three requested skins.
static bool CheckBotBodySources( const assetSet_t &assets, const char *name ) {
	idStr	  model = name;
	const int slash = model.Find( '/' );
	idStr	  skin	= "default";
	if ( slash >= 0 ) {
		skin = model.Mid( slash + 1, model.Length( ) - slash - 1 );
		model.CapLength( slash );
	}
	if ( !idGameDirPolicy::IsPortableSegment( model ) || !idGameDirPolicy::IsPortableSegment( skin ) ) {
		return false;
	}
	const idStr		 root = idStr( "models/players/" ) + model + "/model";
	assetReference_t file;
	return assets.Find( root + ".glm", file ) && assets.Find( root + "_" + skin + ".skin", file ) &&
		   assets.Find( root + "_red.skin", file ) && assets.Find( root + "_blue.skin", file );
}

static bool LoadBotRosterFile( assetSet_t &assets, const char *path, idList<idDict> &profiles, idDict &ids ) {
	idList<byte> bytes;
	idLexer		 lexer;
	if ( !ReadBotText( assets, path, bytes, lexer ) || bytes.Num( ) > botRosterBytes ||
		 !ReadBotRoster( lexer, outputNamespace.academy, profiles, ids ) ) {
		common->Warning( "jkxQ3Convert: missing, invalid or conflicting bot roster %s", path );
		return false;
	}
	return true;
}

// The native importer resolves G_LoadBots' startup-only g_botsFile against
// the ordered source PK3s. The override replaces only the primary list.
static bool ExportBotRoster( const char *base, const char *primary ) {
	assetSet_t				 assets;
	idList<idDict>			 profiles;
	idDict					 ids;
	idList<assetReference_t> extras;
	if ( !OpenSources( base, assets ) || !LoadBotRosterFile( assets, primary, profiles, ids ) ||
		 !assets.List( "scripts", ".bot", extras ) ) {
		return false;
	}
	for ( int i = 0; i < extras.Num( ); ++i ) {
		const char *path = extras[ i ].name;
		if ( idStr::Icmp( primary, path ) && !LoadBotRosterFile( assets, path, profiles, ids ) ) {
			return false;
		}
	}
	const bool	academy = outputNamespace.academy;
	const idStr prefix	= idStr( outputNamespace.assets ) + "mp";
	idStr		roster	= idStr( "entityDef " ) + prefix + "_roster {\n";
	idStrList	models;
	idStr	  definitions;
	idStr		teamBodies;
	idStr	  bodies;
	idStr	  voices;
	idStr	  shaders;
	idStrList samples;
	idStr		duelSounds;
	idStr		teamSounds;
	for ( int i = 0; i < profiles.Num( ); ++i ) {
		const idDict &entry = profiles[ i ];
		const idStr name = entry.GetString( "name" );
		const idStr	  id	= entry.GetString( "id" );
		if ( !CheckBotBodySources( assets, entry.GetString( "model" ) ) ) {
			common->Warning( "jkxQ3Convert: missing bot model or skin for %s", name.c_str( ) );
			return false;
		}
		idStr path = entry.GetString( "personality" );
		path.StripLeading( '/' );
		if ( path.Icmpn( "botfiles/", 9 ) || !path.CheckExtension( ".jkb" ) ) {
			common->Warning( "jkxQ3Convert: invalid bot personality path %s", path.c_str( ) );
			return false;
		}
		roster += va( "\"bot%d\" \"%s\"\n", i, name.c_str( ) );
		definitions += va( "entityDef \"%s_bot_%s\" {\n", prefix.c_str( ), id.c_str( ) );
		if ( academy ) {
			static const char *const keys[] = {
				"saber1", "saber2", "sex", "forcepowers", "char_color_red", "char_color_green", "char_color_blue" };
			for ( const char *key : keys ) {
				if ( entry.FindKey( key ) && !BotField( definitions, key, entry.GetString( key ) ) ) {
					return false;
				}
			}
		}
		if ( !BotField( definitions, "bot_name", name ) ||
			 ( entry.FindKey( "funname" ) && !BotField( definitions, "funname", entry.GetString( "funname" ) ) ) ||
			 !BotField( definitions, "bot_model", entry.GetString( "model" ) ) ||
			 !BotField( definitions, "gender", entry.GetString( "gender" ) ) ||
			 !BotField( definitions, "personality", entry.GetString( "personality" ) ) ||
			 !BotField( definitions, "color1", entry.GetString( "color1" ) ) ||
			 !BotField( definitions, "color2", entry.GetString( "color2" ) ) ||
			 !BotPersonality( assets, path, definitions ) ) {
			common->Warning( "jkxQ3Convert: invalid bot personality %s", path.c_str( ) );
			return false;
		}
		definitions += "}\n";
	}
	// Validate the full personality list before writing any body or voice media.
	for ( int i = 0; i < profiles.Num( ); ++i ) {
		const idDict &entry = profiles[ i ];
		if ( !ExportBotBody( base, entry, bodies, models ) ||
			 !ExportBotVoice( assets, entry, voices, shaders, samples, duelSounds, teamSounds ) ||
			 !ExportBotBody( base, entry, teamBodies, models, "red" ) ||
			 !ExportBotBody( base, entry, teamBodies, models, "blue" ) ) {
			common->Warning( "jkxQ3Convert: missing bot media for %s", entry.GetString( "name" ) );
			return false;
		}
	}
	roster += va( "\"count\" \"%d\"\n}\n", profiles.Num( ) );
	roster += definitions;
	idStrList owned;
	if ( !profiles.Num( ) || !ExportForceTemplates( assets, prefix, owned ) || !ExportForceStars( assets, owned ) ||
		 !ExportEnlightenment( assets, owned ) || !ExportDisconnectIcon( assets, owned ) ||
		 !ExportArenaPickupSounds( assets, prefix, owned ) ||
		 ( academy && !ExportPlayerAppearances( base, assets, models, samples, owned, duelSounds, teamSounds ) ) ||
		 ( !teamSounds.IsEmpty( ) && !PublishArenaDecl( "sound/" + prefix + "_team.sndshd", teamSounds, owned ) ) ||
		 ( !duelSounds.IsEmpty( ) && !PublishArenaDecl( "sound/" + prefix + "_duel.sndshd", duelSounds, owned ) ) ||
		 !PublishArenaDecl( idStr( "sound/" ) + prefix + "_voices.sndshd", shaders, owned ) ||
		 !PublishArenaDecl( idStr( "def/" ) + prefix + "_voices.def", voices, owned ) ||
		 !PublishArenaDecl( idStr( "def/" ) + prefix + "_models.def", bodies, owned ) ||
		 !PublishArenaDecl( idStr( "def/" ) + prefix + "_team_models.def", teamBodies, owned ) ||
		 !PublishArenaDecl( idStr( "def/" ) + prefix + "_roster.def", roster, owned ) ) {
		return false;
	}
	common->Printf( "jkxQ3Convert: exported %d %s bot personalities\n", profiles.Num( ),
					academy ? "Academy" : "Outcast" );
	return true;
}

static const char *const jk2Duelists[] = { "luke",			"tavion",		   "desann",	   "reborn",
										   "rebornacrobat", "rebornforceuser", "rebornfencer", "rebornboss",
										   "shadowtrooper", "shadowtrooper2" };

#include "Q3ArenaText.inl"

#include "Q3RosterCommands.inl"
#include "Q3WalkIKCommands.inl"
#include "Q3EquipmentCommands.inl"
#include "Q3WorldCommands.inl"
#include "Q3PresentationCommands.inl"
#include "Q3ActorCommands.inl"
#include "Q3MediaCommands.inl"
#include "Q3BspCommands.inl"
#include "Q3MapList.inl"
#include "Q3JobGraphTest.inl"
#include "Q3MapRules.inl"
#include "Q3Handler.inl"
#include "Q3JobFingerprint.inl"
#include "Q3OwnerCache.inl"
#include "Q3Plan.inl"
#include "Q3Cache.inl"
#include "Q3PackWriter.inl"
#include "Q3Publish.inl"
#include "Q3BrushRules.inl"
#include "Q3PitVariant.inl"
#include "Q3Products.inl"
#include "Q3ProductIndex.inl"
#include "Q3SceneStore.inl"
#include "Q3ScenePack.inl"
#include "Q3Survey.inl"

#ifdef JKX_SETUP
bool InstallTitle( const char *title, const char *base, const char *destination ) {
	if ( !cvarSystem->GetCVarBool( "jkx_worker" ) || !cvarSystem->GetCVarBool( "r_hiddenWindow" ) ||
		 ( idStr::Cmp( title, "jk2" ) && idStr::Cmp( title, "jk3" ) ) || !destination || !*destination ) {
		return false;
	}
	conversionContext_t			 context;
	const conversionScope_t		 scope( context );
	const outputNamespaceScope_t names( title );
	context.output.academy	 = !idStr::Cmp( title, "jk3" );
	context.productDirectory = destination;
	return base ? ExportScenePack( title, NULL, base, true, true ) : ExportMedia( title, NULL, true );
}
#endif

// A handler returns true once it recognizes the command, even when the
// requested export fails. Never retry a failed operation as a BSP export.
static void ConvertWithNamespace( const idCmdArgs &args ) {
	if ( DispatchRosterCommand( args ) || DispatchWalkIKCommand( args ) || DispatchEquipmentCommand( args ) ||
		 DispatchWorldCommand( args ) || DispatchPresentationCommand( args ) || DispatchActorCommand( args ) ||
		 DispatchMediaCommand( args ) ) {
		return;
	}
	ConvertBspCommand( args );
}

static void DispatchConversion( const idCmdArgs &args ) {
	if ( DispatchDerivedScene( args ) ) {
		return;
	}
	if ( args.Argc( ) >= 3 && !idStr::Cmp( args.Argv( 1 ), "check-map-rules" ) ) {
		for ( int i = 2; i < args.Argc( ); ++i ) {
			mapRules_t rules;
			if ( !ReadMapRules( args.Argv( i ), rules ) || !rules.entries.Num( ) ) {
				common->Warning( "jkxQ3Convert: invalid or empty rules for %s", args.Argv( i ) );
				return;
			}
			common->Printf( "jkxQ3Convert: checked %s %d rules %s\n", args.Argv( i ), rules.entries.Num( ),
							rules.digest.c_str( ) );
		}
		return;
	}
	if ( args.Argc( ) == 2 && !idStr::Cmp( args.Argv( 1 ), "test-map-rules" ) ) {
		common->Printf( "jkxQ3Convert: map rules %s\n",
						TestMapRules( ) && TestBrushRules( ) && TestPitVariant( ) ? "passed" : "failed" );
		return;
	}
	if ( args.Argc( ) == 3 && !idStr::Cmp( args.Argv( 1 ), "test-pit-variant" ) ) {
		idFileLocal	 input( fileSystem->OpenExplicitFileRead( args.Argv( 2 ) ) );
		idList<char> bytes;
		idStr		 variant;
		if ( static_cast<idFile *>( input ) && input->Length( ) > 0 && input->Length( ) <= 64 * 1024 * 1024 ) {
			bytes.SetNum( input->Length( ) );
			if ( input->Read( bytes.Ptr( ), bytes.Num( ) ) == bytes.Num( ) &&
				 BuildPitVariant( bytes.Ptr( ), bytes.Num( ), variant ) && TestPitVariant( ) ) {
				char hash[ 65 ];
				HashSourceBytes( reinterpret_cast<const byte *>( variant.c_str( ) ), variant.Length( ), hash );
				common->Printf( "jkxQ3Convert: Pit2 variant %d %s\n", variant.Length( ), hash );
				return;
			}
		}
		common->Warning( "jkxQ3Convert: Pit2 recipe validation failed" );
		return;
	}
	if ( args.Argc( ) == 2 && !idStr::Cmp( args.Argv( 1 ), "test-pack" ) ) {
		idStr dir = fileSystem->RelativePathToOSPath( "pack-fixtures/jkx-publish.lock", "fs_savepath" );
		fileSystem->CreateOSPath( dir );
		dir.StripFilename( );
		const bool writer  = TestPackWriter( );
		const bool journal = TestPublication( dir );
		const bool store   = TestSceneStore( dir + "/test-scene.spool" );
		common->Printf( "jkxQ3Convert: pack fixtures %s (writer %d, journal %d, scene %d)\n",
						writer && journal && store ? "passed" : "failed", writer, journal, store );
		return;
	}
	if ( args.Argc( ) == 2 && !idStr::Cmp( args.Argv( 1 ), "test-cache" ) ) {
		common->Printf( "jkxQ3Convert: cache fixtures %s\n",
						TestHandlers( ) && TestFingerprints( ) && TestOwnerCache( ) ? "passed" : "failed" );
		return;
	}
	if ( args.Argc( ) == 2 && !idStr::Cmp( args.Argv( 1 ), "test-plan" ) ) {
		common->Printf( "jkxQ3Convert: planning fixtures %s\n",
						TestMapList( ) && TestJobGraph( ) ? "passed" : "failed" );
		return;
	}
	if ( args.Argc( ) >= 2 && idStr::Icmp( args.Argv( 1 ), "emission-mask" ) == 0 ) {
		if ( args.Argc( ) != 5 && args.Argc( ) != 7 ) {
			common->Printf( "jkxQ3Convert emission-mask <retail-base> <source-material> <textures/output.tga> "
							"[<finite-ramp.tga> \"uS uT uOffset vS vT vOffset\"]\n" );
			return;
		}
		float uv[ 2 ][ 3 ] = { };
		if ( args.Argc( ) == 7 ) {
			idLexer lexer;
			lexer.SetFlags( LEXFL_NOFATALERRORS );
			lexer.LoadMemory( args.Argv( 6 ), int( strlen( args.Argv( 6 ) ) ), "emission projection UV" );
			for ( int axis = 0; axis < 2; ++axis ) {
				for ( int term = 0; term < 3; ++term ) {
					uv[ axis ][ term ] = lexer.ParseFloat( );
				}
			}
			idToken extra;
			if ( lexer.HadError( ) || lexer.ReadToken( &extra ) ) {
				common->Warning( "jkxQ3Convert: expected exactly six projection UV coefficients" );
				return;
			}
		}
		if ( !ExportEmissionMask( args.Argv( 2 ), args.Argv( 3 ), args.Argv( 4 ),
								  args.Argc( ) == 7 ? args.Argv( 5 ) : NULL, uv ) ) {
			common->Warning( "jkxQ3Convert: emission mask export failed; no completed output published" );
		}
		return;
	}
	if ( idStr::Cmp( args.Argv( 1 ), "--title" ) == 0 ) {
		const char *title = args.Argv( 2 );
		if ( args.Argc( ) < 4 || ( idStr::Cmp( title, "jk2" ) != 0 && idStr::Cmp( title, "jk3" ) != 0 ) ) {
			common->Warning( "jkxQ3Convert: expected --title jk2 or jk3 before the command" );
			return;
		}
		const outputNamespaceScope_t scope( title );
		outputNamespace.academy		 = idStr::Cmp( title, "jk3" ) == 0;
		conversionContext_t &context = ConversionContext( );
		int					 first	 = 3;
		while ( first < args.Argc( ) && !idStr::Cmp( args.Argv( first ), "--mod" ) ) {
			if ( first + 2 >= args.Argc( ) ) {
				common->Warning( "jkxQ3Convert: expected --mod <archive.pk3> before the command" );
				return;
			}
			context.mods.Append( args.Argv( first + 1 ) );
			first += 2;
		}
		if ( !idStr::Cmp( args.Argv( first ), "remove" ) ) {
			if ( args.Argc( ) != first + 1 || context.mods.Num( ) || !ExportMedia( title, NULL, true ) ) {
				common->Warning( "jkxQ3Convert: remove failed for %s", title );
			}
			return;
		}
#ifdef JKX_SETUP
		const bool install = !idStr::Cmp( args.Argv( first ), "pack-install" );
		if ( install || !idStr::Cmp( args.Argv( first ), "pack-campaign" ) ) {
			if ( args.Argc( ) != first + 2 || context.mods.Num( ) ||
				 !ExportScenePack( title, NULL, args.Argv( first + 1 ), true, install ) ) {
				common->Warning( "jkxQ3Convert: %s failed for %s", args.Argv( first ), title );
			}
			return;
		}
#endif
		const bool recipe = !idStr::Cmp( args.Argv( first ), "pack-recipe" );
		if ( recipe || !idStr::Cmp( args.Argv( first ), "pack-scene" ) ) {
			if ( args.Argc( ) != first + 3 || ( recipe && context.mods.Num( ) ) ||
				 !ExportScenePack( title, args.Argv( first + 1 ), args.Argv( first + 2 ), recipe ) ) {
				common->Warning( "jkxQ3Convert: %s failed for %s", args.Argv( first ), args.Argv( first + 1 ) );
			}
			return;
		}
		const bool packed = !idStr::Cmp( args.Argv( first ), "pack" );
		if ( packed || !idStr::Cmp( args.Argv( first ), "loose" ) ) {
			if ( args.Argc( ) != first + 2 || !ExportMedia( title, args.Argv( first + 1 ), packed ) ) {
				common->Warning( "jkxQ3Convert: %s failed for %s", args.Argv( first ), title );
			}
			return;
		}
		const bool reuse = !idStr::Cmp( args.Argv( first ), "reuse" );
		if ( reuse || !idStr::Cmp( args.Argv( first ), "cache" ) ) {
			if ( args.Argc( ) != first + ( reuse ? 1 : 2 ) || ( reuse && context.mods.Num( ) ) ||
				 !ExportCache( title, reuse ? NULL : args.Argv( first + 1 ) ) ) {
				common->Warning( "jkxQ3Convert: invalid cache for %s", title );
			}
			return;
		}
		if ( !idStr::Cmp( args.Argv( first ), "plan" ) ) {
			if ( !ExportPlan( args, title, first ) ) {
				common->Warning( "jkxQ3Convert: no plan published for %s", title );
			}
			return;
		}
		if ( idStr::Cmp( args.Argv( first ), "inventory" ) == 0 ) {
			if ( args.Argc( ) != first + 2 || !ExportInventory( title, args.Argv( first + 1 ) ) ) {
				common->Warning( "jkxQ3Convert: inventory failed for %s", title );
			}
			return;
		}
		idCmdArgs rest;
		rest.AppendArg( args.Argv( 0 ) );
		for ( int i = first; i < args.Argc( ); ++i ) {
			if ( idStr::Cmp( args.Argv( i ), "--title" ) == 0 ||
				 ( idStr::Cmp( title, "jk3" ) == 0 && idStr::Cmpn( args.Argv( i ), "jk2-", 4 ) == 0 ) ) {
				common->Warning( "jkxQ3Convert: conflicting source title or campaign options" );
				return;
			}
			rest.AppendArg( args.Argv( i ) );
		}
		if ( !idStr::Cmp( rest.Argv( 1 ), "survey" ) ) {
			if ( !SurveyScene( rest, title ) ) {
				common->Warning( "jkxQ3Convert: survey export failed for %s", rest.Argv( 4 ) );
			}
			return;
		}
		DispatchConversion( rest );
		return;
	}
	if ( args.Argc( ) < 2 || idStr::Cmp( args.Argv( 1 ), "--namespace" ) != 0 ) {
		ConvertWithNamespace( args );
		return;
	}

	const char *name = args.Argv( 2 );
	if ( args.Argc( ) < 4 ||
		 ( idStr::Cmp( name, "jk2" ) != 0 && idStr::Cmp( name, "jk3" ) != 0 && idStr::Cmp( name, "jkx" ) != 0 ) ) {
		common->Warning( "jkxQ3Convert: expected --namespace jk2, jk3 or jkx before the command" );
		return;
	}
	const char *command = args.Argv( 3 );
	const bool	scene	= idStr::Cmp( command, "scene" ) == 0 || idStr::Cmp( command, "scene-captions" ) == 0 ||
						  idStr::Cmp( command, "scene-script" ) == 0 || idStr::Cmp( command, "scene-cast" ) == 0;
	if ( !scene && idStr::Cmp( command, "weapon-view" ) != 0 && idStr::Cmp( command, "icarus-translate" ) != 0 &&
		 idStr::Cmp( command, "waypoints" ) != 0 && idStr::Cmp( command, "arena-items" ) != 0 &&
		 idStr::Cmp( command, "sight-grid" ) != 0 && idStr::Cmp( command, "model" ) != 0 &&
		 idStr::Cmp( command, "collision" ) != 0 && idStr::Cmp( command, "material" ) != 0 &&
		 idStr::Cmp( command, "md3-model" ) != 0 && idStr::Cmp( command, "roq" ) != 0 &&
		 idStr::Cmp( command, "sound" ) != 0 && idStr::Cmp( command, "extract" ) != 0 &&
		 idStr::Cmp( command, "skeletal-mesh" ) != 0 && idStr::Cmp( command, "skeletal-skin" ) != 0 &&
		 idStr::Cmp( command, "skeletal-clip" ) != 0 && idStr::Cmp( command, "skeletal-anim" ) != 0 &&
		 idStr::Cmp( command, "surface-refresh" ) != 0 && idStr::Cmp( command, "light-refresh" ) != 0 &&
		 idStr::Cmp( command, "fixture-refresh" ) != 0 ) {
		common->Warning( "jkxQ3Convert: --namespace is not supported for '%s'", command );
		return;
	}
	for ( int i = 4; i < args.Argc( ); ++i ) {
		if ( idStr::Cmp( name, "jk2" ) != 0 && idStr::Cmpn( args.Argv( i ), "jk2-", 4 ) == 0 ) {
			common->Warning( "jkxQ3Convert: JK2 campaign options require the jk2 namespace" );
			return;
		}
	}

	idCmdArgs commandArgs;
	commandArgs.AppendArg( args.Argv( 0 ) );
	const outputNamespaceScope_t scope( name );
	int							 end = args.Argc( );
	if ( end >= 6 && !idStr::Cmp( args.Argv( end - 2 ), "--light-stem" ) ) {
		const char *stem = args.Argv( end - 1 );
		if ( ( idStr::Cmp( command, "fixture-refresh" ) && idStr::Cmp( command, "surface-refresh" ) ) ||
			 !idGameDirPolicy::IsPortableSegment( stem ) || strchr( stem, '.' ) || strlen( stem ) > 100 ) {
			common->Warning( "jkxQ3Convert: invalid light binding stem or refresh command" );
			return;
		}
		outputNamespace.lightStem = stem;
		end -= 2;
	}
	for ( int i = 3; i < end; ++i ) {
		commandArgs.AppendArg( args.Argv( i ) );
	}
	ConvertWithNamespace( commandArgs );
}

void Convert_f( const idCmdArgs &args ) {
	conversionContext_t		context;
	const conversionScope_t scope( context );
	DispatchConversion( args );
}

} // namespace q3converter
