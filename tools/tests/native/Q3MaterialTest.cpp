// Copyright (C) 2026 JKX
#include "src/tools/q3converter/Q3Assets.h"
#include "src/tools/q3converter/Q3Material.h"
#include "src/tools/q3converter/Q3ShaderLibrary.h"
#include "src/idlib/CryptoHash.h"

using namespace q3converter;

static int failures = 0;

static void Check( bool condition, const char *message ) {
	if ( !condition ) {
		fprintf( stderr, "Q3MaterialTest: %s\n", message );
		++failures;
	}
}

class materialFile_t : public idFile {
public:
	idList<unsigned char> bytes;
	int					  quota = 1024 * 1024;

	int Write( const void *source, int count ) override {
		const int available = quota - bytes.Num( );
		const int copied	= count < available ? count : available;
		if ( copied <= 0 ) {
			return 0;
		}
		const int offset = bytes.Num( );
		bytes.SetNum( offset + copied );
		memcpy( bytes.Ptr( ) + offset, source, copied );
		return copied;
	}
};

static bool Cancel( void * ) {
	return true;
}

static void FlareMaterialFixture( ) {
	static const char text[] =
		"textures/test/flare\n{\nsurfaceparm nomarks\nsurfaceparm nonsolid\nsurfaceparm nonopaque\n"
		"surfaceparm trans\nq3map_nolightmap\n{\nmap textures/test/flare_blue\n"
		"blendFunc GL_ONE GL_ONE_MINUS_SRC_COLOR\nrgbGen wave sin 0.5 1 0.2 0.5\nalphaGen portal 50\n}\n}\n";
	const char			*images[] = { "textures/test/flare_blue.tga" };
	shaderView_t		 source;
	materialPlan_t		 plan;
	materialSettings_t	 settings;
	materialDiagnostic_t diagnostic;
	materialFile_t		 file;
	Check( source.Open( reinterpret_cast<const unsigned char *>( text ), sizeof( text ) - 1 ) &&
			   !PlanMaterial( source, 0, settings, plan, diagnostic ),
		   "ordinary materials must reject unbound portal alpha" );
	settings.surfaceFlare	   = true;
	settings.entityShaderClock = true;
	Check( PlanMaterial( source, 0, settings, plan, diagnostic ) && plan.translucent && plan.stages.Num( ) == 1 &&
			   plan.stages[ 0 ].portalFadeDistance == 50 && plan.stages[ 0 ].rgbWave.kind == materialWave_t::SIN &&
			   WriteMaterial( source, plan, "textures/test/flare", images, 1, file, settings, diagnostic ),
		   "animated flare lost its pulse or portal radius" );
	file.bytes.Append( 0 );
	Check( !strstr( reinterpret_cast<const char *>( file.bytes.Ptr( ) ), "parm11" ),
		   "flare radius stopped the shader clock" );
}

static void PortalMaterialFixture( ) {
	static const char text[] =
		"textures/test/window\n{\nportal\nq3map_nolightmap\n"
		"{\nmap gfx/colors/black\nblendFunc GL_ONE GL_ONE_MINUS_SRC_ALPHA\nalphaGen portal 512\n}\n"
		"{\nmap textures/test/overlay\nblendFunc add\n}\n}\n";
	const char			*images[] = { "textures/test/overlay.tga" };
	shaderView_t		 source;
	materialPlan_t		 plan;
	materialSettings_t	 settings;
	materialDiagnostic_t diagnostic;
	Check( source.Open( reinterpret_cast<const unsigned char *>( text ), sizeof( text ) - 1 ) &&
			   PlanMaterial( source, 0, settings, plan, diagnostic ) && plan.sourcePortal &&
			   plan.portalFadeDistance == 512 && plan.stages.Num( ) == 1,
		   "portal planning lost its fade range or overlay" );
	for ( int remote = 0; remote < 2; ++remote ) {
		settings.remotePortal	  = remote != 0;
		settings.boundWorldMirror = false;
		materialFile_t file;
		Check( !WriteMaterial( source, plan, "textures/test/window", images, 1, file, settings, diagnostic ) &&
				   file.bytes.Num( ) == 0,
			   "unbound portal was published" );
		settings.boundWorldMirror = true;
		Check( WriteMaterial( source, plan, "textures/test/window", images, 1, file, settings, diagnostic ),
			   "bound portal export failed" );
		const uint64_t size = file.bytes.Num( );
		Check( size && diagnostic.bytesWritten == size, "portal byte count lost a declaration" );
		if ( !size ) {
			continue;
		}
		file.bytes.Append( 0 );
		const char *result = reinterpret_cast<const char *>( file.bytes.Ptr( ) );
		const char *primary	 = strstr( result, "textures/test/window\n{\n" );
		const char *fallback = strstr( result, "textures/test/window_mirror\n{\n" );
		const char *view	 = strstr( result, "remoteRenderMap 512 512\nscreen\n" );
		const char *mirror	 = strstr( result, "mirrorRenderMap 512 512\n" );
		const char *image	 = "\nmap \"textures/test/overlay.tga\"";
		const char *overlay	 = strstr( result, image );
		const char *second	 = overlay ? strstr( overlay + 1, image ) : NULL;
		if ( !remote ) {
			Check( primary && mirror && overlay && primary < mirror && mirror < overlay && !fallback && !second &&
					   !strstr( result, "remoteRenderMap" ) && !strstr( mirror + 1, "mirrorRenderMap" ),
				   "ordinary mirror did not remain a single native reflection with its overlay" );
			continue;
		}
		Check( primary && view && overlay && fallback && mirror && second && primary < view && view < overlay &&
				   overlay < fallback && fallback < mirror && mirror < second && !strstr( second + 1, image ) &&
				   !strstr( view + 1, "remoteRenderMap" ) && !strstr( mirror + 1, "mirrorRenderMap" ),
			   "remote portal and coincident mirror must each draw their view before the same overlay" );
		materialFile_t exact;
		settings.outputLimit = size;
		Check( WriteMaterial( source, plan, "textures/test/window", images, 1, exact, settings, diagnostic ) &&
				   diagnostic.bytesWritten == size && exact.bytes.Num( ) == file.bytes.Num( ) - 1 &&
				   !memcmp( exact.bytes.Ptr( ), result, size ),
			   "combined portal declarations did not fit their exact output budget" );
		materialFile_t limited;
		settings.outputLimit = size - 1;
		Check( !WriteMaterial( source, plan, "textures/test/window", images, 1, limited, settings, diagnostic ) &&
				   diagnostic.error == MATERIAL_OUTPUT_LIMIT && diagnostic.bytesWritten <= settings.outputLimit &&
				   uint64_t( limited.bytes.Num( ) ) <= settings.outputLimit,
			   "mirror fallback escaped the shared portal output budget" );
	}
}

static void AcademyWaterFixture( ) {
	const char *const names[]  = { "textures/common/Water_Yavin2", "textures/h_evil/lakewater", "textures/h_evil/wfall",
								   "textures/test/unrelated" };
	const char		 *images[] = { "textures/test/water.tga", "textures/test/foam.tga" };
	for ( int i = 0; i < 4; ++i ) {
		char				 text[ 512 ];
		const int			 length = idStr::snPrintf( text, sizeof( text ),
													   "%s {\nsurfaceparm water\nsurfaceparm trans\ncull twosided\n"
													   "{ map water.tga\nblendFunc blend\ntcMod scroll 0.25 -0.5\n}\n"
													   "{ map foam.tga\nblendFunc blend\ntcMod scroll 0 -0.125\n}\n}\n",
													   names[ i ] );
		shaderView_t		 source;
		materialPlan_t		 plan;
		materialSettings_t	 settings;
		materialDiagnostic_t diagnostic;
		Check( source.Open( reinterpret_cast<const unsigned char *>( text ), length ) &&
				   PlanMaterial( source, 0, settings, plan, diagnostic ),
			   "water planning failed" );
		for ( int academy = 0; academy <= 1; ++academy ) {
			settings.academyWater = academy != 0;
			materialFile_t file;
			Check( WriteMaterial( source, plan, "textures/test/water", images, 2, file, settings, diagnostic ),
				   "water export failed" );
			file.bytes.Append( 0 );
			const char *output	 = reinterpret_cast<const char *>( file.bytes.Ptr( ) );
			const bool	enhanced = academy && i < 3;
			Check( ( strstr( output, "glsl/Water.glsl" ) != NULL ) == enhanced &&
					   ( strstr( output, "needCurrentRender\nsort medium\n" ) != NULL ) == enhanced &&
					   ( strstr( output, "reflectionRenderMap" ) != NULL ) == ( enhanced && i == 0 ) &&
					   strstr( output, images[ 0 ] ) && strstr( output, images[ 1 ] ),
				   "incorrect water stages" );
			if ( enhanced ) {
				Check( strstr( output, "shaderParm POTCorrection currentRenderTextureScale" ),
					   "incorrect water capture bounds" );
				Check( strstr( output, "TextureTranslateScale time * 0.25, time * -0.5" ) &&
						   strstr( output, "TextureTranslateScale2 time * 0, time * -0.125" ),
					   "lost water flow" );
			}
		}
	}
}

static void ViewWeaponShadowFixture( ) {
	shaderView_t		 source;
	materialSettings_t	 settings;
	materialPlan_t		 plan;
	materialDiagnostic_t diagnostic;
	const char			*images[] = { "textures/test/weapon.tga" };
	Check( PlanImplicitMaterial( "weapon.tga", settings, plan, diagnostic ), "weapon fixture planning failed" );
	materialFile_t world;
	Check( WriteMaterial( source, plan, "textures/test/world", images, 1, world, settings, diagnostic ),
		   "world receiver fixture failed" );
	world.bytes.Append( 0 );
	Check( strstr( reinterpret_cast<const char *>( world.bytes.Ptr( ) ), "noSelfShadow" ) == NULL,
		   "ordinary material acquired weapon shadow suppression" );
	settings.noSelfShadow = true;
	materialFile_t view;
	Check( WriteMaterial( source, plan, "textures/test/view", images, 1, view, settings, diagnostic ),
		   "view weapon receiver fixture failed" );
	view.bytes.Append( 0 );
	const char *text = reinterpret_cast<const char *>( view.bytes.Ptr( ) );
	Check( strstr( text, "noSelfShadow\n" ) != NULL && strstr( text, "noShadows\n" ) == NULL,
		   "weapon material suppressed world shadows instead of local receiver shadows" );
}

static void KejimDomeFixture( ) {
	const char			 authored[] = "textures/impdetention/512_512lights {\n"
									  "{ map light_fx.jpg\ntcMod rotate 5\ntcMod scroll 0.1 0.3\n}\n"
									  "{ map panel.tga\nblendFunc GL_ONE GL_SRC_ALPHA\n}\n"
									  "{ map $lightmap\nblendFunc GL_DST_COLOR GL_SRC_COLOR\n}\n}\n";
	const char			*images[]	= { "textures/test/panel.tga", "textures/test/panel.tga" };
	shaderView_t		 source;
	materialPlan_t		 plan;
	materialSettings_t	 settings;
	materialDiagnostic_t diagnostic;
	materialFile_t		 output;
	const bool written = source.Open( reinterpret_cast<const unsigned char *>( authored ), sizeof( authored ) ) &&
						 PlanMaterial( source, 0, settings, plan, diagnostic ) &&
						 WriteMaterial( source, plan, "textures/test/dome", images, 2, output, settings, diagnostic );
	Check( written, "Kejim dome material did not export" );
	output.bytes.Append( 0 );
	const char *text = reinterpret_cast<const char *>( output.bytes.Ptr( ) );
	Check( plan.stages.Num( ) == 2 && strcmp( plan.stages[ 0 ].image, "panel.tga" ) == 0 &&
			   strcmp( plan.stages[ 1 ].image, "panel.tga" ) == 0 && strstr( text, "blend diffusemap" ) != NULL &&
			   strstr( text, "blend gl_src_alpha, gl_one" ) != NULL && strstr( text, "rgb " ) != NULL &&
			   strstr( text, "rotate" ) == NULL && strstr( text, "scroll" ) == NULL &&
			   strstr( text, "blend specularmap" ) == NULL,
		   "Kejim dome emission must animate only the stationary lamp mask" );
}

static void MaskedOverlayFixture( ) {
	const char			 authored[] = "textures/test/panel {\n"
									  "{ map backing\nblendFunc GL_ONE GL_ZERO\n}\n"
									  "{ map energy\nblendFunc add\ntcMod scroll 5 0.1\n}\n"
									  "{ map face\nalphaFunc GE128\nblendFunc GL_SRC_ALPHA GL_ONE_MINUS_SRC_ALPHA\n}\n"
									  "{ map glow\nblendFunc add\n}\n}\n"
									  "textures/test/grate {\n{ map bars\nalphaFunc GE128\n}\n"
									  "{ map glow\nalphaFunc GE128\nblendFunc add\n}\n}\n";
	const char			*images[]	= { "textures/test/base.jpg", "textures/test/energy.jpg", "textures/test/face.tga",
										"textures/test/glow.jpg" };
	shaderView_t		 source;
	materialPlan_t		 plan;
	materialSettings_t	 settings;
	materialDiagnostic_t diagnostic;
	materialFile_t		 panel, grate;
	Check( source.Open( reinterpret_cast<const byte *>( authored ), sizeof( authored ) - 1 ) &&
			   PlanMaterial( source, 0, settings, plan, diagnostic ) &&
			   WriteMaterial( source, plan, "textures/test/panel", images, 4, panel, settings, diagnostic ),
		   "masked overlay panel failed to export" );
	panel.bytes.Append( 0 );
	const char *text = reinterpret_cast<const char *>( panel.bytes.Ptr( ) );
	const char *mask = strstr( text, "blend blend\nalphaTest 0.5\nmap \"textures/test/face.tga\"" );
	Check( plan.ForceOpaque( ) && mask &&
			   strstr( mask, "blend add\nmap \"textures/test/glow.jpg\"\n}\nforceOpaque\n}\n" ),
		   "the panel overlay must keep its alpha test without perforating the backing" );
	Check( PlanMaterial( source, 1, settings, plan, diagnostic ) &&
			   WriteMaterial( source, plan, "textures/test/grate", images + 2, 2, grate, settings, diagnostic ),
		   "masked grate failed to export" );
	grate.bytes.Append( 0 );
	text = reinterpret_cast<const char *>( grate.bytes.Ptr( ) );
	Check( !plan.ForceOpaque( ) && strstr( text, "alphaTest 0.5" ) && !strstr( text, "forceOpaque" ),
		   "a cutout backing must retain its openings" );
}

static void ArenaReflectionFixture( ) {
	const unsigned char authored[] =
		"textures/test/siding {\n{ map sky tcGen environment }\n{ map $lightmap blendFunc GL_DST_COLOR GL_SRC_COLOR }\n"
		"{ map siding blendFunc filter }\n}\n"
		"textures/test/floor {\nsurfaceparm forcefield\n{ map $lightmap }\n{ map plate blendFunc filter }\n"
		"{ map chrome blendFunc GL_DST_COLOR GL_SRC_COLOR tcGen environment tcMod scale 3 3 }\n}\n"
		"textures/test/glass {\nsurfaceparm nonopaque\nsurfaceparm forcefield\nsurfaceparm trans\nq3map_nolightmap\n"
		"{ map chrome blendFunc add tcGen environment }\n{ map pane blendFunc blend }\n}\n"
		"textures/test/solidglass {\nsurfaceparm forcefield\nq3map_nolightmap\n"
		"{ map chrome rgbGen const ( 1 1 1 ) tcGen environment }\n}\n";
	const char			*images[] = { "textures/test/base.tga", "textures/test/cube" };
	shaderView_t		 source;
	materialPlan_t		 plan;
	materialSettings_t	 settings;
	materialDiagnostic_t diagnostic;
	materialFile_t		 siding, glass, opaque;
	Check( source.Open( authored, sizeof( authored ) ) && PlanMaterial( source, 0, settings, plan, diagnostic ) &&
			   plan.nativeReflectionStage == 0 && plan.reflectionDoubleModulate && !plan.translucent &&
			   WriteMaterial( source, plan, "textures/test/siding", images, 2, siding, settings, diagnostic ),
		   "reflection-backed siding failed to export" );
	siding.bytes.Append( 0 );
	const char *light = strstr( reinterpret_cast<const char *>( siding.bytes.Ptr( ) ), "blend diffusemap\nmap _white" );
	const char *cube  = light ? strstr( light, "blend gl_dst_color, gl_src_color\ntexgen reflect" ) : NULL;
	Check( cube && strstr( cube, "blend filter\nmap \"textures/test/base.tga\"" ),
		   "siding must filter the doubled product of light and reflection" );
	Check( PlanMaterial( source, 1, settings, plan, diagnostic ) && plan.nativeReflectionStage == 1 &&
			   plan.reflectionDoubleModulate && plan.reflectionScale[ 0 ] == 3 && plan.reflectionScale[ 1 ] == 3 &&
			   !plan.reflectionScroll[ 0 ] && !plan.reflectionScroll[ 1 ],
		   "scaled reflection lost its repeated coordinates" );
	Check( PlanMaterial( source, 2, settings, plan, diagnostic ) && plan.translucent && plan.noShadows &&
			   WriteMaterial( source, plan, "textures/test/glass", images, 2, glass, settings, diagnostic ),
		   "reflective security glass failed to export" );
	glass.bytes.Append( 0 );
	cube = strstr( reinterpret_cast<const char *>( glass.bytes.Ptr( ) ), "blend add\ntexgen reflect" );
	Check( cube && strstr( cube, "blend blend\nmap \"textures/test/base.tga\"" ),
		   "security glass must add its reflection before blending the pane" );
	Check( PlanMaterial( source, 3, settings, plan, diagnostic ) && !plan.translucent &&
			   WriteMaterial( source, plan, "textures/test/solidglass", images + 1, 1, opaque, settings, diagnostic ),
		   "opaque glass reflection failed to export" );
	opaque.bytes.Append( 0 );
	Check( strstr( reinterpret_cast<const char *>( opaque.bytes.Ptr( ) ), "blend gl_one, gl_zero\ntexgen reflect" ),
		   "opaque glass must replace the background" );
}

static void AcademyOverlayFixtures( ) {
	const unsigned char authored[] =
		"textures/test/display {\nq3map_nolightmap\n{ map panel blendFunc blend depthWrite }\n"
		"{ map light blendFunc add depthWrite glow rgbGen identity }\n"
		"{ map pulse blendFunc add depthWrite glow rgbGen wave sin 0 0.5 0 1 }\n}\n"
		"textures/test/cat {\nq3map_nolightmap\ncull twosided\n"
		"{ map floor blendFunc GL_ONE GL_ONE_MINUS_SRC_ALPHA depthWrite rgbGen vertex tcMod scale 2 2 }\n}\n"
		"textures/test/secret {\nsurfaceparm forcesight\npolygonOffset\n"
		"{ clampmap spark blendFunc add glow rgbGen wave inversesawtooth 0 1.1 0 0.7 tcMod stretch sin 1.05 0 0 0.1 }\n"
		"{ map light blendFunc add glow rgbGen identity }\n{ map symbol blendFunc blend }\n}\n"
		"textures/test/chrome {\npolygonOffset\nq3map_nolightmap\n{ map env blendFunc add tcGen environment }\n}\n"
		"models/test/glass {\nq3map_nolightmap\ncull twosided\n"
		"{ map models/test/pane blendFunc blend rgbGen lightingDiffuse }\n"
		"{ map models/test/chrome blendFunc blend detail alphaGen const 0.05 tcGen environment tcMod scale 1.5 1.5 "
		"}\n}\n"
		"textures/test/wall {\n{ map $lightmap }\n{ map wall blendFunc filter }\n"
		"{ map chrome blendFunc GL_DST_COLOR GL_ONE tcGen environment }\n"
		"{ map spec blendFunc GL_SRC_ALPHA GL_ONE alphaGen lightingSpecular }\n}\n"
		"models/test/frame {\nq3map_nolightmap\n{ map back tcMod scroll 0.3 0 }\n"
		"{ map layer blendFunc GL_ONE_MINUS_SRC_ALPHA GL_ONE_MINUS_SRC_ALPHA tcMod scroll 0.1 0 }\n"
		"{ map frame blendFunc GL_ONE_MINUS_SRC_ALPHA GL_SRC_ALPHA rgbGen lightingDiffuse }\n}\n"
		"models/test/crystal {\nq3map_nolightmap\n{ map env tcGen environment }\n"
		"{ map models/test/crystal blendFunc blend rgbGen lightingDiffuse }\n}\n"
		"models/test/mech {\nq3map_nolightmap\n{ map glow blendFunc GL_ONE GL_SRC_COLOR depthWrite tcMod scroll 0.1 "
		"0.3 }\n"
		"{ map frame blendFunc GL_ONE GL_ONE_MINUS_SRC_ALPHA rgbGen lightingDiffuse }\n}\n"
		"models/test/control {\nq3map_nolightmap\n{ map glow blendFunc GL_ONE GL_SRC_COLOR rgbGen wave sin 1 -0.5 1 "
		"0.24 tcMod stretch sin 2.5 0.5 0 0.32 tcMod rotate 20 }\n"
		"{ map pulse blendFunc add rgbGen wave sin 1 0.5 1 0.24 tcMod rotate -10 }\n"
		"{ map frame blendFunc blend rgbGen lightingDiffuse }\n}\n"
		"textures/test/halfwall {\nq3map_nolightmap\n{ map glow blendFunc GL_ONE GL_SRC_COLOR depthWrite tcMod scroll "
		"0 2 }\n"
		"{ map pulse blendFunc GL_DST_COLOR GL_ONE tcMod scroll 0 0.5 }\n"
		"{ map frame blendFunc blend rgbGen lightingDiffuse }\n}\n"
		"textures/test/floor2 {\nq3map_nolightmap\n{ map floor rgbGen vertex }\n"
		"{ map env blendFunc GL_ONE GL_ONE_MINUS_SRC_COLOR tcGen environment }\n"
		"{ map detail blendFunc blend rgbGen vertex }\n{ map panel blendFunc add glow }\n}\n"
		"textures/test/tank {\nq3map_nolightmap\n{ map flow tcMod scroll 0 8 }\n"
		"{ map textures/test/tank blendFunc blend rgbGen lightingDiffuse }\n}\n"
		"textures/test/holo {\nq3map_nolightmap\n{ map base blendFunc filter depthWrite }\n"
		"{ map text blendFunc add depthWrite }\n{ clampmap glow blendFunc add depthWrite glow tcMod rotate -10 }\n}\n"
		"textures/test/prairie {\nq3map_nolightmap\nq3map_onlyvertexlighting\n{ map terrain rgbGen vertex }\n"
		"{ map grass\nsurfaceSprites flattened 48 24 45 400\nalphaFunc GE192 depthWrite rgbGen exactVertex }\n}\n"
		"models/test/motor {\nq3map_nolightmap\n{ map tile rgbGen lightingDiffuse tcMod scale 10 10 }\n"
		"{ map skin blendFunc filter detail rgbGen lightingDiffuse }\n}\n"
		"textures/test/slime {\nsurfaceparm nonsolid\nsurfaceparm nonopaque\nsurfaceparm slime\nsurfaceparm water\n"
		"surfaceparm trans\nq3map_nolightmap\nq3map_onlyvertexlighting\nsort decal\ncull twosided\n"
		"{ map base blendFunc filter rgbGen vertex tcMod turb 2 0.05 0 0.1 }\n"
		"{ map film blendFunc GL_ONE GL_SRC_ALPHA rgbGen const ( 0.42 0.42 0.42 ) alphaGen const 0.7 "
		"tcMod turb 0.5 0.03 0 0.3 tcMod scroll 0 -0.25 }\n{ map stars blendFunc add tcMod scroll 0 -1 }\n}\n"
		"textures/test/cat_model {\nq3map_nolightmap\ncull twosided\n"
		"{ map floor blendFunc GL_ONE GL_ONE_MINUS_SRC_ALPHA depthWrite rgbGen lightingDiffuse }\n}\n";
	const char			*images[] = { "textures/test/base.tga", "textures/test/light.tga", "textures/test/pulse.tga" };
	shaderView_t		 source;
	materialPlan_t		 plan;
	materialSettings_t	 settings;
	materialDiagnostic_t diagnostic;
	materialFile_t		 display, floor, secret;
	Check( source.Open( authored, sizeof( authored ) ) && PlanMaterial( source, 0, settings, plan, diagnostic ) &&
			   !plan.translucent &&
			   WriteMaterial( source, plan, "textures/test/display", images, 3, display, settings, diagnostic ),
		   "depth-writing animated display rejected" );
	display.bytes.Append( 0 );
	Check( plan.ForceOpaque( ) && strstr( reinterpret_cast<const char *>( display.bytes.Ptr( ) ), "forceOpaque\n" ),
		   "depth-writing display lost coverage" );
	Check( PlanMaterial( source, 1, settings, plan, diagnostic ) && !plan.translucent &&
			   WriteMaterial( source, plan, "textures/test/cat", images, 1, floor, settings, diagnostic ),
		   "depth-writing premultiplied floor rejected" );
	floor.bytes.Append( 0 );
	Check( strstr( reinterpret_cast<const char *>( floor.bytes.Ptr( ) ), "blend gl_one, gl_one_minus_src_alpha" ),
		   "premultiplied floor lost source blend factors" );
	Check( PlanMaterial( source, 2, settings, plan, diagnostic ) && plan.sourceForceSight &&
			   WriteMaterial( source, plan, "textures/test/secret", images, 3, secret, settings, diagnostic ),
		   "Sight-only decal rejected" );
	secret.bytes.Append( 0 );
	const char *gate = reinterpret_cast<const char *>( secret.bytes.Ptr( ) );
	for ( int i = 0; i < 3; ++i ) {
		gate = strstr( gate, "if ( global6 > 0 )" );
		Check( gate != NULL, "Sight-only decal leaked an ungated stage" );
		if ( !gate ) {
			break;
		}
		++gate;
	}
	Check( PlanMaterial( source, 3, settings, plan, diagnostic ) && plan.nativeReflectionStage == 0 &&
			   plan.translucent && plan.sourcePolygonOffset,
		   "reflection decal rejected" );
	Check( PlanMaterial( source, 4, settings, plan, diagnostic ) && plan.nativeReflectionStage == 1 &&
			   plan.translucent && plan.reflectionScale[ 0 ] == 1.5f && plan.reflectionScale[ 1 ] == 1.5f,
		   "model glass lost its scaled reflection" );
	Check( PlanMaterial( source, 5, settings, plan, diagnostic ) && plan.reflectionModulatesDestination &&
			   plan.stages.Num( ) == 2 && plan.stages[ 0 ].diffuse && plan.stages[ 1 ].sourceAlphaSpecular,
		   "reflective wall lost its lightingSpecular detail" );
	Check( PlanMaterial( source, 6, settings, plan, diagnostic ) && plan.stages.Num( ) == 3 &&
			   !plan.stages[ 0 ].diffuse && plan.stages[ 2 ].sourceFactor == FACTOR_ONE_MINUS_SRC_ALPHA &&
			   plan.stages[ 2 ].destinationFactor == FACTOR_SRC_ALPHA,
		   "scrolling frame lost its inverted alpha overlay" );
	Check( PlanMaterial( source, 7, settings, plan, diagnostic ) && plan.nativeReflectionStage == 0 &&
			   !plan.translucent && plan.stages[ 0 ].blend == MATERIAL_ALPHA,
		   "crystal lost its reflection backing" );
	for ( int i = 8; i <= 10; ++i ) {
		Check( PlanMaterial( source, i, settings, plan, diagnostic ) && plan.ForceOpaque( ) == ( i != 9 ) &&
				   plan.stages[ 0 ].destinationFactor == FACTOR_SRC_COLOR,
			   "equipment screen lost its depth or blend" );
	}
	Check( PlanMaterial( source, 11, settings, plan, diagnostic ) && plan.reflectionScreen &&
			   plan.nativeReflectionStage == 1 && plan.stages.Num( ) == 3,
		   "floor lost its screen reflection" );
	Check( PlanMaterial( source, 12, settings, plan, diagnostic ) && !plan.stages[ 0 ].diffuse && !plan.translucent,
		   "tank overlay lost its scrolling opaque base" );
	Check( PlanMaterial( source, 13, settings, plan, diagnostic ) && plan.ForceOpaque( ) && plan.stages.Num( ) == 3,
		   "filtered screen lost its depth or text layer" );
	Check( PlanMaterial( source, 14, settings, plan, diagnostic ) && plan.excludedSurfaceSpriteStages == 1 &&
			   plan.stages[ 0 ].sourceVertexLighting,
		   "sprite exact vertex color contaminated the receiver" );
	Check( PlanMaterial( source, 15, settings, plan, diagnostic ) && plan.stages.Num( ) == 2 &&
			   plan.stages[ 0 ].diffuse && plan.stages[ 0 ].modifiers[ 0 ].values[ 0 ] == 10 &&
			   !plan.stages[ 1 ].diffuse && plan.stages[ 1 ].blend == MATERIAL_FILTER,
		   "tiled equipment lost its multiplicative detail skin" );
	materialFile_t slime;
	Check( PlanMaterial( source, 16, settings, plan, diagnostic ) && plan.sourceDecalSort &&
			   WriteMaterial( source, plan, "textures/test/slime", images, 3, slime, settings, diagnostic ),
		   "decal-sorted water rejected" );
	slime.bytes.Append( 0 );
	Check( strstr( reinterpret_cast<const char *>( slime.bytes.Ptr( ) ), "sort decal\n" ),
		   "water lost its decal sort" );
	materialFile_t catwalk;
	Check( PlanMaterial( source, 17, settings, plan, diagnostic ) && plan.ForceOpaque( ) &&
			   plan.stages[ 0 ].sourceLightingDiffuse && !plan.stages[ 0 ].vertexColor &&
			   WriteMaterial( source, plan, "textures/test/cat_model", images, 1, catwalk, settings, diagnostic ),
		   "depth-writing model catwalk rejected" );
	catwalk.bytes.Append( 0 );
	const char *panel = reinterpret_cast<const char *>( catwalk.bytes.Ptr( ) );
	Check( strstr( panel, "blend gl_one, gl_one_minus_src_alpha\n" ) && strstr( panel, "forceOpaque\n" ) &&
			   !strstr( panel, "alphaTest" ),
		   "premultiplied model catwalk became a cutout" );
}

static void MaskedModelFixtures( ) {
	const unsigned char authored[] =
		"models/test/generator {\n{ map models/test/generator rgbGen lightingDiffuse }\n"
		"{ map pulse blendFunc add rgbGen wave sin 0 0.3 0 3 tcMod scale 1 3 tcMod scroll 0.3 1 }\n"
		"{ map arc blendFunc add rgbGen wave noise 0 0.5 0 6 }\n"
		"{ map models/test/generator blendFunc GL_ONE GL_SRC_ALPHA rgbGen identity }\n"
		"{ map spec blendFunc GL_SRC_ALPHA GL_ONE detail alphaGen lightingSpecular }\n}\n"
		"models/test/pod {\nq3map_nolightmap\nq3map_onlyvertexlighting\n"
		"{ map shield blendFunc GL_ONE GL_ZERO rgbGen identity tcMod stretch sin 1.65 -1 0 3 }\n"
		"{ map models/test/pod blendFunc GL_ONE GL_ONE_MINUS_SRC_ALPHA rgbGen lightingDiffuse }\n}\n"
		"models/test/beam {\n{ map pulse tcMod scroll 0.5 0.8 tcMod scale 1 0.2 }\n"
		"{ map models/test/beam blendFunc GL_ONE GL_SRC_ALPHA rgbGen lightingDiffuse }\n"
		"{ map spec blendFunc GL_SRC_ALPHA GL_ONE detail alphaGen lightingSpecular }\n}\n"
		"models/test/fin {\nq3map_nolightmap\nq3map_onlyvertexlighting\n"
		"{ map ring blendFunc GL_ONE GL_ZERO rgbGen identity tcMod scroll 0 -2 tcMod rotate -25 }\n"
		"{ map ring blendFunc add rgbGen identity tcMod scroll 0 2 tcMod rotate 25 }\n"
		"{ map models/test/fin blendFunc blend depthWrite rgbGen lightingDiffuse }\n"
		"{ map glow blendFunc add glow rgbGen wave square 0 1 0 0.25 }\n}\n";
	const char			*images[] = { "textures/test/body.tga", "textures/test/pulse.tga", "textures/test/arc.tga",
									  "textures/test/body.tga", "textures/test/spec.tga" };
	shaderView_t		 source;
	materialPlan_t		 plan;
	materialSettings_t	 settings;
	materialDiagnostic_t diagnostic;
	materialFile_t		 generator, pod;
	Check( source.Open( authored, sizeof( authored ) ) && PlanMaterial( source, 0, settings, plan, diagnostic ) &&
			   plan.stages.Num( ) == 5 && !plan.nativeSpecular &&
			   WriteMaterial( source, plan, "models/test/generator", images, 5, generator, settings, diagnostic ),
		   "masked generator lighting detail rejected" );
	generator.bytes.Append( 0 );
	const char *mask = strstr( reinterpret_cast<const char *>( generator.bytes.Ptr( ) ), "blend gl_one, gl_src_alpha" );
	Check( mask && strstr( mask, "blend specularmap\nmap \"textures/test/spec.tga\"" ),
		   "generator detail no longer follows its alpha mask" );
	Check( PlanMaterial( source, 1, settings, plan, diagnostic ) && !plan.translucent && !plan.stages[ 0 ].diffuse &&
			   WriteMaterial( source, plan, "models/test/pod", images, 2, pod, settings, diagnostic ),
		   "premultiplied pod overlay rejected" );
	pod.bytes.Append( 0 );
	Check( strstr( reinterpret_cast<const char *>( pod.bytes.Ptr( ) ), "blend gl_one, gl_one_minus_src_alpha" ),
		   "pod overlay lost its source blend" );
	materialFile_t beam, fin;
	Check( PlanMaterial( source, 2, settings, plan, diagnostic ) && plan.stages.Num( ) == 3 &&
			   !plan.stages[ 0 ].diffuse && !plan.nativeSpecular && !plan.translucent &&
			   WriteMaterial( source, plan, "models/test/beam", images, 3, beam, settings, diagnostic ),
		   "beam overlay rejected" );
	beam.bytes.Append( 0 );
	mask = strstr( reinterpret_cast<const char *>( beam.bytes.Ptr( ) ), "blend gl_one, gl_src_alpha" );
	Check( mask && strstr( mask, "blend specularmap\nmap \"textures/test/arc.tga\"" ),
		   "beam lost its additive alpha mask or independent specular" );
	Check( PlanMaterial( source, 3, settings, plan, diagnostic ) && plan.stages.Num( ) == 4 && !plan.translucent &&
			   !plan.stages[ 0 ].diffuse && plan.stages[ 2 ].depthWrite && plan.stages[ 3 ].glow &&
			   WriteMaterial( source, plan, "models/test/fin", images, 4, fin, settings, diagnostic ),
		   "depth-writing fin and glow rejected" );
	fin.bytes.Append( 0 );
	mask = strstr( reinterpret_cast<const char *>( fin.bytes.Ptr( ) ), "blend blend" );
	Check( mask && strstr( mask, "blend add" ), "fin glow no longer follows the skin" );
}

static void AdditiveModelFixture( ) {
	const unsigned char	 authored[] = "models/test/lamp {\nq3map_nolightmap\nq3map_onlyvertexlighting\n"
									  "{ map lamp blendFunc GL_ONE GL_ONE rgbGen lightingDiffuse }\n"
									  "{ map halo blendFunc add tcMod rotate 5 tcMod scroll 0.5 0 }\n"
									  "{ map glow blendFunc add tcMod scale 3 3 tcMod scroll 0 0.25 }\n}\n";
	const char			*images[]	= { "textures/test/lamp.jpg", "textures/test/halo.jpg", "textures/test/glow.jpg" };
	assetSet_t			 assets;
	shaderView_t		 source;
	materialPlan_t		 plan;
	materialSettings_t	 settings;
	materialDiagnostic_t diagnostic;
	materialFile_t		 file;
	settings.modelAssets = &assets;
	Check( source.Open( authored, sizeof( authored ) ) && PlanMaterial( source, 0, settings, plan, diagnostic ) &&
			   plan.stages.Num( ) == 3 && plan.translucent && plan.noShadows && !plan.nativeSpecular &&
			   plan.stages[ 0 ].diffuse && !plan.stages[ 1 ].diffuse && !plan.stages[ 2 ].diffuse &&
			   plan.stages[ 1 ].modifierCount == 2 && plan.stages[ 2 ].modifierCount == 2 &&
			   WriteMaterial( source, plan, "models/test/lamp", images, 3, file, settings, diagnostic ),
		   "additive model lost its lit base or animated overlays" );
	file.bytes.Append( 0 );
	const char *base = strstr( reinterpret_cast<const char *>( file.bytes.Ptr( ) ), "blend diffusemap" );
	const char *halo = base ? strstr( base, "blend add" ) : NULL;
	Check( halo && strstr( halo + 1, "blend add" ) && strstr( halo, "rotate " ),
		   "lit model pass must precede both additive overlays" );
	const unsigned char panels[] =
		"models/test/fin {\nq3map_nolightmap\nq3map_onlyvertexlighting\n"
		"{ map ring blendFunc GL_ONE GL_ZERO tcMod scroll 0 -2 tcMod rotate -25 }\n"
		"{ map ring blendFunc add tcMod scroll 0 2 tcMod rotate 25 }\n"
		"{ map models/test/fin blendFunc blend rgbGen lightingDiffuse }\n"
		"{ map glow blendFunc add rgbGen wave square 0 1 0 0.25 }\n}\n"
		"models/test/console {\nq3map_nolightmap\nq3map_onlyvertexlighting\n"
		"{ map screen blendFunc GL_ONE GL_ZERO rgbGen wave inversesawtooth 0 1 0 0.5 tcMod scale 3.85 4.5 }\n"
		"{ map models/test/console blendFunc blend rgbGen lightingDiffuse }\n"
		"{ map lamp blendFunc add }\n"
		"{ map lamp2 blendFunc add detail rgbGen wave sin 0 1 0 1 }\n"
		"{ map lamp3 blendFunc add detail rgbGen wave square 0 1 0 2 }\n}\n"
		"models/test/other {\nq3map_nolightmap\nq3map_onlyvertexlighting\n"
		"{ map screen blendFunc GL_ONE GL_ZERO }\n"
		"{ map models/test/other blendFunc blend rgbGen lightingDiffuse }\n"
		"{ map mask blendFunc filter }\n}\n";
	Check( source.Open( panels, sizeof( panels ) ) && PlanMaterial( source, 0, settings, plan, diagnostic ) &&
			   plan.stages.Num( ) == 4 && !plan.translucent && !plan.stages[ 0 ].diffuse &&
			   plan.stages[ 2 ].blend == MATERIAL_ALPHA && !plan.stages[ 2 ].depthWrite &&
			   plan.stages[ 3 ].blend == MATERIAL_ADD && plan.stages[ 3 ].rgbWave.values[ 3 ] == 0.25f,
		   "fin alpha overlay lost its animated backing or following glow" );
	Check( PlanMaterial( source, 1, settings, plan, diagnostic ) && plan.stages.Num( ) == 5 && !plan.translucent &&
			   plan.stages[ 1 ].blend == MATERIAL_ALPHA && !plan.stages[ 1 ].depthWrite && plan.stages[ 3 ].detail &&
			   plan.stages[ 4 ].detail && plan.stages[ 4 ].rgbWave.values[ 3 ] == 2,
		   "console alpha overlay lost its independent detail lights" );
	Check( !PlanMaterial( source, 2, settings, plan, diagnostic ) && diagnostic.error == MATERIAL_UNSUPPORTED,
		   "non-additive stage after model overlay accepted as a glow" );
}

static void AuthoredGlowFixtures( ) {
	const char authored[] =
		"textures/kejim/stars_scroll {\nq3map_nolightmap\n"
		"{map stars.tga\nblendFunc GL_ONE GL_ZERO\ntcMod scale 4 4\ntcMod scroll 0 0.0195\n}\n"
		"{map stars.tga\nblendFunc GL_ONE GL_ONE\ndetail\ntcMod scale 8 8\ntcMod scroll 0 0.05\n}\n}\n"
		"textures/test/unlit_glow {\nq3map_nolightmap\n{map panel.tga\nglow\n}\n}\n"
		"textures/test/vertex_lit_glow {\nq3map_nolightmap\n{map panel.tga\nrgbGen vertex\nglow\n}\n}\n"
		"textures/test/lamp {\nq3map_nolightmap\nq3map_surfacelight 3000\n{map panel.tga\n}\n}\n"
		"textures/test/zero_emission {\nq3map_nolightmap\nq3map_surfacelight 0\n{map panel.tga\n}\n}\n"
		"textures/test/animated_screen {\n"
		"{map panel.tga\nrgbGen wave sawtooth 0.5 1.3 1 1\n}\n"
		"{map glow.tga\nblendFunc GL_DST_COLOR GL_ONE\ntcMod scroll -1 0\n}\n}\n"
		"textures/test/lit_screen {\n"
		"{map $lightmap\n}\n{map panel.tga\nblendFunc filter\nrgbGen wave sin 1 0.25 0 1\n}\n}\n"
		"models/test/lit_panel {\nq3map_nolightmap\n{map panel.tga\nrgbGen lightingDiffuse\n}\n}\n";
	shaderView_t		 source;
	materialPlan_t		 plan;
	materialSettings_t	 settings;
	materialDiagnostic_t diagnostic;
	Check( source.Open( reinterpret_cast<const unsigned char *>( authored ), sizeof( authored ) ),
		   "authored glow fixture could not be parsed" );

	const char	  *stars[] = { "textures/test/stars.tga", "textures/test/stars.tga" };
	materialFile_t starsOutput;
	Check( PlanMaterial( source, 0, settings, plan, diagnostic ) && plan.stages.Num( ) == 2 && !plan.translucent &&
			   !plan.noShadows && !plan.nativeSpecular && !plan.stages[ 0 ].diffuse &&
			   plan.stages[ 1 ].blend == MATERIAL_ADD && plan.enabledDetailStages == 1 &&
			   WriteMaterial( source, plan, "textures/test/stars", stars, 2, starsOutput, settings, diagnostic ),
		   "starfield lost its opaque unlit base or additive detail layer" );
	starsOutput.bytes.Append( 0 );
	const char *starsDecl	 = reinterpret_cast<const char *>( starsOutput.bytes.Ptr( ) );
	const char *base		 = strstr( starsDecl, "blend gl_one, gl_zero\n" );
	const char *detail		 = strstr( starsDecl, "blend add\n" );
	const char *baseScale	 = strstr( starsDecl, "scale 4, 4\n" );
	const char *detailScale	 = strstr( starsDecl, "scale 8, 8\n" );
	const char *baseScroll	 = strstr( starsDecl, "scroll time * 0, time * 0.0195" );
	const char *detailScroll = strstr( starsDecl, "scroll time * 0, time * 0.05" );
	Check( base != NULL && detail != NULL && baseScale != NULL && detailScale != NULL && baseScroll != NULL &&
			   detailScroll != NULL && base < baseScroll && baseScroll < baseScale && baseScale < detail &&
			   detail < detailScroll && detailScroll < detailScale && strstr( starsDecl, "specularmap" ) == NULL &&
			   strstr( starsDecl, "Raven glow stage" ) == NULL,
		   "starfield lost its distinct scroll rates, tiling, or stage order" );

	const char	  *panel[] = { "textures/test/panel.tga" };
	materialFile_t panelOutput;
	Check( PlanMaterial( source, 1, settings, plan, diagnostic ) && plan.stages.Num( ) == 1 && plan.stages[ 0 ].glow &&
			   !plan.stages[ 0 ].diffuse && !plan.translucent && !plan.nativeSpecular &&
			   WriteMaterial( source, plan, "textures/test/panel", panel, 1, panelOutput, settings, diagnostic ),
		   "authored opaque glow base acquired native light response" );
	panelOutput.bytes.Append( 0 );
	const char *panelDecl = reinterpret_cast<const char *>( panelOutput.bytes.Ptr( ) );
	Check( strstr( panelDecl, "Raven glow stage" ) != NULL && strstr( panelDecl, "blend gl_one, gl_zero\n" ) != NULL &&
			   strstr( panelDecl, "blend add" ) == NULL,
		   "opaque glow base duplicated its image or changed its ordinary blend" );
	Check( PlanMaterial( source, 2, settings, plan, diagnostic ) && plan.stages.Num( ) == 1 && plan.stages[ 0 ].glow &&
			   plan.stages[ 0 ].vertexColor && plan.stages[ 0 ].diffuse,
		   "authored glow marker discarded vertex-lighting behavior" );

	materialFile_t lampOutput;
	Check( PlanMaterial( source, 3, settings, plan, diagnostic ) && plan.stages.Num( ) == 1 &&
			   plan.retainedLightingLines == 2 && !plan.stages[ 0 ].diffuse && !plan.translucent && !plan.noShadows &&
			   WriteMaterial( source, plan, "textures/test/lamp", panel, 1, lampOutput, settings, diagnostic ),
		   "authored one-layer lamp must remain an opaque self-lit image" );
	lampOutput.bytes.Append( 0 );
	const char *lampDecl = reinterpret_cast<const char *>( lampOutput.bytes.Ptr( ) );
	Check( strstr( lampDecl, "blend gl_one, gl_zero\n" ) != NULL && strstr( lampDecl, "diffusemap" ) == NULL &&
			   strstr( lampDecl, "specularmap" ) == NULL && strstr( lampDecl, "blend add" ) == NULL,
		   "self-lit lamp acquired a native light interaction or a duplicate stage" );

	Check( PlanMaterial( source, 4, settings, plan, diagnostic ) && plan.stages.Num( ) == 1 &&
			   !plan.stages[ 0 ].diffuse,
		   "baked emitter intensity unexpectedly affected the unlit stage's visible color" );
	const char	  *screen[] = { "textures/test/panel.tga", "textures/test/glow.tga" };
	materialFile_t screenOutput;
	Check( PlanMaterial( source, 5, settings, plan, diagnostic ) && plan.stages.Num( ) == 2 && !plan.nativeSpecular &&
			   !plan.stages[ 0 ].diffuse && plan.stages[ 0 ].rgbWave.kind == materialWave_t::SAW &&
			   WriteMaterial( source, plan, "textures/test/screen", screen, 2, screenOutput, settings, diagnostic ),
		   "authored screen wave must run on the opaque ambient base" );
	screenOutput.bytes.Append( 0 );
	const char *screenDecl	  = reinterpret_cast<const char *>( screenOutput.bytes.Ptr( ) );
	const char *screenBase	  = strstr( screenDecl, "blend gl_one, gl_zero\n" );
	const char *screenOverlay = strstr( screenDecl, "blend gl_dst_color, gl_one\n" );
	Check( screenBase != NULL && screenOverlay != NULL && screenBase < screenOverlay &&
			   strstr( screenBase, "rgb " ) != NULL && strstr( screenOverlay, "scroll time * -1, time * 0" ) != NULL,
		   "self-lit screen lost authored overlay order or animation" );
	Check( PlanMaterial( source, 6, settings, plan, diagnostic ) && plan.stages.Num( ) == 1 &&
			   plan.stages[ 0 ].diffuse && plan.excludedLightmapStages == 1,
		   "a waveform on an authored lightmap-filtered stage disabled native lighting" );
	Check( PlanMaterial( source, 7, settings, plan, diagnostic ) && plan.stages.Num( ) == 1 &&
			   plan.stages[ 0 ].diffuse && plan.stages[ 0 ].sourceLightingDiffuse,
		   "no-lightmap metadata disabled an explicitly lit model material" );
}

static void MountedGlowFixture( ) {
	const char authored[] =
		"models/map_objects/imp_mine/turret_chair_on {\n"
		"qer_editorimage gfx/effects/redline\nq3map_nolightmap\nq3map_onlyvertexlighting\n"
		"{\nmap gfx/effects/redline\nblendFunc GL_ONE GL_ZERO\ntcMod scroll 2 0\n}\n"
		"{\nmap models/map_objects/imp_mine/turret_chair\nblendFunc GL_SRC_ALPHA GL_ONE_MINUS_SRC_ALPHA\n"
		"rgbGen lightingDiffuse\n}\n}\n";
	shaderView_t	   source;
	materialPlan_t	   plan;
	materialSettings_t settings;
	settings.actorFill = true;
	materialDiagnostic_t diagnostic;
	materialFile_t		 output;
	const char			*images[ MOUNTED_GLOW_FRAMES + 1 ] = { "textures/test/chair.tga" };
	for ( int frame = 1; frame <= MOUNTED_GLOW_FRAMES; ++frame ) {
		images[ frame ] = "textures/test/mask.tga";
	}
	const bool planned = source.Open( reinterpret_cast<const unsigned char *>( authored ), sizeof( authored ) ) &&
						 PlanMaterial( source, 0, settings, plan, diagnostic );
	Check( planned && !plan.translucent && !plan.noShadows && plan.stages.Num( ) == 2 && plan.stages[ 0 ].diffuse &&
			   plan.stages[ 1 ].inverseAlphaEmission && strcmp( plan.mountedGlowImage, "gfx/effects/redline" ) == 0 &&
			   strcmp( plan.stages[ 0 ].image, plan.stages[ 1 ].image ) == 0,
		   "mounted chair did not retain opaque diffuse coverage and separate inverse-alpha input" );
	Check( planned && WriteMaterial( source, plan, "textures/test/mounted_chair", images, MOUNTED_GLOW_FRAMES + 1,
									 output, settings, diagnostic ),
		   "could not write mounted chair material" );
	output.bytes.Append( 0 );
	const char *decl = reinterpret_cast<const char *>( output.bytes.Ptr( ) );
	Check( strstr( decl, "blend diffusemap\nmap \"textures/test/chair.tga\"" ) != NULL &&
			   strstr( decl,
					   "if ( parm10 == 0 && textures/test/mounted_chair_frames1[ time * 2 ] == 15 )\nblend add\n" ) !=
				   NULL &&
			   strstr( decl, "map \"textures/test/mask.tga\"" ) != NULL && strstr( decl, "alphaTest" ) == NULL &&
			   strstr( decl, "parm10 > 0" ) == NULL,
		   "mounted chair glow is not independently switched on opaque metal" );

	const unsigned char pixels[]   = { 1, 2, 3, 0, 40, 41, 42, 127, 10, 11, 12, 255 };
	const unsigned char expected[] = { 255, 255, 255, 255, 128, 128, 128, 255, 0, 0, 0, 255 };
	materialFile_t		mask;
	const unsigned char redline[] = { 255, 0, 0, 255, 0, 0, 0, 255 };
	mountedGlowFrame_t	glow	  = { redline, 2, 1, 0 };
	materialFile_t		first, shifted;
	Check( WriteInverseAlphaEmission( first, pixels, sizeof( pixels ), 3, 1, settings, diagnostic, &glow ),
		   "could not write first mounted glow frame" );
	glow.phase = MOUNTED_GLOW_FRAMES / 2;
	Check( WriteInverseAlphaEmission( shifted, pixels, sizeof( pixels ), 3, 1, settings, diagnostic, &glow ) &&
			   first.bytes.Num( ) == 30 && shifted.bytes.Num( ) == 30 && first.bytes[ 20 ] == 255 &&
			   shifted.bytes[ 20 ] == 0 && shifted.bytes[ 28 ] == 0,
		   "mounted glow did not scroll beneath the stationary alpha mask" );
	Check( WriteInverseAlphaEmission( mask, pixels, sizeof( pixels ), 3, 1, settings, diagnostic ) &&
			   mask.bytes.Num( ) == 30 && mask.bytes[ 17 ] == 0x28 &&
			   memcmp( mask.bytes.Ptr( ) + 18, expected, sizeof( expected ) ) == 0,
		   "inverse-alpha mask used source RGB or failed to preserve full and partial coverage" );
	Check( !WriteInverseAlphaEmission( mask, pixels, sizeof( pixels ) - 1, 3, 1, settings, diagnostic ) &&
			   diagnostic.error == MATERIAL_BAD_SOURCE,
		   "inverse-alpha mask accepted truncated pixels" );
	settings.outputLimit = 29;
	Check( !WriteInverseAlphaEmission( mask, pixels, sizeof( pixels ), 3, 1, settings, diagnostic ) &&
			   diagnostic.error == MATERIAL_OUTPUT_LIMIT,
		   "inverse-alpha mask ignored its output budget" );
	settings.outputLimit	  = 30;
	settings.limits.cancelled = Cancel;
	Check( !WriteInverseAlphaEmission( mask, pixels, sizeof( pixels ), 3, 1, settings, diagnostic ) &&
			   diagnostic.error == MATERIAL_CANCELLED && mask.bytes.Num( ) == 30,
		   "cancelled inverse-alpha mask wrote output" );
}

static void TestCompositeShaderExclusions( ) {
	const char	 text[] = "textures/kejim/compwall01 { { map textures/impdetention/light_fx } "
						  "{ map textures/kejim/compwall01\n blendFunc GL_ONE GL_SRC_ALPHA } "
						  "{ map $lightmap\n blendFunc GL_DST_COLOR GL_SRC_COLOR } }\n"
						  "models/map_objects/kejim/dish { q3map_nolightmap\n q3map_onlyvertexlighting\n"
						  "{ map models/map_objects/imp_mine/psgunlight } "
						  "{ map models/map_objects/kejim/dish\n alphaFunc GE128\n rgbGen lightingDiffuse } }\n"
						  "textures/test/plain { q3map_forceMeta\n q3map_clipModel\n { map textures/test/plain } }\n";
	shaderView_t source;
	Check( source.Open( reinterpret_cast<const unsigned char *>( text ), sizeof( text ) - 1 ),
		   "native body exclusion fixture did not parse" );
	materialSettings_t	 settings;
	materialDiagnostic_t diagnostic;
	materialPlan_t		 plan;
	Check( PlanMaterial( source, 0, settings, plan, diagnostic ) && plan.nativeBodyOverride && plan.implicitImage &&
			   plan.nativeSpecular && !plan.translucent && !plan.noShadows && plan.stages.Num( ) == 1 &&
			   plan.stages[ 0 ].diffuse && strcmp( plan.stages[ 0 ].image, "textures/kejim/compwall01" ) == 0 &&
			   plan.stages[ 0 ].alphaTest == MATERIAL_ALPHA_NONE,
		   "computer composite exclusion did not produce a single opaque native-lit body" );
	Check( PlanMaterial( source, 1, settings, plan, diagnostic ) && plan.nativeBodyOverride &&
			   plan.stages.Num( ) == 1 && plan.stages[ 0 ].diffuse && plan.nativeSpecular && !plan.noShadows &&
			   !plan.translucent && plan.stages[ 0 ].alphaTest == MATERIAL_ALPHA_GE128,
		   "dish composite exclusion lost native lighting or authored cutout coverage" );
	materialFile_t output;
	const char	  *images[] = { "textures/test/dish.tga" };
	Check( WriteMaterial( source, plan, "test/dish", images, 1, output, settings, diagnostic ),
		   "native-lit cutout body declaration failed" );
	output.bytes.Append( 0 );
	const char *declaration = reinterpret_cast<const char *>( output.bytes.Ptr( ) );
	Check( strstr( declaration, "blend diffusemap" ) != NULL && strstr( declaration, "alphaTest 0.5" ) != NULL &&
			   strstr( declaration, "blend add" ) == NULL,
		   "excluded composite reintroduced an unlit/additive body stage" );
	Check( PlanMaterial( source, 2, settings, plan, diagnostic ) && !plan.nativeBodyOverride,
		   "composite exclusions changed an unrelated material or retained stale override state" );
	const char	 missing[] = "models/map_objects/kejim/dish { { map unrelated/image } }";
	shaderView_t bad;
	Check( bad.Open( reinterpret_cast<const unsigned char *>( missing ), sizeof( missing ) - 1 ) &&
			   !PlanMaterial( bad, 0, settings, plan, diagnostic ),
		   "composite exclusion silently accepted a source without the expected body image" );
}

static void GeneratedProfileFixture( ) {
	const unsigned char shaders[] =
		"textures/test/metal01 {\nq3map_material rock\nsurfaceparm metalsteps\n{ map textures/test/base }\n}\n"
		"textures/test/floor {\nsurfaceparm metalsteps\n{ map textures/test/base }\n}\n"
		"textures/test/wood {\nmaterial glass\n{ map textures/test/base }\n}\n"
		"textures/test/panel01 {\n{ map textures/test/base }\n}\n"
		"textures/test/metal02 {\n{ map textures/test/base\nalphaFunc GE128\n}\n}\n"
		"textures/test/plain {\n{ map textures/test/base }\n}\n";
	const char *expected[] = {
		"pbrProfile stone\n", "pbrProfile painted\n", NULL, "pbrProfile machinery\n", NULL, NULL };
	const char		  *images[] = { "textures/test/base.jpg" };
	shaderView_t	   source;
	materialSettings_t settings;
	Check( source.Open( shaders, sizeof( shaders ) ), "profile fixture shader syntax" );
	for ( int i = 0; i < 6; ++i ) {
		materialPlan_t		 plan;
		materialDiagnostic_t diagnostic;
		materialFile_t		 output;
		Check( PlanMaterial( source, i, settings, plan, diagnostic ) &&
				   WriteMaterial( source, plan, "textures/test/metal_output", images, 1, output, settings, diagnostic ),
			   "profile declaration failed" );
		output.bytes.Append( 0 );
		const char *text = reinterpret_cast<const char *>( output.bytes.Ptr( ) );
		Check( expected[ i ] ? strstr( text, expected[ i ] ) != NULL : strstr( text, "pbrProfile" ) == NULL,
			   "profile precedence or special-surface exclusion" );
	}
}

#include "Q3DefaultImageTest.inl"

int MaterialFixtures( ) {
	AdditiveModelFixture( );
	TestAcademyDefaultImage( );
	GeneratedProfileFixture( );
	{
		const char			 shader[] = "models/test/engine { q3map_nolightmap\nq3map_onlyvertexlighting\n"
										"{ map shell blendFunc GL_ONE GL_ZERO rgbGen lightingDiffuse }\n"
										"{ map pulse blendFunc GL_ONE GL_ZERO rgbGen wave sin 0.25 0.225 1 10 }\n"
										"{ map highlight blendFunc GL_ONE GL_ONE rgbGen wave sin 1 0.225 -0.5 10 } }";
		shaderView_t		 source;
		materialDiagnostic_t diagnostic;
		materialPlan_t		 plan;
		Check( source.Open( reinterpret_cast<const byte *>( shader ), sizeof( shader ) - 1 ) &&
				   PlanMaterial( source, 0, materialSettings_t( ), plan, diagnostic ) && plan.stages.Num( ) == 2 &&
				   !plan.stages[ 0 ].diffuse && !plan.nativeSpecular && !plan.translucent &&
				   !strcmp( plan.stages[ 0 ].image, "pulse" ) && plan.stages[ 0 ].rgbWave.values[ 3 ] == 10 &&
				   plan.stages[ 1 ].blend == MATERIAL_ADD && plan.stages[ 1 ].rgbWave.values[ 2 ] == -0.5f,
			   "Unmasked replacement pulse lost waveform or retained a covered lighting pass" );
	}
	{
		const char shader[] =
			"models/test/sentry { q3map_nolightmap\nq3map_onlyvertexlighting\n"
			"{ map backing tcMod scroll 0 1 }\n"
			"{ map backing blendFunc GL_ONE GL_ONE rgbGen wave sin 0 1 0 2 tcMod scroll 0 1 }\n"
			"{ map shell alphaFunc GE128 blendFunc GL_SRC_ALPHA GL_ONE_MINUS_SRC_ALPHA rgbGen lightingDiffuse } }";
		shaderView_t		 source;
		materialSettings_t	 settings;
		materialDiagnostic_t diagnostic;
		materialPlan_t		 plan;
		Check( source.Open( reinterpret_cast<const unsigned char *>( shader ), sizeof( shader ) - 1 ) &&
				   PlanMaterial( source, 0, settings, plan, diagnostic ) && plan.stages.Num( ) == 3 &&
				   !plan.stages[ 0 ].diffuse && plan.stages[ 0 ].modifierCount == 1 &&
				   plan.stages[ 1 ].blend == MATERIAL_ADD && plan.stages[ 1 ].rgbWave.kind == materialWave_t::SIN &&
				   plan.stages[ 1 ].rgbWave.values[ 3 ] == 2 && plan.stages[ 1 ].modifierCount == 1 &&
				   plan.stages[ 2 ].alphaTest == MATERIAL_ALPHA_GE128 && plan.stages[ 2 ].blend == MATERIAL_ALPHA,
			   "portable sentry shell lost its ordered animated backing" );
	}
	TestCompositeShaderExclusions( );
	KejimDomeFixture( );
	FlareMaterialFixture( );
	PortalMaterialFixture( );
	AcademyWaterFixture( );
	ViewWeaponShadowFixture( );
	MaskedOverlayFixture( );
	ArenaReflectionFixture( );
	AcademyOverlayFixtures( );
	MaskedModelFixtures( );
	AuthoredGlowFixtures( );
	MountedGlowFixture( );
	const char generatorText[] =
		"models/map_objects/kejim/generator {\nq3map_nolightmap\nq3map_onlyvertexlighting\n"
		"{\nanimMap 2 gfx/misc/lightning3 gfx/colors/black\nblendFunc GL_ONE GL_ZERO\n"
		"tcMod rotate 50\ntcMod scroll 45 75\ntcMod scale 5 5\ntcMod stretch sin 1 0.1 5 5\n}\n"
		"{\nanimMap 2 gfx/misc/lightning3 gfx/colors/black\nblendFunc GL_ONE GL_ONE\n}\n"
		"{\nanimMap 2 gfx/misc/lightningflash gfx/colors/black\nblendFunc GL_ONE GL_ONE\ntcMod turb 0 1 0 1\n}\n"
		"{\nmap models/map_objects/kejim/generator\nalphaFunc GE128\nblendFunc GL_ONE GL_ZERO\n"
		"rgbGen lightingDiffuse\n}\n}\n";
	shaderView_t		 generatorSource;
	materialPlan_t		 generatorPlan;
	materialSettings_t	 generatorSettings;
	materialDiagnostic_t generatorDiagnostic;
	materialFile_t		 generatorOutput;
	const char			*generatorImages[] = { "gfx/test/bolt.tga",	 "gfx/test/black.tga", "gfx/test/bolt.tga",
											   "gfx/test/black.tga", "gfx/test/flash.tga", "gfx/test/black.tga",
											   "gfx/test/shell.tga" };
	Check( generatorSource.Open( reinterpret_cast<const unsigned char *>( generatorText ), sizeof( generatorText ) ) &&
			   PlanMaterial( generatorSource, 0, generatorSettings, generatorPlan, generatorDiagnostic ) &&
			   WriteMaterial( generatorSource, generatorPlan, "textures/test/generator", generatorImages, 7,
							  generatorOutput, generatorSettings, generatorDiagnostic ),
		   "generator shader could not retain its animated layers and mask" );
	generatorOutput.bytes.Append( 0 );
	const char *generator = reinterpret_cast<const char *>( generatorOutput.bytes.Ptr( ) );
	const char *lightning = strstr( generator, "ignoreAlphaTest" );
	const char *shell	  = strstr( generator, "alphaTest 0.5" );
	Check( lightning != NULL && shell != NULL && lightning < shell && strstr( generator, "parm9 % 2" ) != NULL &&
			   strstr( generator, "blend diffusemap" ) == NULL,
		   "generator lost manual frame selection or shell ordering" );

	const char	 text[] = "textures/metal {\nq3map_surfacelight 80\n{map $LIGHTMAP}\n"
						  "{map textures/panel.tga blendFunc filter}\n"
						  "{map textures/panel_glow.tga blendFunc GL_SRC_ALPHA GL_ONE glow}\n}\n"
						  "textures/cutout {\ncull none\nnomipmaps\nsurfaceparm nomarks\n"
						  "{clampMap textures/tree.tga alphaFunc GE128}\n}\n"
						  "textures/decal {\npolygonOffset\n{map textures/stain.tga blendFunc filter}\n}\n"
						  "textures/glass {{map textures/glass.tga blendFunc blend}}\n"
						  "textures/vertex {{map textures/vertex.tga rgbGen vertex}}\n"
						  "textures/unsupported {{videoMap missing.roq}}\n"
						  "textures/independent {{map a.tga blendFunc blend alphaGen vertex}}\n";
	shaderView_t source;
	Check( source.Open( reinterpret_cast<const unsigned char *>( text ), sizeof( text ) ), "source parse failed" );
	materialPlan_t		 plan;
	materialSettings_t	 settings;
	materialDiagnostic_t diagnostic;
	Check( PlanMaterial( source, 0, settings, plan, diagnostic ) && plan.valid && plan.stages.Num( ) == 2 &&
			   plan.excludedLightmapStages == 1 && plan.retainedLightingLines == 1 && !plan.translucent &&
			   plan.stages[ 0 ].diffuse && plan.stages[ 1 ].glow && plan.stages[ 1 ].blend == MATERIAL_ALPHA_ADD,
		   "lightmap/filter solid base or glow-alpha mask lost" );
	const char	  *images[ 2 ] = { "textures/test/panel.tga", "textures/test/glow.tga" };
	materialFile_t output;
	Check( WriteMaterial( source, plan, "textures/test/material", images, 2, output, settings, diagnostic ),
		   "native material write failed" );
	materialFile_t repeat;
	Check( WriteMaterial( source, plan, "textures/test/material", images, 2, repeat, settings, diagnostic ) &&
			   repeat.bytes.Num( ) == output.bytes.Num( ) &&
			   memcmp( repeat.bytes.Ptr( ), output.bytes.Ptr( ), output.bytes.Num( ) ) == 0,
		   "native material declaration not deterministic" );
	output.bytes.Append( 0 );
	const char *material = reinterpret_cast<const char *>( output.bytes.Ptr( ) );
	Check( strstr( material, "blend diffusemap" ) != NULL && strstr( material, "bumpmap _flat" ) != NULL &&
			   strstr( material, "blend specularmap" ) != NULL &&
			   strstr( material, "blend gl_src_alpha, gl_one" ) != NULL && strstr( material, "$lightmap" ) == NULL &&
			   strstr( material, "Raven glow stage" ) != NULL && strstr( material, "translucent" ) == NULL,
		   "native light response/coverage declaration regressed" );
	materialFile_t shortWrite;
	shortWrite.quota = 20;
	Check( !WriteMaterial( source, plan, "textures/test/material", images, 2, shortWrite, settings, diagnostic ) &&
			   diagnostic.error == MATERIAL_WRITE_ERROR,
		   "short material write accepted" );
	settings.outputLimit = 10;
	materialFile_t limited;
	Check( !WriteMaterial( source, plan, "textures/test/material", images, 2, limited, settings, diagnostic ) &&
			   diagnostic.error == MATERIAL_OUTPUT_LIMIT,
		   "material output budget ignored" );
	settings = materialSettings_t( );
	Check( !WriteMaterial( source, plan, "textures/../unsafe", images, 2, limited, settings, diagnostic ) &&
			   diagnostic.error == MATERIAL_BAD_SOURCE,
		   "unsafe native material name accepted" );
	Check( PlanMaterial( source, 1, settings, plan, diagnostic ) && plan.twoSided && plan.noMarks && plan.noMipMaps &&
			   plan.stages[ 0 ].alphaTest == MATERIAL_ALPHA_GE128 && plan.stages[ 0 ].diffuse && !plan.translucent,
		   "perforated receiver became transparent or lost flags" );
	materialFile_t cutout;
	Check( WriteMaterial( source, plan, "textures/test/cutout", images, 2, cutout, settings, diagnostic ),
		   "cutout write failed" );
	cutout.bytes.Append( 0 );
	material = reinterpret_cast<const char *>( cutout.bytes.Ptr( ) );
	Check( strstr( material, "alphaTest 0.5" ) != NULL && strstr( material, "twoSided" ) != NULL &&
			   strstr( material, "clamp" ) != NULL && strstr( material, "noOverlays" ) != NULL,
		   "cutout threshold/sampler/overlay policy lost" );
	Check( PlanMaterial( source, 2, settings, plan, diagnostic ) && plan.sourcePolygonOffset && plan.translucent &&
			   !plan.stages[ 0 ].diffuse,
		   "standalone filter decal promoted to opaque solid" );
	materialFile_t decal;
	Check( WriteMaterial( source, plan, "textures/test/decal", images, 1, decal, settings, diagnostic ),
		   "polygon-offset decal write failed" );
	decal.bytes.Append( 0 );
	Check( strstr( reinterpret_cast<const char *>( decal.bytes.Ptr( ) ), "polygonOffset 1\n" ) != NULL,
		   "authored decal depth bias was not emitted" );
	Check( PlanMaterial( source, 3, settings, plan, diagnostic ) && !plan.sourcePolygonOffset && plan.translucent &&
			   plan.noShadows && plan.stages[ 0 ].blend == MATERIAL_ALPHA,
		   "glass lost alpha blending" );
	Check( PlanMaterial( source, 4, settings, plan, diagnostic ) && plan.stages[ 0 ].vertexColor,
		   "RGB vertex color lost when alpha is unused" );
	Check( !PlanMaterial( source, 5, settings, plan, diagnostic ) && !plan.valid &&
			   diagnostic.error == MATERIAL_BAD_SOURCE && source.Equal( diagnostic.token, "videomap" ),
		   "unsupported video became a successful placeholder" );
	Check( !PlanMaterial( source, 6, settings, plan, diagnostic ) && diagnostic.error == MATERIAL_UNSUPPORTED,
		   "independent vertex alpha silently changed source RGB" );
	settings.limits.memoryLimit = 1;
	Check( !PlanMaterial( source, 0, settings, plan, diagnostic ) && diagnostic.error == MATERIAL_MEMORY_LIMIT,
		   "material memory limit ignored" );
	settings						  = materialSettings_t( );
	settings.limits.maximumReferences = 0;
	Check( !PlanMaterial( source, 0, settings, plan, diagnostic ) && diagnostic.error == MATERIAL_WORK_LIMIT,
		   "material work limit ignored" );
	settings				  = materialSettings_t( );
	settings.limits.cancelled = Cancel;
	Check( !PlanMaterial( source, 0, settings, plan, diagnostic ) && diagnostic.error == MATERIAL_CANCELLED,
		   "material cancellation ignored" );
	const unsigned char repeated[] = "textures/repeated {\ncull none\ncull back\n"
									 "{map textures/a.tga rgbGen vertex rgbGen identity alphaGen identity}\n}";
	Check( source.Open( repeated, sizeof( repeated ) ) &&
			   PlanMaterial( source, 0, materialSettings_t( ), plan, diagnostic ) && !plan.twoSided &&
			   !plan.stages[ 0 ].vertexColor,
		   "repeated cull/color fields retained stale earlier state" );
	const unsigned char foliage[] =
		"models/foliage {\nq3map_nolightmap\nq3map_onlyvertexlighting\ncull disable\n"
		"{map models/foliage.tga alphaFunc GE128 rgbGen vertex}\n}\n"
		"models/exact {{map models/foliage.tga alphaFunc GE128 rgbGen exactVertex}}\n"
		"models/constant {{map models/foliage.tga alphaFunc GE128 alphaGen const .2 rgbGen vertex}}\n";
	shaderView_t   foliageSource;
	materialPlan_t foliagePlan;
	Check( foliageSource.Open( foliage, sizeof( foliage ) ) &&
			   PlanMaterial( foliageSource, 0, materialSettings_t( ), foliagePlan, diagnostic ) &&
			   foliagePlan.stages.Num( ) == 1 && foliagePlan.stages[ 0 ].vertexColor &&
			   foliagePlan.stages[ 0 ].alphaTest == MATERIAL_ALPHA_GE128 &&
			   !PlanMaterial( foliageSource, 1, materialSettings_t( ), foliagePlan, diagnostic ) &&
			   diagnostic.error == MATERIAL_UNSUPPORTED &&
			   !PlanMaterial( foliageSource, 2, materialSettings_t( ), foliagePlan, diagnostic ) &&
			   diagnostic.error == MATERIAL_UNSUPPORTED,
		   "Raven vertex RGB did not supply implicit alpha or overrode an independent alpha mode" );
	materialFile_t leaves;
	const char	  *leafImages[] = { "textures/test/leaves.tga" };
	Check( PlanMaterial( foliageSource, 0, materialSettings_t( ), foliagePlan, diagnostic ) &&
			   WriteMaterial( foliageSource, foliagePlan, "textures/test/leaves", leafImages, 1, leaves,
							  materialSettings_t( ), diagnostic ),
		   "foliage material could not be written" );
	leaves.bytes.Append( 0 );
	const char *leafText = reinterpret_cast<const char *>( leaves.bytes.Ptr( ) );
	Check( strstr( leafText, "twoSided\nforceShadows\nnoSelfShadow\n" ) && strstr( leafText, "alphaTest 0.5" ),
		   "perforated foliage lost shadow casting" );
	const unsigned char hair[] =
		"models/players/test/hair {\ncull twosided\n"
		"{map hair.tga blendFunc GL_SRC_ALPHA GL_ONE_MINUS_SRC_ALPHA rgbGen lightingDiffuse}\n}\n";
	materialSettings_t actorSettings;
	actorSettings.actorFill = true;
	const unsigned char canopy[] =
		"models/players/test/canopy {\n"
		"{map black.jpg rgbGen lightingDiffuse}\n"
		"{map chrome.jpg blendFunc GL_ONE_MINUS_SRC_ALPHA GL_SRC_ALPHA alphaGen const 0.9 tcGen environment}\n"
		"{map highlight.jpg blendFunc GL_SRC_ALPHA GL_ONE alphaGen lightingSpecular}\n"
		"{map glass.png blendFunc GL_SRC_ALPHA GL_ONE_MINUS_SRC_ALPHA rgbGen lightingDiffuse}\n}\n";
	Check( foliageSource.Open( canopy, sizeof( canopy ) ) &&
			   !PlanMaterial( foliageSource, 0, materialSettings_t( ), foliagePlan, diagnostic ) &&
			   PlanMaterial( foliageSource, 0, actorSettings, foliagePlan, diagnostic ) &&
			   foliagePlan.nativeReflectionStage == 1 && foliagePlan.reflectionInverseAlpha == 229.0f / 255.0f &&
			   foliagePlan.stages.Num( ) == 3 && foliagePlan.stages[ 1 ].sourceAlphaSpecular &&
			   foliagePlan.stages[ 2 ].blend == MATERIAL_ALPHA,
		   "Actor canopy reflection, highlight or alpha overlay lost" );
	const char *canopyImages[] = { "textures/test/black.jpg", "textures/test/highlight.jpg", "textures/test/glass.png",
								   "textures/test/chrome" };
	materialFile_t canopyFile;
	Check( WriteMaterial( foliageSource, foliagePlan, "textures/test/canopy", canopyImages, 4, canopyFile,
						  actorSettings, diagnostic ),
		   "Actor canopy output failed" );
	canopyFile.bytes.Append( 0 );
	const char *canopyText = reinterpret_cast<const char *>( canopyFile.bytes.Ptr( ) );
	Check( strstr( canopyText, "blend gl_one_minus_src_alpha, gl_src_alpha\nalpha " ) &&
			   strstr( canopyText, "texgen reflect" ) && strstr( canopyText, "blend specularmap" ),
		   "Actor canopy blend factors or reflected cube changed" );
	Check( foliageSource.Open( hair, sizeof( hair ) ) &&
			   !PlanMaterial( foliageSource, 0, materialSettings_t( ), foliagePlan, diagnostic ) &&
			   PlanMaterial( foliageSource, 0, actorSettings, foliagePlan, diagnostic ) && foliagePlan.twoSided &&
			   !foliagePlan.translucent && !foliagePlan.noShadows && foliagePlan.stages.Num( ) == 1 &&
			   foliagePlan.stages[ 0 ].diffuse && foliagePlan.stages[ 0 ].alphaTest == MATERIAL_ALPHA_GE128 &&
			   foliagePlan.stages[ 0 ].blend == MATERIAL_OPAQUE,
		   "lit actor hair lost cutout coverage or changed unrelated materials" );
	materialFile_t hairFile;
	const char	  *hairImages[] = { "textures/test/hair.tga" };
	Check( WriteMaterial( foliageSource, foliagePlan, "textures/test/hair", hairImages, 1, hairFile, actorSettings,
						  diagnostic ),
		   "actor cutout material could not be written" );
	hairFile.bytes.Append( 0 );
	const char *hairText = reinterpret_cast<const char *>( hairFile.bytes.Ptr( ) );
	Check( strstr( hairText, "twoSided\nforceShadows\nnoSelfShadow\n" ) != NULL &&
			   strstr( hairText, "blend diffusemap\nalphaTest 0.5\n" ) != NULL,
		   "two-sided hair lost shadow casting or native diffuse alpha testing" );
	const unsigned char grating[]	  = "models/test/grating {\nsurfaceparm trans\nq3map_nolightmap\ncull twosided\n"
										"{map grate blendFunc GL_SRC_ALPHA GL_ONE_MINUS_SRC_ALPHA rgbGen lightingDiffuse}\n"
										"{map spec blendFunc GL_SRC_ALPHA GL_ONE detail alphaGen lightingSpecular}\n}\n";
	const char		   *grateImages[] = { "textures/test/grate.png", "textures/test/spec.jpg" };
	materialFile_t		grateFile;
	Check( foliageSource.Open( grating, sizeof( grating ) ) &&
			   PlanMaterial( foliageSource, 0, materialSettings_t( ), foliagePlan, diagnostic ) &&
			   WriteMaterial( foliageSource, foliagePlan, "textures/test/grate", grateImages, 2, grateFile,
							  materialSettings_t( ), diagnostic ),
		   "lit grate with a specular detail stage" );
	grateFile.bytes.Append( 0 );
	const char *grateText = reinterpret_cast<const char *>( grateFile.bytes.Ptr( ) );
	Check( strstr( grateText, "blend diffusemap\nalphaTest 0.5\n" ) && strstr( grateText, "blend specularmap\n" ),
		   "grate lost diffuse coverage or authored specular texture" );
	materialFile_t cancelled;
	Check( !WriteMaterial( source, plan, "textures/test/cancelled", images, 2, cancelled, settings, diagnostic ) &&
			   diagnostic.error == MATERIAL_CANCELLED && cancelled.bytes.Num( ) == 0,
		   "material cancellation wrote output before checking" );
	const unsigned char model[] = "textures/model {{map textures/model.tga rgbGen lightingDiffuse}}";
	Check( source.Open( model, sizeof( model ) ) &&
			   PlanMaterial( source, 0, materialSettings_t( ), plan, diagnostic ) && plan.stages[ 0 ].diffuse &&
			   plan.stages[ 0 ].sourceLightingDiffuse && plan.approximations == 1,
		   "source model diffuse lighting did not become a native lit receiver" );
	settings = materialSettings_t( );
	Check( PlanImplicitMaterial( "TEXTURES\\PANEL", settings, plan, diagnostic ) && plan.implicitImage && plan.valid &&
			   plan.sourceShader == -1 && plan.stages.Num( ) == 1 && plan.stages[ 0 ].diffuse &&
			   strcmp( plan.stages[ 0 ].image, "textures/panel" ) == 0 && !plan.translucent && !plan.noShadows,
		   "implicit source image did not become a native diffuse receiver" );
	shaderView_t   emptySource;
	materialFile_t implicit;
	Check( WriteMaterial( emptySource, plan, "textures/test/implicit", images, 2, implicit, settings, diagnostic ),
		   "implicit material required a nonexistent authored shader" );
	implicit.bytes.Append( 0 );
	Check( strstr( reinterpret_cast<const char *>( implicit.bytes.Ptr( ) ), "blend diffusemap" ) != NULL,
		   "implicit material lost native lighting response" );
	materialFile_t withFill;
	settings.actorImages = true;
	settings.actorFill = true;
	Check( WriteMaterial( emptySource, plan, "textures/test/implicit", images, 2, withFill, settings, diagnostic ),
		   "opt-in actor fill material failed to write" );
	withFill.bytes.Append( 0 );
	Check( strstr( reinterpret_cast<const char *>( withFill.bytes.Ptr( ) ),
				   "if ( parm10 > 0 )\nblend add\nrgb parm10" ) != NULL &&
			   strstr( reinterpret_cast<const char *>( implicit.bytes.Ptr( ) ), "parm10" ) == NULL,
		   "actor fill was missing or enabled without opt-in" );
	Check( strstr( reinterpret_cast<const char *>( withFill.bytes.Ptr( ) ),
				   "textures/test/implicit_speed\n{\ntranslucent\nnoShadows" ) != NULL &&
			   strstr( reinterpret_cast<const char *>( withFill.bytes.Ptr( ) ), "rgb parm4\nalpha parm3\nmap " ) !=
				   NULL &&
			   strstr( reinterpret_cast<const char *>( implicit.bytes.Ptr( ) ), "implicit_speed" ) == NULL,
		   "speed copy must use the actor diffuse and per-image opacity" );
	plan.stages[ 0 ].entityTint = true;
	plan.stages[ 0 ].tintMask	= true;
	materialFile_t masked;
	const char	  *splitImages[] = { "textures/test/mask.png", "textures/test/mask.png" };
	Check( WriteMaterial( emptySource, plan, "textures/test/mask", splitImages, 2, masked, settings, diagnostic ),
		   "split tint mask failed to write" );
	masked.bytes.Append( 0 );
	const char *speed = strstr( reinterpret_cast<const char *>( masked.bytes.Ptr( ) ), "textures/test/mask_speed" );
	Check(
		speed && strstr( speed, "alpha parm3\nmap \"textures/test/mask_tint.png\"" ) &&
			strstr( speed, "blend gl_src_alpha, gl_one\nrgb parm4\nalpha parm3\nmap \"textures/test/mask_fixed.png\"" ),
		"speed copy used tint mask as opacity or attenuated background twice" );
	plan.stages[ 0 ].entityTint = false;
	plan.stages[ 0 ].tintMask	= false;
	settings.actorImages = false;
	settings.actorFill = false;
	plan.sourceShader = 0;
	materialFile_t forged;
	Check( !WriteMaterial( emptySource, plan, "textures/test/forged", images, 2, forged, settings, diagnostic ) &&
			   forged.bytes.Num( ) == 0,
		   "implicit plan with forged authored provenance accepted" );
	const char *invalidImages[ 5 ] = { "../escape", "$lightmap", "$whiteimage", "_white", NULL };
	for ( int i = 0; i < 5; ++i ) {
		Check( !PlanImplicitMaterial( invalidImages[ i ], settings, plan, diagnostic ) && !plan.valid &&
				   diagnostic.error == MATERIAL_BAD_SOURCE,
			   "implicit image accepted an unsafe or placeholder name" );
	}
	settings.limits.memoryLimit = 1;
	Check( !PlanImplicitMaterial( "textures/test", settings, plan, diagnostic ) &&
			   diagnostic.error == MATERIAL_MEMORY_LIMIT,
		   "implicit plan exceeded memory budget" );
	settings			   = materialSettings_t( );
	settings.maximumStages = 0;
	Check( !PlanImplicitMaterial( "textures/test", settings, plan, diagnostic ) &&
			   diagnostic.error == MATERIAL_WORK_LIMIT,
		   "implicit plan exceeded stage budget" );
	settings				  = materialSettings_t( );
	settings.limits.cancelled = Cancel;
	Check( !PlanImplicitMaterial( "textures/test", settings, plan, diagnostic ) &&
			   diagnostic.error == MATERIAL_CANCELLED && plan.stages.Num( ) == 0,
		   "implicit plan ignored cancellation" );
	const unsigned char metadata[] =
		"textures/metadata {\nmaterial HollowMetal\nsurfaceparm metalsteps\n"
		"surfaceparm slick\nsurfaceparm nodamage\nsurfaceparm noimpact\nsurfaceparm nomarks\nsurfaceparm nosteps\n"
		"surfaceparm nonopaque\nsurfaceparm detail\nsurfaceparm nodlight\nq3map_nolightmap\nq3map_onlyvertexlighting\n"
		"{map textures/panel.tga}\n}";
	settings = materialSettings_t( );
	Check( source.Open( metadata, sizeof( metadata ) ) && PlanMaterial( source, 0, settings, plan, diagnostic ) &&
			   plan.sourceMaterial == 4 && plan.sourceMetalSteps && plan.surface.type == SURFACE_METAL &&
			   plan.surface.flags == 31 && plan.sourceNoLightmap && plan.sourceOnlyVertexLighting &&
			   plan.sourceNoDynamicLight && plan.sourceNonOpaque && plan.sourceDetail && !plan.translucent &&
			   !plan.noShadows && plan.stages[ 0 ].diffuse,
		   "authored metadata lost native feedback or changed coverage/light response" );
	materialFile_t typed;
	Check( WriteMaterial( source, plan, "textures/test/typed", images, 2, typed, settings, diagnostic ),
		   "typed material write failed" );
	typed.bytes.Append( 0 );
	const char *typedText = reinterpret_cast<const char *>( typed.bytes.Ptr( ) );
	Check( strstr( typedText, "metal\nslick\nnodamage\nnoimpact\nnoOverlays\nnosteps\n" ) != NULL &&
			   strstr( typedText, "blend diffusemap" ) != NULL && strstr( typedText, "noDynamicInteractions" ) == NULL,
		   "native feedback keywords or relighting policy incorrect" );
	const unsigned char repeatedMaterial[] =
		"textures/repeated {\nmaterial solidmetal\nq3map_material solidwood\n{map a.tga}\n}";
	Check( source.Open( repeatedMaterial, sizeof( repeatedMaterial ) ) &&
			   PlanMaterial( source, 0, settings, plan, diagnostic ) && plan.sourceMaterial == 1 &&
			   plan.surface.type == SURFACE_WOOD && !plan.sourceNoLightmap,
		   "material last-value rule or metadata reset failed" );
	const unsigned char badMaterial[] = "textures/bad {\nmaterial unknown_kind\n{map a.tga}\n}";
	Check( source.Open( badMaterial, sizeof( badMaterial ) ) &&
			   !PlanMaterial( source, 0, settings, plan, diagnostic ) && diagnostic.error == MATERIAL_UNSUPPORTED,
		   "unknown feedback material silently accepted" );
	const unsigned char badBake[] = "textures/bad {\nq3map_nolightmap 1\n{map a.tga}\n}";
	Check( source.Open( badBake, sizeof( badBake ) ) && !PlanMaterial( source, 0, settings, plan, diagnostic ) &&
			   diagnostic.error == MATERIAL_BAD_SOURCE,
		   "malformed bake flag silently accepted" );
	const unsigned char maskedModel[] = "models/test/preceding {{map earlier.tga}}\n"
										"models/test/masked {\nq3map_nolightmap\nq3map_onlyvertexlighting\n"
										"{map backing.tga blendFunc GL_ONE GL_ZERO}\n"
										"{map backing.tga blendFunc GL_ONE GL_ONE tcMod scroll 5 5}\n"
										"{map mask.tga alphaFunc GE128 rgbGen lightingDiffuse}\n}\n";
	Check( source.Open( maskedModel, sizeof( maskedModel ) ) && PlanMaterial( source, 1, settings, plan, diagnostic ) &&
			   plan.stages.Num( ) == 3 && !plan.nativeSpecular && !plan.translucent && !plan.stages[ 0 ].diffuse &&
			   plan.stages[ 1 ].blend == MATERIAL_ADD && plan.stages[ 2 ].blend == MATERIAL_OPAQUE &&
			   plan.stages[ 2 ].alphaTest == MATERIAL_ALPHA_GE128,
		   "animated backing and cutout model mask lost their source order" );
	const unsigned char fins[] =
		"models/test/fins {\nq3map_nolightmap\ncull disable\n"
		"{map models/test/fins blendFunc GL_ONE GL_ONE_MINUS_SRC_ALPHA rgbGen lightingDiffuse}\n}\n";
	Check( source.Open( fins, sizeof( fins ) ) && PlanMaterial( source, 0, settings, plan, diagnostic ) &&
			   plan.translucent && plan.noShadows && !plan.sourceOnlyVertexLighting && plan.stages.Num( ) == 1 &&
			   plan.stages[ 0 ].sourceFactor == FACTOR_ONE &&
			   plan.stages[ 0 ].destinationFactor == FACTOR_ONE_MINUS_SRC_ALPHA && !plan.stages[ 0 ].diffuse,
		   "single-stage humanoid fins lost premultiplied alpha" );
	const unsigned char vertexLitBlend[] =
		"models/test/enclosure\n{\nq3map_nolightmap\nq3map_onlyvertexlighting\n"
		"{map models/test/enclosure blendFunc GL_ONE GL_ONE_MINUS_SRC_ALPHA rgbGen lightingDiffuse}\n"
		"{map models/test/enclosure_glow blendFunc GL_ONE GL_ONE}\n}\n"
		"models/test/unflagged {{map a.tga blendFunc GL_ONE GL_ONE_MINUS_SRC_ALPHA rgbGen lightingDiffuse}}\n"
		"models/test/overlay {\nq3map_nolightmap\nq3map_onlyvertexlighting\n"
		"{map a.tga}\n{map b.tga blendFunc GL_ONE GL_ONE_MINUS_SRC_ALPHA rgbGen lightingDiffuse}\n}\n";
	Check( source.Open( vertexLitBlend, sizeof( vertexLitBlend ) ) &&
			   PlanMaterial( source, 0, settings, plan, diagnostic ) && plan.translucent && plan.noShadows &&
			   plan.sourceNoLightmap && plan.sourceOnlyVertexLighting && plan.stages.Num( ) == 2 &&
			   !plan.stages[ 0 ].diffuse && plan.stages[ 0 ].sourceLightingDiffuse &&
			   plan.stages[ 0 ].sourceFactor == FACTOR_ONE &&
			   plan.stages[ 0 ].destinationFactor == FACTOR_ONE_MINUS_SRC_ALPHA &&
			   plan.stages[ 1 ].blend == MATERIAL_ADD && plan.approximations >= 3,
		   "premultiplied vertex-lit enclosure or its additive overlay was rejected" );
	materialFile_t enclosure;
	Check( WriteMaterial( source, plan, "textures/test/enclosure", images, 2, enclosure, settings, diagnostic ),
		   "vertex-lit enclosure output failed" );
	enclosure.bytes.Append( 0 );
	const char *enclosureText = reinterpret_cast<const char *>( enclosure.bytes.Ptr( ) );
	Check( strstr( enclosureText, "blend gl_one, gl_one_minus_src_alpha" ) != NULL &&
			   strstr( enclosureText, "map \"textures/test/panel.tga\"" ) != NULL &&
			   strstr( enclosureText, "blend add" ) != NULL && strstr( enclosureText, "blend diffusemap" ) == NULL,
		   "vertex-lit enclosure lost authored alpha or additive overlay" );
	for ( int i = 1; i <= 2; ++i ) {
		Check( !PlanMaterial( source, i, settings, plan, diagnostic ) && diagnostic.error == MATERIAL_UNSUPPORTED,
			   "unflagged or secondary blended lightingDiffuse was accepted" );
	}
	const unsigned char crystal[] =
		"models/map_objects/kejim/crystals2 {\ncull disable\n"
		"{map gfx/effects/reflection blendFunc GL_ONE GL_ONE rgbGen identity tcGen environment tcMod scale 3 3}\n"
		"{map models/map_objects/kejim/crystals2 blendFunc GL_DST_COLOR GL_SRC_COLOR rgbGen identity}\n"
		"{map models/map_objects/kejim/crystals blendFunc GL_SRC_ALPHA GL_ONE_MINUS_SRC_ALPHA "
		"rgbGen identity alphaGen wave sin 0.2 0 0 0}\n}\n"
		"models/map_objects/test/crystals2 {\ncull disable\n"
		"{map gfx/effects/reflection blendFunc GL_ONE GL_ONE rgbGen identity tcGen environment tcMod scale 3 3}\n"
		"{map models/map_objects/kejim/crystals2 blendFunc GL_DST_COLOR GL_SRC_COLOR}\n"
		"{map models/map_objects/kejim/crystals blendFunc blend}\n}\n";
	Check( source.Open( crystal, sizeof( crystal ) ) && PlanMaterial( source, 0, settings, plan, diagnostic ) &&
			   plan.sourceCrystalReflectionUv && plan.translucent && plan.noShadows && plan.twoSided &&
			   plan.stages.Num( ) == 3 && plan.stages[ 2 ].alphaWave.kind == materialWave_t::SIN,
		   "crystal emitter did not preserve the translucent three-pass material" );
	const char *const crystalImages[] = { "textures/test/reflection.jpg", "textures/test/crystal2.tga",
										  "textures/test/crystal_overlay.tga" };
	materialFile_t	  crystalOutput;
	Check(
		WriteMaterial( source, plan, "textures/test/crystal2", crystalImages, 3, crystalOutput, settings, diagnostic ),
		"crystal emitter native material failed to write" );
	crystalOutput.bytes.Append( 0 );
	const char *crystalText = reinterpret_cast<const char *>( crystalOutput.bytes.Ptr( ) );
	const char *add			= strstr( crystalText, "blend add" );
	const char *multiply	= strstr( crystalText, "blend gl_dst_color, gl_src_color" );
	const char *alpha		= strstr( crystalText, "blend blend" );
	Check( add != NULL && multiply != NULL && alpha != NULL && add < multiply && multiply < alpha &&
			   strstr( crystalText, "scale 3, 3" ) != NULL && strstr( crystalText, "scaled mesh UVs" ) != NULL &&
			   strstr( crystalText, "map \"textures/test/crystal_overlay.tga\"" ) != NULL,
		   "crystal native blend order or explicit UV approximation changed" );
	Check( !PlanMaterial( source, 1, settings, plan, diagnostic ) && diagnostic.error == MATERIAL_UNSUPPORTED &&
			   !plan.sourceCrystalReflectionUv,
		   "crystal exception admitted an unrelated first-stage environment map" );
	const unsigned char effects[] =
		"textures/glass {\nsurfaceparm trans\n"
		"{map glass.tga blendFunc GL_ZERO GL_ONE_MINUS_SRC_COLOR}\n"
		"{map reflection.tga blendFunc add tcGen environment}\n{map border.tga blendFunc blend}\n}\n"
		"textures/floor {\n{map $lightmap}\n{map floor.tga blendFunc filter}\n"
		"{map reflection.tga blendFunc GL_SRC_ALPHA GL_ONE detail alphaGen const .25 tcGen environment}\n}\n"
		"textures/tint {{map tint.tga alphaGen const .5 rgbGen const ( .5 1 .25 ) blendFunc blend}}\n"
		"textures/reset {{map tint.tga rgbGen const (1 0 0) rgbGen identity alphaGen const .25 alphaGen identity}}\n"
		"textures/invalid {{map a.tga blendFunc gl_one gl_dst_color}}\n"
		"textures/badcolor {{map a.tga rgbGen const ( 1 nan 0 )}}\n"
		"textures/envonly {{map a.tga tcGen environment}}\n"
		"textures/kejim/newfloor_kej {\n{map $lightmap}\n{map floor.tga blendFunc filter}\n"
		"{map textures/kejim/env_newfloor_kej blendFunc GL_SRC_ALPHA GL_ONE detail alphaGen const .25 tcGen "
		"environment}\n}\n";
	Check( source.Open( effects, sizeof( effects ) ), "effects source invalid" );
	Check( PlanMaterial( source, 0, settings, plan, diagnostic ) && plan.translucent && plan.noShadows &&
			   plan.stages.Num( ) == 2 && plan.stages[ 0 ].blend == MATERIAL_CUSTOM && !plan.nativeSpecular &&
			   plan.nativeReflectionStage == 1 && !plan.nativeReflectionAlpha && plan.nativeReflectionGain == 1.0f,
		   "glass attenuation, border or native cubemap lost" );
	const char	  *glassImages[] = { images[ 0 ], images[ 1 ], "textures/test/cube" };
	materialFile_t glass;
	Check( WriteMaterial( source, plan, "textures/test/glass", glassImages, 3, glass, settings, diagnostic ),
		   "glass output failed" );
	glass.bytes.Append( 0 );
	const char *glassText = reinterpret_cast<const char *>( glass.bytes.Ptr( ) );
	Check( strstr( glassText, "blend gl_zero, gl_one_minus_src_color" ) && strstr( glassText, "translucent" ) &&
			   strstr( glassText, "texgen reflect" ) && !strstr( glassText, "blend specularmap" ),
		   "glass blend changed or fake environment draw survived" );
	Check( PlanMaterial( source, 1, settings, plan, diagnostic ) && !plan.translucent && plan.stages.Num( ) == 1 &&
			   plan.stages[ 0 ].diffuse && plan.nativeReflectionAlpha && plan.enabledDetailStages == 1 &&
			   plan.nativeReflectionGain == 63.0f / 255.0f,
		   "floor environment/detail conversion wrong" );
	Check( PlanMaterial( source, 2, settings, plan, diagnostic ) && plan.stages[ 0 ].constantRgb &&
			   plan.stages[ 0 ].constantAlpha && plan.stages[ 0 ].color[ 0 ] == 127.0f / 255.0f &&
			   plan.stages[ 0 ].color[ 2 ] == 63.0f / 255.0f && plan.stages[ 0 ].color[ 3 ] == 127.0f / 255.0f,
		   "constant channels or Raven byte quantization lost" );
	Check( PlanMaterial( source, 3, settings, plan, diagnostic ) && !plan.stages[ 0 ].constantRgb &&
			   !plan.stages[ 0 ].constantAlpha && plan.stages[ 0 ].color[ 0 ] == 1 && plan.stages[ 0 ].color[ 3 ] == 1,
		   "last color generator retained stale constants" );
	for ( int i = 4; i <= 6; ++i ) {
		Check( !PlanMaterial( source, i, settings, plan, diagnostic ) && !plan.valid,
			   "invalid blend/color or environment-only material accepted" );
	}
	Check( PlanMaterial( source, 7, settings, plan, diagnostic ) && plan.stages.Num( ) == 1 &&
			   plan.stages[ 0 ].diffuse && plan.replacedEnvironmentStages == 0 &&
			   strcmp( plan.nativeReflectionImage, "textures/kejim/env_newfloor_kej" ) == 0 &&
			   plan.nativeReflectionGain == 63.0f / 255.0f,
		   "Kejim floor did not retain its source reflection image and gain" );
	const char	  *floorImages[] = { "textures/test/floor.tga", "textures/test/cube" };
	materialFile_t floor;
	Check( WriteMaterial( source, plan, "textures/test/floor", floorImages, 2, floor, settings, diagnostic ),
		   "Kejim floor cubemap material did not export" );
	floor.bytes.Append( 0 );
	const char *floorText = reinterpret_cast<const char *>( floor.bytes.Ptr( ) );
	Check( strstr( floorText, "blend diffusemap" ) != NULL &&
			   strstr( floorText, "blend add\ntexgen reflect\ncubeMap \"textures/test/cube\"" ) != NULL &&
			   strstr( floorText, "blend specularmap" ) == NULL,
		   "Kejim floor cubemap stage replaced the lit base or retained the white specular approximation" );
	const unsigned char scepter[] =
		"models/map_objects/mp/mp_scepter {\nq3map_nolightmap\n"
		"{map models/weapons2/sith_scepter/sith_scepter blendFunc GL_ONE GL_ZERO rgbGen lightingDiffuse}\n"
		"{map textures/rift/env_crystal_red blendFunc GL_ONE GL_ONE glow tcGen environment}\n}\n"
		"models/test/unsupported {\n{map test rgbGen lightingDiffuse}\n"
		"{map reflection blendFunc blend glow tcGen environment}\n}\n";
	Check( source.Open( scepter, sizeof( scepter ) ) && PlanMaterial( source, 0, settings, plan, diagnostic ) &&
			   plan.stages.Num( ) == 1 && plan.stages[ 0 ].diffuse && plan.nativeReflectionStage == 1 &&
			   !strcmp( plan.nativeReflectionImage, "textures/rift/env_crystal_red" ) &&
			   plan.nativeReflectionGain == 1.0f && !plan.replacedEnvironmentStages && !plan.nativeSpecular,
		   "Siege scepter lost lit base or additive glow reflection" );
	materialFile_t scepterMaterial;
	Check(
		WriteMaterial( source, plan, "textures/test/scepter", floorImages, 2, scepterMaterial, settings, diagnostic ),
		"Siege scepter cubemap output failed" );
	scepterMaterial.bytes.Append( 0 );
	const char *scepterText = reinterpret_cast<const char *>( scepterMaterial.bytes.Ptr( ) );
	Check( strstr( scepterText, "blend diffusemap" ) &&
			   strstr( scepterText, "blend add\ntexgen reflect\ncubeMap \"textures/test/cube\"" ),
		   "Siege scepter did not render both passes" );
	Check( !PlanMaterial( source, 1, settings, plan, diagnostic ) && !plan.valid,
		   "Non-additive glow reflection was accepted" );
	const unsigned char crystalShells[] =
		"textures/rift/env_crystal_red {\nsurfaceparm nonopaque\nsurfaceparm forcefield\nq3map_nolightmap\n"
		"{map textures/rift/env_crystal_red blendFunc GL_ONE GL_ONE glow tcGen environment}\n}\n"
		"textures/rift/env_crystal_green {\nsurfaceparm nonopaque\nsurfaceparm forcefield\nq3map_nolightmap\n"
		"{map textures/rift/env_crystal_green blendFunc GL_ONE GL_ONE glow tcGen environment}\n}\n"
		"textures/rift/env_crystal_blue {\nsurfaceparm nonopaque\nsurfaceparm forcefield\nq3map_nolightmap\n"
		"{map textures/rift/env_crystal blendFunc GL_ONE GL_ONE glow tcGen environment}\n}\n"
		"textures/rift/env_crystal {\nsurfaceparm nonopaque\nsurfaceparm forcefield\nq3map_nolightmap\n"
		"{map textures/rift/env_crystal_2 blendFunc GL_ONE GL_ONE tcGen environment}\n}\n"
		"textures/korriban/env_crystal {\nsurfaceparm nonopaque\nq3map_nolightmap\n"
		"{map textures/korriban/env_crystal blendFunc GL_ONE GL_ONE tcGen environment}\n}\n"
		"textures/test/depth {\nsurfaceparm nonopaque\nq3map_nolightmap\n"
		"{map sample blendFunc add tcGen environment depthWrite}\n}\n";
	const char *const shellImages[] = { "textures/rift/env_crystal_red", "textures/rift/env_crystal_green",
										"textures/rift/env_crystal", "textures/rift/env_crystal_2",
										"textures/korriban/env_crystal" };
	Check( source.Open( crystalShells, sizeof( crystalShells ) ), "crystal shells invalid" );
	Check( !PlanMaterial( source, 5, settings, plan, diagnostic ),
		   "Depth-writing reflection became an additive shell" );
	for ( int i = 0; i < 5; ++i ) {
		Check( PlanMaterial( source, i, settings, plan, diagnostic ) && plan.translucent && plan.noShadows &&
				   plan.stages.Num( ) == 0 && plan.nativeReflectionStage == 0 &&
				   !strcmp( plan.nativeReflectionImage, shellImages[ i ] ),
			   "crystal did not retain its sole environment pass" );
		materialFile_t shell;
		Check( WriteMaterial( source, plan, "textures/test/shell", floorImages + 1, 1, shell, settings, diagnostic ),
			   "reflection-only output failed" );
		shell.bytes.Append( 0 );
		const char *shellText = reinterpret_cast<const char *>( shell.bytes.Ptr( ) );
		Check( strstr( shellText, "translucent" ) &&
				   strstr( shellText, "blend add\ntexgen reflect\ncubeMap \"textures/test/cube\"" ) &&
				   !strstr( shellText, "blend diffusemap" ) && !strstr( shellText, "blend gl_one, gl_zero" ),
			   "reflection-only material became opaque" );
	}
	const unsigned char grate[] = "textures/test/grate {\nq3map_nolightmap\n{map grate blendFunc GL_ONE GL_SRC_ALPHA "
								  "depthWrite rgbGen vertex tcMod scale 4 4}\n}";
	Check( source.Open( grate, sizeof( grate ) ) && PlanMaterial( source, 0, settings, plan, diagnostic ) &&
			   plan.stages[ 0 ].alphaTest == MATERIAL_ALPHA_LT128 && plan.stages[ 0 ].diffuse && !plan.translucent,
		   "depth-writing grate lost inverse coverage" );
	const unsigned char metal[] =
		"textures/test/metal {\n{map metal_env tcGen environment tcMod scale 0.25 0.25}\n"
		"{map metal blendFunc GL_ONE_MINUS_SRC_ALPHA GL_SRC_ALPHA}\n{map $lightmap blendFunc filter}\n}";
	Check( source.Open( metal, sizeof( metal ) ) && PlanMaterial( source, 0, settings, plan, diagnostic ) &&
			   plan.nativeReflectionStage == 0 && plan.reflectionScale[ 0 ] == 0.25f && !plan.translucent &&
			   plan.stages.Num( ) == 1 && !plan.stages[ 0 ].diffuse,
		   "masked reflection lost its opaque backing or UV scale" );
	const unsigned char securityGlass[] =
		"textures/tests/glass_security_border {\nsurfaceparm trans\n"
		"{map textures/tests/glass2 blendFunc GL_ZERO GL_ONE_MINUS_SRC_COLOR}\n"
		"{map textures/tests/glass2 blendFunc add tcGen environment}\n{map border.tga blendFunc blend}\n}";
	Check( source.Open( securityGlass, sizeof( securityGlass ) ) &&
			   PlanMaterial( source, 0, settings, plan, diagnostic ) && plan.nativeReflectionStage == 1 &&
			   plan.nativeReflectionGain == 1.0f && plan.stages.Num( ) == 2,
		   "security glass did not retain its full-strength environment stage" );
	const char	  *paneImages[] = { "textures/test/pane", "textures/test/border", "textures/test/reflection" };
	materialFile_t pane;
	Check( WriteMaterial( source, plan, "textures/test/security", paneImages, 3, pane, settings, diagnostic ),
		   "security glass export failed" );
	pane.bytes.Append( 0 );
	const char *paneText	= reinterpret_cast<const char *>( pane.bytes.Ptr( ) );
	const char *attenuation = strstr( paneText, "blend gl_zero, gl_one_minus_src_color" );
	const char *environment = strstr( paneText, "texgen reflect\ncubeMap" );
	const char *border		= strstr( paneText, "blend blend" );
	Check( strstr( paneText, "qer_editorimage \"textures/test/pane\"" ) && attenuation && environment && border &&
			   attenuation < environment && environment < border && !strstr( paneText, "blend specularmap" ),
		   "security glass stage order or lighting changed" );
	const unsigned char modifiedGlass[] = "textures/other/pane {\n{map base.tga}\n"
										  "{map env.tga blendFunc add tcGen environment tcMod scroll .1 0}\n}";
	Check( source.Open( modifiedGlass, sizeof( modifiedGlass ) ) &&
			   PlanMaterial( source, 0, settings, plan, diagnostic ) &&
			   !strcmp( plan.nativeReflectionImage, "env.tga" ) && plan.reflectionScroll[ 0 ] == 0.1f &&
			   plan.reflectionScroll[ 1 ] == 0.0f && plan.nativeReflectionStage == 1 &&
			   !plan.replacedEnvironmentStages && !plan.nativeSpecular,
		   "scrolling environment map lost its image or scroll rate" );
	const unsigned char numbers[] = "numbers { values +.25 -2e-1 1e128 nan 1e+ 0x1 1,2 . }";
	Check( source.Open( numbers, sizeof( numbers ) ), "numeric source invalid" );
	const int firstNumber = source.Directive( 0 )->firstToken + 1;
	float	  value		  = 99;
	Check( source.Number( firstNumber, value ) && value == .25f && source.Number( firstNumber + 1, value ) &&
			   value == -.2f,
		   "locale-independent decimal/exponent decoding failed" );
	for ( int i = 2; i < 8; ++i ) {
		value = 99;
		Check( !source.Number( firstNumber + i, value ) && value == 99, "bad number accepted or modified output" );
	}
	const unsigned char motions[] =
		"textures/motion {\nq3map_tesssize 64\n"
		"{map panel.tga tcMod scroll .25 -.5 tcMod scale 2 3 tcMod rotate 90 tcMod turb 0 .125 0 .25}\n}\n"
		"textures/overflow {{map a.tga tcMod scale 1 1 tcMod scale 1 1 tcMod scale 1 1 tcMod scale 1 1 tcMod scale 1 "
		"1}}\n"
		"textures/bad {{map a.tga tcMod scroll nan 0}}\n"
		"textures/shear {{map a.tga tcMod transform 1 0.5 0 1 0 0}}\n"
		"textures/badhint {\nq3map_tesssize -1\n{map a.tga}\n}\n"
		"textures/offset {{map a.tga tcMod transform 1 0 0 1 0.25 -0.5}}\n";
	Check( source.Open( motions, sizeof( motions ) ) && PlanMaterial( source, 0, settings, plan, diagnostic ) &&
			   plan.sourceTessellationSize == 64 && plan.stages[ 0 ].modifierCount == 4 &&
			   plan.stages[ 0 ].modifiers[ 0 ].kind == materialStage_t::UV_SCROLL &&
			   plan.stages[ 0 ].modifiers[ 3 ].kind == materialStage_t::UV_TURB,
		   "ordered UV modifiers or tessellation hint lost" );
	materialFile_t motion;
	Check( WriteMaterial( source, plan, "textures/test/motion", images, 2, motion, settings, diagnostic ),
		   "UV material write failed" );
	motion.bytes.Append( 0 );
	const char *motionText = reinterpret_cast<const char *>( motion.bytes.Ptr( ) );
	const char *turb	   = strstr( motionText, "sinTable[" );
	const char *rotate	   = strstr( motionText, "rotate time * -0.25" );
	const char *scale	   = strstr( motionText, "scale 2, 3" );
	const char *scroll	   = strstr( motionText, "scroll time * 0.25, time * -0.5" );
	Check( turb && rotate && scale && scroll && turb < rotate && rotate < scale && scale < scroll,
		   "native UV order or rotation handedness wrong" );
	for ( int i = 1; i < 5; ++i ) {
		Check( !PlanMaterial( source, i, settings, plan, diagnostic ) && !plan.valid,
			   "UV bound, invalid scalar, unsupported modifier or bad hint accepted" );
	}
	materialFile_t offset;
	Check( PlanMaterial( source, 5, settings, plan, diagnostic ) && plan.stages[ 0 ].modifierCount == 1 &&
			   plan.stages[ 0 ].modifiers[ 0 ].kind == materialStage_t::UV_TRANSLATE &&
			   WriteMaterial( source, plan, "textures/test/offset", images, 2, offset, settings, diagnostic ),
		   "identity UV transform with a fixed offset rejected" );
	offset.bytes.Append( 0 );
	Check( strstr( reinterpret_cast<const char *>( offset.bytes.Ptr( ) ), "translate 0.25, -0.5" ) != NULL,
		   "fixed UV transform changed its offset or gained time dependence" );
	const unsigned char stretching[] = "textures/stretch {{map a.tga tcMod stretch sin 0 .2 0 .3}}\n"
									   "textures/unsupported {{map a.tga tcMod stretch unsupported 1 1 0 1}}\n"
									   "textures/malformed {{map a.tga tcMod stretch sin 1 1 0}}\n"
									   "textures/invalid {{map a.tga tcMod stretch sin 1 nan 0 1}}\n";
	Check( source.Open( stretching, sizeof( stretching ) ) && PlanMaterial( source, 0, settings, plan, diagnostic ) &&
			   plan.stages[ 0 ].modifiers[ 0 ].kind == materialStage_t::UV_STRETCH &&
			   plan.stages[ 0 ].modifiers[ 0 ].values[ 1 ] == .2f,
		   "reciprocal sinusoidal stretch not retained" );
	materialFile_t stretchFile;
	Check( WriteMaterial( source, plan, "textures/test/stretch", images, 2, stretchFile, settings, diagnostic ),
		   "native stretch write failed" );
	stretchFile.bytes.Append( 0 );
	Check( strstr( reinterpret_cast<const char *>( stretchFile.bytes.Ptr( ) ), "centerScale 1 / (" ) != NULL &&
			   strstr( reinterpret_cast<const char *>( stretchFile.bytes.Ptr( ) ), "== 0 ) )" ) != NULL,
		   "native stretch centering or singular guard missing" );
	for ( int i = 1; i < 4; ++i ) {
		Check( !PlanMaterial( source, i, settings, plan, diagnostic ) && !plan.valid,
			   "unsupported or malformed stretch accepted" );
	}
	const unsigned char sharedStretch[] = "textures/triangle {{map a.tga tcMod stretch triangle 1 .1 0 .5}}\n"
										  "textures/square {{map a.tga tcMod stretch square 1 .1 0 .5}}\n"
										  "textures/saw {{map a.tga tcMod stretch sawtooth 1 .1 0 .5}}\n"
										  "textures/inverse {{map a.tga tcMod stretch inversesawtooth 1 .1 0 .5}}\n"
										  "textures/noise {{map a.tga tcMod stretch noise 1 .1 0 .5}}\n";
	Check( source.Open( sharedStretch, sizeof( sharedStretch ) ), "shared stretch source invalid" );
	for ( int i = 0; i < 5; ++i ) {
		Check( PlanMaterial( source, i, settings, plan, diagnostic ) &&
				   plan.stages[ 0 ].modifiers[ 0 ].wave != materialWave_t::NONE,
			   "shared stretch waveform rejected" );
		materialFile_t sharedFile;
		Check( WriteMaterial( source, plan, "textures/test/shared", images, 2, sharedFile, settings, diagnostic ),
			   "shared waveform stretch write failed" );
		sharedFile.bytes.Append( 0 );
		Check( strstr( reinterpret_cast<const char *>( sharedFile.bytes.Ptr( ) ), "_waveClamp" ) == NULL,
			   "stretch incorrectly clamped its raw wave" );
		plan.stages[ 0 ].modifiers[ 0 ].wave = materialWave_t::NONE;
		materialFile_t rejectedStretch;
		Check(
			!WriteMaterial( source, plan, "textures/test/shared", images, 2, rejectedStretch, settings, diagnostic ) &&
				rejectedStretch.bytes.Num( ) == 0,
			"missing mutable stretch waveform accepted" );
	}
	const unsigned char colorWaves[] =
		"textures/wave {{map a.tga rgbGen wave sin .5 .75 0 1 alphaGen wave sin .5 .5 -.25 1}}\n"
		"textures/noise {{map a.tga rgbGen wave noise 1 .5 0 10}}\n"
		"textures/reset {{map a.tga rgbGen wave sin 1 1 0 1 rgbGen const (.2 .3 .4) alphaGen wave sin 1 1 0 1 alphaGen "
		"identity}}\n"
		"textures/unsupported {{map a.tga rgbGen wave unsupported 1 1 0 1}}\n"
		"textures/missing {{map a.tga rgbGen wave sin 1 1 0}}\n"
		"textures/invalid {{map a.tga alphaGen wave sin 1 inf 0 1}}\n"
		"textures/bounded {{map a.tga rgbGen wave noise 1000001 1 0 1}}\n"
		"textures/environment {{map a.tga}{map b.tga blendFunc add tcGen environment rgbGen wave sin 1 1 0 1}}\n";
	Check( source.Open( colorWaves, sizeof( colorWaves ) ) && PlanMaterial( source, 0, settings, plan, diagnostic ) &&
			   plan.stages[ 0 ].rgbWave.kind == materialWave_t::SIN &&
			   plan.stages[ 0 ].alphaWave.kind == materialWave_t::SIN,
		   "independent RGB/alpha waves lost" );
	materialFile_t waveFile;
	Check( WriteMaterial( source, plan, "textures/test/wave", images, 2, waveFile, settings, diagnostic ),
		   "color wave write failed" );
	waveFile.bytes.Append( 0 );
	Check( strstr( reinterpret_cast<const char *>( waveFile.bytes.Ptr( ) ), "_waveClamp { clamp { 0, 1 } }" ) != NULL,
		   "wave clamping table missing" );
	Check( PlanMaterial( source, 1, settings, plan, diagnostic ) &&
			   plan.stages[ 0 ].rgbWave.kind == materialWave_t::NOISE,
		   "noise wave rejected" );
	materialFile_t noiseFile;
	materialFile_t repeatedNoise;
	Check( WriteMaterial( source, plan, "textures/test/noise", images, 2, noiseFile, settings, diagnostic ) &&
			   WriteMaterial( source, plan, "textures/test/noise", images, 2, repeatedNoise, settings, diagnostic ) &&
			   noiseFile.bytes.Num( ) == repeatedNoise.bytes.Num( ) &&
			   memcmp( noiseFile.bytes.Ptr( ), repeatedNoise.bytes.Ptr( ), noiseFile.bytes.Num( ) ) == 0,
		   "noise table export is nondeterministic" );
	plan.stages[ 0 ].rgbWave.values[ 2 ] = 2000000;
	materialFile_t invalidColorWave;
	Check( !WriteMaterial( source, plan, "textures/test/noise", images, 2, invalidColorWave, settings, diagnostic ) &&
			   invalidColorWave.bytes.Num( ) == 0,
		   "mutated invalid wave wrote output" );
	Check( PlanMaterial( source, 2, settings, plan, diagnostic ) && plan.stages[ 0 ].constantRgb &&
			   plan.stages[ 0 ].rgbWave.kind == materialWave_t::NONE &&
			   plan.stages[ 0 ].alphaWave.kind == materialWave_t::NONE,
		   "later generators did not replace wave state" );
	for ( int i = 3; i < 8; ++i ) {
		Check( !PlanMaterial( source, i, settings, plan, diagnostic ) && !plan.valid,
			   "unsupported or malformed color wave accepted" );
	}
	const unsigned char periodicWaves[] = "textures/square {{map a.tga rgbGen wave square .5 .5 0 1}}\n"
										  "textures/triangle {{map a.tga rgbGen wave triangle .5 .5 0 1}}\n"
										  "textures/saw {{map a.tga rgbGen wave sawtooth 0 1 0 1}}\n"
										  "textures/inverse {{map a.tga alphaGen wave inversesawtooth 0 1 .25 -1}}\n";
	Check( source.Open( periodicWaves, sizeof( periodicWaves ) ), "periodic wave source invalid" );
	for ( int i = 0; i < 4; ++i ) {
		Check( PlanMaterial( source, i, settings, plan, diagnostic ), "periodic wave rejected" );
		materialFile_t periodicFile;
		Check( WriteMaterial( source, plan, "textures/test/periodic", images, 2, periodicFile, settings, diagnostic ),
			   "periodic table write failed" );
		periodicFile.bytes.Append( 0 );
		Check( strstr( reinterpret_cast<const char *>( periodicFile.bytes.Ptr( ) ), "{ snap {" ) != NULL,
			   "periodic table lost discontinuities" );
	}
	const unsigned char randomWaves[] =
		"textures/random {{map a.tga rgbGen wave random .2 .7 1.4 1 alphaGen wave random .1 .8 17.5 .5}}\n"
		"textures/stretch {{map a.tga tcMod stretch random 1 .1 0 .5}}\n"
		"textures/bad {{map a.tga rgbGen wave random 1 1 0}}\n";
	Check( source.Open( randomWaves, sizeof( randomWaves ) ) && PlanMaterial( source, 0, settings, plan, diagnostic ) &&
			   plan.stages[ 0 ].rgbWave.kind == materialWave_t::RANDOM_STEP &&
			   plan.stages[ 0 ].alphaWave.values[ 3 ] == .5f,
		   "random thresholds not retained" );
	materialFile_t randomFile;
	Check( WriteMaterial( source, plan, "textures/test/random", images, 2, randomFile, settings, diagnostic ),
		   "random native write failed" );
	randomFile.bytes.Append( 0 );
	const char *randomText = reinterpret_cast<const char *>( randomFile.bytes.Ptr( ) );
	Check( strstr( randomText, "_waveRandom { snap {" ) != NULL && strstr( randomText, "time * 1000" ) != NULL &&
			   strstr( randomText, "<= 0.5" ) != NULL,
		   "random millisecond steps or threshold comparison lost" );
	Check( PlanMaterial( source, 1, settings, plan, diagnostic ) &&
			   plan.stages[ 0 ].modifiers[ 0 ].wave == materialWave_t::RANDOM_STEP,
		   "random raw stretch not supported" );
	Check( !PlanMaterial( source, 2, settings, plan, diagnostic ) && !plan.valid,
		   "malformed random waveform accepted" );
	const unsigned char videos[] =
		"textures/video { q3map_nolightmap\n{ videoMap VIDEO/Screen\nblendFunc GL_ONE GL_ONE } }\n"
		"textures/explicit {{ videoMap video/Screen.ROQ blendFunc add }}\n"
		"textures/conflict {{ videoMap video/screen map a.tga blendFunc add }}\n"
		"textures/traversal {{ videoMap video/../screen blendFunc add }}\n"
		"textures/nonroq {{ videoMap video/screen.png blendFunc add }}\n"
		"textures/nested {{ videoMap video/nested/screen blendFunc add }}\n"
		"textures/nonadditive {{ videoMap video/screen blendFunc blend }}\n"
		"textures/mixed {{ map a.tga }{ videoMap video/screen blendFunc add }}\n";
	Check( source.Open( videos, sizeof( videos ) ) && PlanMaterial( source, 0, settings, plan, diagnostic ) &&
			   plan.stages.Num( ) == 1 && plan.stages[ 0 ].video && plan.translucent && plan.noShadows &&
			   plan.sourceNoLightmap && MaterialImageCount( plan ) == 1 &&
			   strcmp( plan.stages[ 0 ].FrameImage( 0 ), "video/screen.roq" ) == 0,
		   "extensionless additive video did not become a typed RoQ dependency" );
	const char	  *videoPath[ 1 ] = { "video/jk2/material/screen.roq" };
	materialFile_t videoFile;
	Check( WriteMaterial( source, plan, "textures/test/video", videoPath, 1, videoFile, settings, diagnostic ),
		   "native looping video write failed" );
	videoFile.bytes.Append( 0 );
	Check( strstr( reinterpret_cast<const char *>( videoFile.bytes.Ptr( ) ),
				   "qer_editorimage \"textures/editor/gui.tga\"" ),
		   "video material needs a static editor image" );
	Check( strstr( reinterpret_cast<const char *>( videoFile.bytes.Ptr( ) ),
				   "blend add\nvideoMap loop \"video/jk2/material/screen.roq\"\n" ) != NULL,
		   "native material lost the additive looping video stage" );
	materialFile_t wrongVideo;
	Check( !WriteMaterial( source, plan, "textures/test/video", images, 1, wrongVideo, settings, diagnostic ) &&
			   wrongVideo.bytes.Num( ) == 0,
		   "video stage accepted a static image dependency" );
	Check( PlanMaterial( source, 1, settings, plan, diagnostic ) && plan.stages[ 0 ].video &&
			   strcmp( plan.stages[ 0 ].FrameImage( 0 ), "video/screen.roq" ) == 0,
		   "explicit RoQ suffix was not retained" );
	for ( int i = 2; i < 8; ++i ) {
		Check( !PlanMaterial( source, i, settings, plan, diagnostic ) && !plan.valid,
			   "unsupported video dependency or stage combination accepted" );
	}
	const unsigned char animations[] =
		"textures/once {\n{oneShotAnimMap 2 a.tga b.tga a.tga\nblendFunc add}\n}\n"
		"textures/loop {\n{animMap 2 a.tga b.tga a.tga}\n}\n"
		"textures/clamped {\n{clampAnimMap 0 a.tga b.tga}\n}\n"
		"textures/bad {\n{animMap -1 a.tga b.tga}\n}\n"
		"textures/missing {\n{oneShotAnimMap 1}\n}\n"
		"textures/conflict {\n{map a.tga\nanimMap 1 a.tga b.tga}\n}\n"
		"textures/helper {\n{animMap 1 $lightmap a.tga}\n}\n"
		"textures/environment {\n{map a.tga}\n{animMap 1 b.tga c.tga\nblendFunc add\ntcGen environment}\n}\n"
		"textures/replace {\n{map $lightmap}\n{map base.tga\nblendFunc filter}\n"
		"{animMap 1 a.tga b.tga c.tga d.tga e.tga\nblendFunc GL_ONE GL_ZERO}\n"
		"{map glow.tga\nblendFunc add}\n}\n";
	Check( source.Open( animations, sizeof( animations ) ) && PlanMaterial( source, 0, settings, plan, diagnostic ) &&
			   plan.stages[ 0 ].oneShot && plan.stages[ 0 ].frameCount == 3 && MaterialImageCount( plan ) == 3 &&
			   strcmp( plan.stages[ 0 ].FrameImage( 1 ), "b.tga" ) == 0 && plan.stages[ 0 ].FrameImage( 3 ) == NULL,
		   "animation frame dependencies lost" );
	const char	  *frames[ 3 ] = { "textures/a.tga", "textures/b.tga", "textures/a.tga" };
	materialFile_t animationFile;
	Check( WriteMaterial( source, plan, "textures/test/once", frames, 3, animationFile, settings, diagnostic ),
		   "one-shot native write failed" );
	animationFile.bytes.Append( 0 );
	const char *animationText = reinterpret_cast<const char *>( animationFile.bytes.Ptr( ) );
	Check( strstr( animationText, "parm8 == 0 && ( time * 2 < 1" ) != NULL &&
			   strstr( animationText, "parm8 == 0 && ( time * 2 >= 2" ) != NULL &&
			   strstr( animationText, "parm8 != 0 && parm9 >= 2" ) != NULL,
		   "one-shot first/last frame conditions wrong" );
	materialFile_t missingFrames;
	Check( !WriteMaterial( source, plan, "textures/test/once", frames, 2, missingFrames, settings, diagnostic ) &&
			   missingFrames.bytes.Num( ) == 0,
		   "short frame dependency array accessed" );
	Check( PlanMaterial( source, 1, settings, plan, diagnostic ) && !plan.stages[ 0 ].oneShot,
		   "loop animation not retained" );
	materialFile_t looping;
	Check( WriteMaterial( source, plan, "textures/test/loop", frames, 3, looping, settings, diagnostic ),
		   "native looping write failed" );
	looping.bytes.Append( 0 );
	Check( strstr( reinterpret_cast<const char *>( looping.bytes.Ptr( ) ), "_frames0 { snap { 0, 1, 2 } }" ) != NULL,
		   "loop clock missing" );
	Check( strstr( reinterpret_cast<const char *>( looping.bytes.Ptr( ) ), "parm9 % 3" ) != NULL,
		   "loop frame override missing" );
	Check( PlanMaterial( source, 2, settings, plan, diagnostic ) && plan.stages[ 0 ].clamp &&
			   plan.stages[ 0 ].frameRate == 0,
		   "clamped frozen animation lost" );
	for ( int i = 3; i < 8; ++i ) {
		Check( !PlanMaterial( source, i, settings, plan, diagnostic ) && !plan.valid,
			   "malformed or unsupported animated stage accepted" );
	}
	Check( PlanMaterial( source, 8, settings, plan, diagnostic ) && plan.stages.Num( ) == 2 &&
			   plan.stages[ 0 ].diffuse && plan.stages[ 0 ].frameCount == 5 &&
			   strcmp( plan.stages[ 0 ].FrameImage( 0 ), "a.tga" ) == 0 && plan.stages[ 1 ].blend == MATERIAL_ADD &&
			   MaterialImageCount( plan ) == 6,
		   "opaque replacement animation lost its frames or following glow" );
	const unsigned char turretGlow[] = "models/map_objects/imp_mine/turret_cannon_base {\n"
									   "{map body.tga rgbGen lightingDiffuse}\n"
									   "{animMap 2 glow.tga black.tga\nblendFunc add\nrgbGen wave sin .3 1 0 1.5}\n}\n";
	materialSettings_t	mode		 = settings;
	mode.entityModeFrames			 = true;
	const char *turretImages[]		 = { "textures/body.tga", "textures/glow.tga", "textures/black.tga" };
	Check( source.Open( turretGlow, sizeof( turretGlow ) ) && PlanMaterial( source, 0, mode, plan, diagnostic ),
		   "source turret glow planning failed" );
	materialFile_t turretFile;
	Check( WriteMaterial( source, plan, "textures/test/turret", turretImages, 3, turretFile, mode, diagnostic ),
		   "native entity-mode turret glow export failed" );
	turretFile.bytes.Append( 0 );
	const char *turretText = reinterpret_cast<const char *>( turretFile.bytes.Ptr( ) );
	const char *glowStage  = strstr( turretText, "if ( parm7 == 0 )\nblend add" );
	const char *offStage   = strstr( turretText, "if ( parm7 == 1 )\nblend add" );
	const char *glowImage  = glowStage != NULL ? strstr( glowStage, "textures/glow.tga" ) : NULL;
	Check( glowStage != NULL && offStage != NULL && glowStage < offStage &&
			   strstr( glowStage, "sinTable[ 0 + time * 1.5 ]" ) != NULL && glowImage != NULL && glowImage < offStage &&
			   strstr( offStage, "textures/black.tga" ) != NULL && strstr( turretText, "parm8" ) == NULL,
		   "turret glow must keep authored wave and select glow/black by entity mode only" );
	char boundedAnimation[ 8192 ];
	for ( int count = 32; count <= 33; ++count ) {
		int length = idStr::snPrintf( boundedAnimation, sizeof( boundedAnimation ), "textures/bounded {\n{animMap 1" );
		for ( int frame = 0; frame < count; ++frame ) {
			length +=
				idStr::snPrintf( boundedAnimation + length, int( sizeof( boundedAnimation ) ) - length, " f.tga" );
		}
		length += idStr::snPrintf( boundedAnimation + length, int( sizeof( boundedAnimation ) ) - length, "}\n}\n" );
		Check( source.Open( reinterpret_cast<const unsigned char *>( boundedAnimation ), length ),
			   "frame-bound source invalid" );
		const bool accepted = PlanMaterial( source, 0, settings, plan, diagnostic );
		Check( accepted == ( count == MAX_MATERIAL_FRAMES ), "animation frame bound ignored" );
	}
	for ( int stages = 4; stages <= 5; ++stages ) {
		int length = idStr::snPrintf( boundedAnimation, sizeof( boundedAnimation ), "textures/expanded {\n" );
		for ( int stage = 0; stage < stages; ++stage ) {
			length +=
				idStr::snPrintf( boundedAnimation + length, int( sizeof( boundedAnimation ) ) - length, "{animMap 1" );
			for ( int frame = 0; frame < MAX_MATERIAL_FRAMES; ++frame ) {
				length +=
					idStr::snPrintf( boundedAnimation + length, int( sizeof( boundedAnimation ) ) - length, " f.tga" );
			}
			length += idStr::snPrintf( boundedAnimation + length, int( sizeof( boundedAnimation ) ) - length,
									   "\nblendFunc add}\n" );
		}
		length += idStr::snPrintf( boundedAnimation + length, int( sizeof( boundedAnimation ) ) - length, "}\n" );
		Check( source.Open( reinterpret_cast<const unsigned char *>( boundedAnimation ), length ),
			   "expanded-bound source invalid" );
		const bool accepted = PlanMaterial( source, 0, settings, plan, diagnostic );
		Check( accepted == ( stages == 4 ) && ( !accepted || MaterialImageCount( plan ) == 128 ),
			   "expanded image-stage limit ignored" );
	}
	const unsigned char fogShaders[] =
		"textures/fog {\nsurfaceparm fog\nfogparms ( .5 .75 1 ) 4000\n}\n"
		"textures/badfog {\nsurfaceparm fog\nfogparms ( 0 0 1 ) -1\n}\n"
		"textures/blackfog {\nqer_nocarve\nsurfaceparm fog\nfogparms ( 0 0 0 ) 3072\n}\n"
		"textures/fogwater {\nsurfaceparm water\nsurfaceparm fog\nsurfaceparm trans\nsort seeThrough\n"
		"fogparms ( .32549 .635294 .0156863 ) 256\ndeformvertexes wave 100 sin 1 2 0 .25\n"
		"{ map a.tga blendFunc add rgbGen wave noise .5 .1 0 25 tcMod turb 1 .05 -1 .05 "
		"tcMod scroll .01 -.025 tcMod stretch noise 1 .01 0 .05 }\n"
		"{ map b.tga blendFunc add rgbGen wave sin .25 .1 .5 1 tcMod scroll .05 .05 "
		"tcMod turb 1 .1 1 .005 tcMod stretch noise 1 .01 0 .05 tcMod scale .5 .5 }\n"
		"{ map $lightmap blendFunc GL_DST_COLOR GL_SRC_COLOR }\n}\n";
	Check( source.Open( fogShaders, sizeof( fogShaders ) ) && PlanMaterial( source, 0, settings, plan, diagnostic ) &&
			   plan.sourceFog && plan.fogColor[ 0 ] == .5f && plan.fogColor[ 1 ] == .75f && plan.fogDepth == 4000 &&
			   plan.stages.Num( ) == 0,
		   "fog parameters lost" );
	materialFile_t fogOutput;
	Check( !WriteMaterial( source, plan, "textures/test/fog", images, 2, fogOutput, settings, diagnostic ) &&
			   fogOutput.bytes.Num( ) == 0,
		   "fog emitted as ordinary surface material" );
	Check( !PlanMaterial( source, 1, settings, plan, diagnostic ), "negative fog depth accepted" );
	Check( PlanMaterial( source, 2, settings, plan, diagnostic ) && plan.sourceFog && plan.fogDepth == 3072 &&
			   plan.editorOnlyLines == 1 && plan.stages.Num( ) == 0,
		   "editor no-carve flag blocked a valid fog volume" );
	Check( PlanMaterial( source, 3, settings, plan, diagnostic ) && plan.sourceFog && plan.sourceWater &&
			   plan.fogColor[ 1 ] == .635294f && plan.fogDepth == 256 && plan.sourceWaveDeform && plan.translucent &&
			   plan.stages.Num( ) == 2 && plan.excludedLightmapStages == 1 && plan.noShadows && plan.nonSolid,
		   "fog volume metadata or drawable liquid stages lost" );
	materialFile_t fogWater;
	Check( WriteMaterial( source, plan, "textures/test/fogwater", images, 2, fogWater, settings, diagnostic ),
		   "fog-water surface material did not export" );
	fogWater.bytes.Append( 0 );
	const char *fogWaterText = reinterpret_cast<const char *>( fogWater.bytes.Ptr( ) );
	Check( strstr( fogWaterText, "\nwater\n" ) != NULL && strstr( fogWaterText, "deform expand" ) != NULL &&
			   strstr( fogWaterText, "fogLight" ) == NULL,
		   "fog-water surface did not retain its draw behavior separately from the volume" );
	const unsigned char spriteShader[] =
		"textures/sprite {\ndeformVertexes autoSprite\n{map a.tga blendFunc add alphaFunc GE128}\n}\n";
	Check( source.Open( spriteShader, sizeof( spriteShader ) ) &&
			   PlanMaterial( source, 0, settings, plan, diagnostic ) && plan.sourceSprite && plan.noShadows &&
			   !plan.nativeSpecular && !plan.stages[ 0 ].diffuse,
		   "sprite stage lost ambient blend" );
	materialFile_t spriteOutput;
	Check( WriteMaterial( source, plan, "textures/test/sprite", images, 2, spriteOutput, settings, diagnostic ),
		   "sprite native material write failed" );
	spriteOutput.bytes.Append( 0 );
	Check( strstr( reinterpret_cast<const char *>( spriteOutput.bytes.Ptr( ) ), "discrete\ndeform sprite" ) != NULL,
		   "native discrete sprite deformation missing" );
	const unsigned char terrainShader[] =
		"textures/terrain {\nq3map_lightmapaxis z\nq3map_tcGen ivector ( 256 0 0 ) ( 0 256 0 )\n"
		"{\nmap a.tga\n}\n{\nmap $lightmap\nblendFunc GL_DST_COLOR GL_ZERO\ntcGen lightmap\n}\n}\n";
	Check( source.Open( terrainShader, sizeof( terrainShader ) ) &&
			   PlanMaterial( source, 0, settings, plan, diagnostic ) && plan.stages.Num( ) == 1 &&
			   plan.stages[ 0 ].diffuse && !plan.stages[ 0 ].modifierCount && plan.excludedLightmapStages == 1,
		   "terrain must retain baked coordinates without a second projection" );
	const unsigned char layeredTerrain[] =
		"textures/rock {\nq3map_nonplanar\nq3map_tcGen ivector ( 256 0 0 ) ( 0 256 0 )\n"
		"{\nmap a.tga\n}\n{\nmap b.tga\nblendFunc GL_SRC_ALPHA GL_ONE_MINUS_SRC_ALPHA\nalphaGen vertex\n}\n"
		"{\nmap $lightmap\nblendFunc GL_DST_COLOR GL_ZERO\ntcGen lightmap\n}\n}\n";
	Check( source.Open( layeredTerrain, sizeof( layeredTerrain ) ) &&
			   !PlanMaterial( source, 0, settings, plan, diagnostic ),
		   "terrain requires weight export" );
	settings.brushBlendWeights = true;
	Check( PlanMaterial( source, 0, settings, plan, diagnostic ) && plan.terrainBlend && plan.stages.Num( ) == 2 &&
			   plan.stages[ 0 ].inverseVertexColor && plan.stages[ 1 ].vertexColor && plan.stages[ 1 ].diffuse,
		   "terrain alpha did not select complementary diffuse layers" );
	materialFile_t layers;
	Check( WriteMaterial( source, plan, "textures/test/terrain", images, 2, layers, settings, diagnostic ),
		   "terrain material export failed" );
	layers.bytes.Append( 0 );
	const char *terrainText = reinterpret_cast<const char *>( layers.bytes.Ptr( ) );
	Check( strstr( terrainText, "inverseVertexColor" ) && strstr( terrainText, "\nvertexColor\n" ),
		   "terrain material lost blend weights" );
	const unsigned char snowBlend[] =
		"textures/test/snow {\nq3map_material snow\nq3map_texturesize 512 512\nq3map_tcGen ivector ( 512 0 0 ) ( 0 512 "
		"0 )\n"
		"{ map a rgbGen vertex alphaGen vertex }\n"
		"{ map b rgbGen vertex alphaGen vertex blendFunc GL_SRC_ALPHA GL_ONE_MINUS_SRC_ALPHA }\n}";
	Check( source.Open( snowBlend, sizeof( snowBlend ) ) && PlanMaterial( source, 0, settings, plan, diagnostic ) &&
			   plan.terrainBlend && plan.stages.Num( ) == 2 && !plan.stages[ 0 ].vertexColor &&
			   plan.stages[ 0 ].inverseVertexColor && plan.stages[ 1 ].vertexColor && plan.stages[ 1 ].diffuse,
		   "Projected terrain without a lightmap lost complementary vertex weights" );
	settings.vertexColorIsWhite = true;
	materialFile_t snowLayers;
	Check( WriteMaterial( source, plan, "textures/test/snow", images, 2, snowLayers, settings, diagnostic ),
		   "projected snow material export failed" );
	settings.vertexColorIsWhite = false;
	snowLayers.bytes.Append( 0 );
	const char *snowText  = reinterpret_cast<const char *>( snowLayers.bytes.Ptr( ) );
	const char *lower	  = strstr( snowText, "bumpmap _flat\n{\nblend diffusemap\ninverseVertexColor\n" );
	const char *lowerSpec = lower ? strstr( lower, "blend specularmap\ninverseVertexColor\n" ) : NULL;
	const char *upper	  = lowerSpec ? strstr( lowerSpec, "bumpmap _flat\n{\nblend diffusemap\nvertexColor\n" ) : NULL;
	Check( strstr( snowText, "pbrProfile soil\n" ) && upper && strstr( upper, "blend specularmap\nvertexColor\n" ),
		   "snow interaction groups must weight diffuse and specular identically" );
	const unsigned char singleSnow[] =
		"textures/test/plain {\nq3map_texturesize 512 512\nq3map_tcGen ivector ( 512 0 0 ) ( 0 512 0 )\n"
		"{ map a rgbGen vertex alphaGen vertex }\n}";
	Check( source.Open( singleSnow, sizeof( singleSnow ) ) && PlanMaterial( source, 0, settings, plan, diagnostic ) &&
			   !plan.terrainBlend && !plan.stages[ 0 ].vertexColor && !plan.stages[ 0 ].inverseVertexColor,
		   "Single-layer terrain applied the neighboring blend mask to its diffuse lighting" );
	const unsigned char litBrush[] =
		"textures/stone {\nq3map_nolightmap\n{\nmap a.tga\nrgbGen vertex\n}\n}\n"
		"textures/paint {\nq3map_nolightmap\n{\nmap a.tga\nrgbGen exactVertex\n}\n}\n"
		"textures/obsidian {\nq3map_nolightmap\n{map a.tga rgbGen vertex}\n"
		"{map textures/byss/env_large_floor2 blendFunc GL_SRC_ALPHA GL_ONE alphaGen const .25 tcGen environment}\n}\n";
	Check( source.Open( litBrush, sizeof( litBrush ) ), "lit brush source" );
	Check( PlanMaterial( source, 0, settings, plan, diagnostic ), "lit brush plan" );
	Check( plan.stages[ 0 ].diffuse && !plan.stages[ 0 ].vertexColor,
		   "brush diffuse stage retained baked vertex lighting" );
	Check( PlanMaterial( source, 1, settings, plan, diagnostic ) && plan.stages[ 0 ].vertexColor,
		   "brush lost explicit vertex colors" );
	Check( PlanMaterial( source, 2, settings, plan, diagnostic ) && plan.stages[ 0 ].diffuse &&
			   !plan.stages[ 0 ].vertexColor && !strcmp( plan.nativeReflectionImage, "textures/byss/env_large_floor2" ),
		   "temple brush must retain its reflection over a natively lit base" );
	settings.brushBlendWeights = false;
	Check( PlanMaterial( source, 0, settings, plan, diagnostic ) && plan.stages[ 0 ].vertexColor,
		   "mesh lost its vertex lighting" );
	const unsigned char backdrop[] = "textures/forest {\nq3map_nolightmap\nq3map_onlyvertexlighting\n"
									 "{map a.tga blendFunc GL_SRC_ALPHA GL_ONE_MINUS_SRC_ALPHA rgbGen vertex}\n}\n";
	materialSettings_t	forestSettings;
	const float			light[ 3 ]	 = { 0.3f, 0.4f, 0.5f };
	forestSettings.brushBlendWeights = true;
	forestSettings.brushVertexLight	 = light;
	Check( source.Open( backdrop, sizeof( backdrop ) ) && PlanMaterial( source, 0, forestSettings, plan, diagnostic ) &&
			   plan.stages[ 0 ].vertexColor,
		   "variable backdrop alpha lost" );
	forestSettings.vertexAlphaIsOpaque = true;
	Check( PlanMaterial( source, 0, forestSettings, plan, diagnostic ) && plan.translucent &&
			   plan.stages[ 0 ].blend == MATERIAL_ALPHA && !plan.stages[ 0 ].vertexColor &&
			   plan.stages[ 0 ].constantRgb && !plan.stages[ 0 ].constantAlpha &&
			   memcmp( plan.stages[ 0 ].color, light, sizeof( light ) ) == 0,
		   "opaque vertex alpha must leave backdrop texture coverage intact" );
	const unsigned char plantDecal[] =
		"textures/test/plants {\nsurfaceparm noimpact\nsurfaceparm nomarks\nsurfaceparm trans\n"
		"polygonOffset\nq3map_nolightmap\nq3map_alphashadow\nq3map_onlyvertexlighting\n"
		"{ map plants\nblendFunc GL_SRC_ALPHA GL_ONE_MINUS_SRC_ALPHA\nrgbGen vertex\n}\n"
		"{ map plants\nblendFunc GL_SRC_ALPHA GL_ONE\ndetail\nalphaGen lightingSpecular\n}\n}\n";
	const char	  *plantImages[] = { "textures/test/plants.tga", "textures/test/plants.tga" };
	materialFile_t plantOutput;
	forestSettings.vertexAlphaIsOpaque = false;
	Check( source.Open( plantDecal, sizeof( plantDecal ) ) &&
			   PlanMaterial( source, 0, forestSettings, plan, diagnostic ) && plan.translucent &&
			   plan.stages.Num( ) == 2 && !plan.nativeSpecular &&
			   WriteMaterial( source, plan, "textures/test/plants", plantImages, 2, plantOutput, forestSettings,
							  diagnostic ),
		   "vertex-lit ground decal was rejected" );
	plantOutput.bytes.Append( 0 );
	const char *plantText = reinterpret_cast<const char *>( plantOutput.bytes.Ptr( ) );
	Check( strstr( plantText, "polygonOffset 1\n" ) && strstr( plantText, "blend blend\nvertexColor\n" ) &&
			   strstr( plantText, "blend specularmap\nmap \"textures/test/plants.tga\"" ) &&
			   !strstr( plantText, "forceOpaque" ),
		   "ground decal lost its vertex alpha, offset or highlight" );
	forestSettings.vertexAlphaIsOpaque = true;
	Check( PlanMaterial( source, 0, forestSettings, plan, diagnostic ) && !plan.stages[ 0 ].vertexColor &&
			   plan.stages[ 0 ].constantRgb && plan.stages[ 0 ].color[ 1 ] == light[ 1 ],
		   "ground decal lost brush lighting despite opaque vertex alpha" );
	const unsigned char badProjection[] =
		"textures/invalid {\nq3map_tcGen ivector ( 0 0 0 ) ( 0 256 0 )\n{map a.tga}\n}\n";
	Check( source.Open( badProjection, sizeof( badProjection ) ) &&
			   !PlanMaterial( source, 0, settings, plan, diagnostic ),
		   "invalid terrain projection accepted" );
	const unsigned char chainShader[] = "textures/chain {\ncull twosided\ndeformVertexes autoSprite2\n"
										"{\nmap a.tga\nalphaFunc GE128\ndepthWrite\n}\n"
										"{\nmap $lightmap\nblendFunc GL_DST_COLOR GL_ZERO\ndepthFunc equal\n}\n}\n";
	Check( source.Open( chainShader, sizeof( chainShader ) ) && PlanMaterial( source, 0, settings, plan, diagnostic ) &&
			   plan.sourceTube && plan.twoSided && plan.stages.Num( ) == 1 && plan.stages[ 0 ].diffuse &&
			   plan.stages[ 0 ].alphaTest == MATERIAL_ALPHA_GE128,
		   "axial sprite cutout lost" );
	materialFile_t chainOutput;
	Check( WriteMaterial( source, plan, "textures/test/chain", images, 2, chainOutput, settings, diagnostic ),
		   "axial sprite native material write failed" );
	chainOutput.bytes.Append( 0 );
	Check( strstr( reinterpret_cast<const char *>( chainOutput.bytes.Ptr( ) ), "discrete\ndeform tube" ) != NULL,
		   "axial sprite must pivot on its long axis" );
	const unsigned char lampShader[] =
		"textures/imp_mine/light {\ndeformVertexes autoSprite\n"
		"{\nmap textures/imp_mine/light\nalphaFunc GE128\nblendFunc GL_ONE GL_ONE_MINUS_SRC_COLOR\n}\n}\n";
	Check( source.Open( lampShader, sizeof( lampShader ) ) && PlanMaterial( source, 0, settings, plan, diagnostic ) &&
			   plan.sourceSprite && plan.translucent && plan.stages[ 0 ].alphaTest == MATERIAL_ALPHA_NONE &&
			   plan.stages[ 0 ].destinationFactor == FACTOR_ONE_MINUS_SRC_COLOR,
		   "mine-lamp sprite kept a depth-writing alpha test or lost its screen blend" );
	const unsigned char fluids[] =
		"textures/force {\nsurfaceparm forcefield\n{map a.tga}\n}\n"
		"textures/water {\nsurfaceparm water\nq3map_novertexshadows\nsort seeThrough\n"
		"deformvertexes wave 100 sin 0 1 0 1\n{map $lightmap}\n{map a.tga blendFunc filter}\n}\n"
		"textures/badwave {\ndeformvertexes wave 100 sin 0 nan 0 1\n{map a.tga}\n}\n"
		"textures/duplicate {\ndeformvertexes wave 100 sin 0 1 0 1\n"
		"deformvertexes wave 100 sin 0 1 0 1\n{map a.tga}\n}\n"
		"textures/unsupportedwave {\ndeformvertexes wave 100 noise 0 1 0 1\n{map a.tga}\n}\n"
		"textures/clipfield {\nsurfaceparm nomarks\nsurfaceparm nonsolid\nsurfaceparm playerclip\n"
		"surfaceparm shotclip\nsurfaceparm forcefield\nsurfaceparm trans\nq3map_nolightmap\n"
		"{map a.tga blendFunc add rgbGen wave sin .65 .35 0 .2 tcMod scroll -1 2}\n"
		"{map b.tga blendFunc add tcMod scroll 2 1}\n}";
	Check( source.Open( fluids, sizeof( fluids ) ) && PlanMaterial( source, 0, settings, plan, diagnostic ) &&
			   plan.sourceForcefield && !plan.sourceWater && !plan.nonSolid && !plan.noShadows,
		   "forcefield intent changed collision or shadows" );
	Check( PlanMaterial( source, 1, settings, plan, diagnostic ) && plan.sourceWater && plan.nonSolid &&
			   plan.sourceNoVertexShadows && plan.sourceSeeThroughSort && plan.sourceWaveDeform &&
			   plan.sourceWaveSpread == 100 && plan.sourceWave[ 1 ] == 1 && !plan.noShadows,
		   "water intent, temporal wave or baked-shadow policy lost" );
	materialFile_t water;
	Check( WriteMaterial( source, plan, "textures/test/water", images, 2, water, settings, diagnostic ),
		   "water material write failed" );
	water.bytes.Append( 0 );
	const char *waterText = reinterpret_cast<const char *>( water.bytes.Ptr( ) );
	Check( strstr( waterText, "\nwater\n" ) && strstr( waterText, "sort medium\n" ) &&
			   strstr( waterText, "deform expand ( 0 + 1 * sinTable[ 0 + time * 1 ] )" ) &&
			   strstr( waterText, "nonsolid\n" ) && !strstr( waterText, "noShadows\n" ),
		   "native water/deform/sort emission changed" );
	plan.sourceWave[ 1 ] = 1000001;
	materialFile_t invalidWave;
	Check( !WriteMaterial( source, plan, "textures/test/bad", images, 2, invalidWave, settings, diagnostic ) &&
			   invalidWave.bytes.Num( ) == 0,
		   "invalid mutable wave emitted partial data" );
	for ( int i = 2; i < 5; ++i ) {
		Check( !PlanMaterial( source, i, settings, plan, diagnostic ) && !plan.valid,
			   "malformed, duplicate or unsupported deformation accepted" );
	}
	Check( PlanMaterial( source, 5, settings, plan, diagnostic ) && plan.sourceForcefield && plan.nonSolid &&
			   plan.noMarks && plan.translucent && plan.noShadows && plan.stages.Num( ) == 2 &&
			   plan.stages[ 0 ].blend == MATERIAL_ADD && plan.stages[ 1 ].blend == MATERIAL_ADD,
		   "forcefield clip metadata blocked or changed the additive draw stages" );
	materialFile_t field;
	Check( WriteMaterial( source, plan, "textures/test/clipfield", images, 2, field, settings, diagnostic ),
		   "forcefield material write failed" );
	field.bytes.Append( 0 );
	Check( strstr( reinterpret_cast<const char *>( field.bytes.Ptr( ) ), "qer_editorimage" ),
		   "additive field has no editor preview" );
	Check( strstr( reinterpret_cast<const char *>( field.bytes.Ptr( ) ), "\nbounce\n" ),
		   "forcefield material omitted its projectile reflection flag" );
	Check( PlanMaterial( source, 0, settings, plan, diagnostic ) && !plan.sourceWaveDeform && !plan.sourceWater &&
			   !plan.sourceSeeThroughSort && !plan.sourceNoVertexShadows,
		   "material source policies leaked between plans" );
	const unsigned char entityTranslate[] =
		"textures/entitytranslate {\n{ map a.tga tcMod rotate 1 tcMod scroll .3 .4 tcMod entityTranslate }\n"
		"{ map b.tga blendFunc GL_ONE GL_SRC_ALPHA }\n}\n";
	Check( source.Open( entityTranslate, sizeof( entityTranslate ) ) &&
			   !PlanMaterial( source, 0, settings, plan, diagnostic ),
		   "entity UV translation without an authorized zero-offset context was accepted" );
	materialSettings_t bspMaterial			  = settings;
	bspMaterial.assumeZeroEntityTextureOffset = true;
	Check( PlanMaterial( source, 0, bspMaterial, plan, diagnostic ) && plan.approximations == 3 &&
			   plan.stages.Num( ) == 2 && plan.stages[ 0 ].modifierCount == 3 &&
			   plan.stages[ 0 ].modifiers[ 2 ].kind == materialStage_t::UV_SCROLL &&
			   plan.stages[ 0 ].modifiers[ 2 ].values[ 0 ] == 0 && plan.stages[ 0 ].modifiers[ 2 ].values[ 1 ] == 0,
		   "BSP zero-offset entity translation lost its source order or approximation receipt" );
	materialFile_t staticTranslate;
	Check( WriteMaterial( source, plan, "textures/test/entitytranslate", images, 2, staticTranslate, bspMaterial,
						  diagnostic ),
		   "BSP entity translation material write failed" );
	staticTranslate.bytes.Append( 0 );
	Check( strstr( reinterpret_cast<const char *>( staticTranslate.bytes.Ptr( ) ), "scroll time * 0, time * 0" ),
		   "BSP entity translation wrote a nonidentity offset" );
	const unsigned char belt[] = "textures/belt {\n{ map $lightmap tcMod entityTranslate }\n"
								 "{ map a.tga blendFunc GL_DST_COLOR GL_ZERO tcMod scroll 0 3 }\n}\n";
	materialSettings_t	mover  = bspMaterial;
	mover.entityShaderClock	   = true;
	materialFile_t conveyor;
	Check( source.Open( belt, sizeof( belt ) ) && PlanMaterial( source, 0, mover, plan, diagnostic ) &&
			   WriteMaterial( source, plan, "textures/test/belt", images, 1, conveyor, mover, diagnostic ),
		   "conveyor clock conversion" );
	conveyor.bytes.Append( 0 );
	Check( strstr( reinterpret_cast<const char *>( conveyor.bytes.Ptr( ) ),
				   "scroll ( time * ( parm11 == 0 ) ) * 0, ( time * ( parm11 == 0 ) ) * 3" ),
		   "conveyor UV motion ignores shader clock" );
	const unsigned char receiverStages[] =
		"test/receiver {\n{ map terrain }\n"
		"{ map grass\nsurfaceSprites vertical 8 16 30 200\nssFademax 600\nssFadeScale 2\n"
		"ssVariance 1 2\nssWind .2\nalphaFunc GE192\nblendFunc blend\nrgbGen vertex\n}\n"
		"{ clampmap bubbles\nalphaFunc GE192\nsurfaceSprites effect 1 .5 48 300\nssFaceup\nssFXDuration 800\n"
		"ssFXGrow 2 3\nssFXAlphaRange .75 0\nssFXWeather\nblendFunc add\ndetail\n}\n}\n"
		"test/negative {\n{ map terrain }\n{ map grass\nsurfaceSprites oriented -2 2 30 200\n}\n}\n"
		"test/orphan {\n{ map terrain }\n{ map grass\nssWind .4\n}\n}\n"
		"test/unknown {\n{ map terrain }\n{ map grass\nsurfaceSprites vertical 2 2 30 200\nssMissing 7\n}\n}\n"
		"test/spriteonly {\n{ map grass\nsurfaceSprites oriented 2 2 30 200\n}\n}\n"
		"test/nativecutoff {\nsurfaceparm nonopaque\nsurfaceparm trans\ncull twosided\n"
		"{ map grate alphaFunc GE192 blendFunc GL_ONE GL_ZERO depthWrite rgbGen identity }\n"
		"{ map $lightmap blendFunc GL_DST_COLOR GL_ZERO depthFunc equal }\n}\n"
		"test/dunes {\nq3map_nolightmap\nq3map_onlyvertexlighting\n{ map sand rgbGen vertex }\n"
		"{ clampmap shrub\nsurfaceSprites flattened 20 32 200 1200\nssVariance 0.4 1.5\nssWind 0.75\n"
		"alphaFunc GE192\nblendFunc blend\ndepthWrite\nrgbGen vertex\n}\n}\n";
	Check( source.Open( receiverStages, sizeof( receiverStages ) ) &&
			   PlanMaterial( source, 0, settings, plan, diagnostic ) && plan.stages.Num( ) == 1 &&
			   MaterialImageCount( plan ) == 1 && plan.excludedSurfaceSpriteStages == 2 &&
			   strcmp( plan.stages[ 0 ].image, "terrain" ) == 0,
		   "surface sprite stages replaced their native receiver or became image dependencies" );
	materialFile_t receiverOutput;
	Check( WriteMaterial( source, plan, "textures/test/receiver", images, 1, receiverOutput, settings, diagnostic ),
		   "surface sprite receiver write failed" );
	receiverOutput.bytes.Append( 0 );
	Check( strstr( reinterpret_cast<const char *>( receiverOutput.bytes.Ptr( ) ),
				   "Omitted Raven surface sprite stages: 2" ) != NULL,
		   "surface sprite receiver omitted its limitation" );
	for ( int i = 1; i < 5; ++i ) {
		Check( !PlanMaterial( source, i, settings, plan, diagnostic ) && !plan.valid,
			   "malformed surface sprite stage or missing receiver was accepted" );
	}
	materialFile_t grate192;
	Check( PlanMaterial( source, 5, settings, plan, diagnostic ) &&
			   WriteMaterial( source, plan, "textures/test/grate", images, 1, grate192, settings, diagnostic ),
		   "native grate cutoff rejected" );
	grate192.bytes.Append( 0 );
	Check( strstr( reinterpret_cast<const char *>( grate192.bytes.Ptr( ) ), "alphaTest 0.75\n" ),
		   "native grate lost the GE192 threshold" );
	Check( PlanMaterial( source, 6, settings, plan, diagnostic ) && plan.excludedSurfaceSpriteStages == 1 &&
			   plan.stages.Num( ) == 1,
		   "flattened sprites replaced the receiver" );
	const unsigned char retailCompatibility[] =
		"test/lava {\nsurfaceparm lava\nsort opaque\nq3map_flare gfx/fx/flare\n{ map a }\n}\n"
		"test/replace {\n{ map a blendFunc add }\n{ map b blendFunc GL_ONE GL_ZERO }\n}\n"
		"test/neutral {\n{ map $lightmap }\n}\n"
		"test/constantalpha {\n{ map water rgbGen exactVertex alphaGen const .5 blendFunc blend }\n}\n"
		"test/unusedspecular {\n{ map $lightmap }\n{ map a blendFunc filter alphaGen lightingSpecular }\n}\n"
		"test/activespecular {\n{ map $lightmap }\n{ map a blendFunc blend alphaGen lightingSpecular }\n}\n"
		"test/slime {\nsurfaceparm slime\n{ map a }\n}\n";
	Check( source.Open( retailCompatibility, sizeof( retailCompatibility ) ) &&
			   PlanMaterial( source, 0, settings, plan, diagnostic ) && plan.sourceLava && plan.sourceOpaqueSort &&
			   strcmp( plan.sourceFlare, "gfx/fx/flare" ) == 0,
		   "retail lava, opaque sort or flare metadata rejected" );
	materialFile_t lavaOutput;
	Check( WriteMaterial( source, plan, "textures/test/lava", images, 1, lavaOutput, settings, diagnostic ),
		   "lava material write failed" );
	lavaOutput.bytes.Append( 0 );
	const char *lavaText = reinterpret_cast<const char *>( lavaOutput.bytes.Ptr( ) );
	Check( strstr( lavaText, "\nlava\n" ) && strstr( lavaText, "sort opaque\n" ) &&
			   strstr( lavaText, "compiled flare rendering is not converted" ),
		   "lava, opaque sort or flare limitation omitted" );
	materialFile_t slimeOutput;
	Check( PlanMaterial( source, 6, settings, plan, diagnostic ) && plan.sourceSlime && !plan.sourceLava &&
			   plan.nonSolid &&
			   WriteMaterial( source, plan, "textures/test/slime", images, 1, slimeOutput, settings, diagnostic ),
		   "slime material write failed" );
	slimeOutput.bytes.Append( 0 );
	Check( strstr( reinterpret_cast<const char *>( slimeOutput.bytes.Ptr( ) ), "\nslime\n" ) != NULL,
		   "slime material lost its liquid contents" );
	Check( PlanMaterial( source, 1, settings, plan, diagnostic ) && plan.stages.Num( ) == 1 &&
			   strcmp( plan.stages[ 0 ].image, "b" ) == 0,
		   "unmasked replace did not supersede the preceding additive stage" );
	Check( PlanMaterial( source, 2, settings, plan, diagnostic ) && plan.stages.Num( ) == 1 &&
			   plan.excludedLightmapStages == 1 && strcmp( plan.stages[ 0 ].image, "_white" ) == 0,
		   "standalone lightmap did not get a neutral native receiver" );
	Check( !PlanMaterial( source, 3, settings, plan, diagnostic ),
		   "independent constant alpha accepted without opaque geometry proof" );
	bspMaterial.vertexAlphaIsOpaque = true;
	Check( PlanMaterial( source, 3, bspMaterial, plan, diagnostic ) && plan.stages.Num( ) == 1 &&
			   plan.stages[ 0 ].vertexColor && plan.stages[ 0 ].constantAlpha &&
			   plan.stages[ 0 ].color[ 3 ] == 127.0f / 255.0f,
		   "verified opaque vertex alpha lost the authored constant stage alpha" );
	for ( int i = 0; i < 2; ++i ) {
		materialSettings_t brushSettings = bspMaterial;
		brushSettings.vertexColorIsWhite = i != 0;
		materialFile_t brushOutput;
		Check( WriteMaterial( source, plan, "textures/test/brushcolor", images, 1, brushOutput, brushSettings,
							  diagnostic ),
			   "brush vertex color material write failed" );
		brushOutput.bytes.Append( 0 );
		const char *brushText = reinterpret_cast<const char *>( brushOutput.bytes.Ptr( ) );
		Check( ( strstr( brushText, "\nvertexColor\n" ) == NULL ) == brushSettings.vertexColorIsWhite,
			   "brush vertex modulation must be retained unless the source color is proven white" );
	}
	Check( PlanMaterial( source, 4, settings, plan, diagnostic ) && plan.stages.Num( ) == 1 &&
			   plan.stages[ 0 ].diffuse && plan.stages[ 0 ].sourceAlphaSpecular,
		   "RGB-only lightmap filter rejected the unused Raven specular alpha" );
	Check( !PlanMaterial( source, 5, settings, plan, diagnostic ),
		   "visible Raven specular alpha accepted without a native equivalent" );
	const unsigned char modelHighlight[] =
		"models/armor {\n{ map metal rgbGen lightingDiffuse }\n"
		"{ map highlight blendFunc GL_SRC_ALPHA GL_ONE detail alphaGen lightingSpecular }\n}";
	const char	  *armorImages[] = { "textures/test/metal", "textures/test/highlight" };
	materialFile_t armor;
	Check( source.Open( modelHighlight, sizeof( modelHighlight ) ) &&
			   PlanMaterial( source, 0, settings, plan, diagnostic ) &&
			   WriteMaterial( source, plan, "textures/test/armor", armorImages, 2, armor, settings, diagnostic ),
		   "native textured model highlight conversion failed" );
	armor.bytes.Append( 0 );
	const char *armorText = reinterpret_cast<const char *>( armor.bytes.Ptr( ) );
	Check( strstr( armorText, "blend specularmap" ) && strstr( armorText, "textures/test/highlight" ) &&
			   !strstr( armorText, "map _white" ),
		   "model highlight texture replaced by constant specular" );
	const unsigned char plainModel[] =
		"models/test/metal {\n{ map models/test/metal }\n"
		"{ map highlight blendFunc GL_SRC_ALPHA GL_ONE detail alphaGen lightingSpecular }\n}\n"
		"textures/test/metal {\n{ map textures/test/metal }\n"
		"{ map highlight blendFunc GL_SRC_ALPHA GL_ONE detail alphaGen lightingSpecular }\n}\n";
	materialFile_t turret;
	Check( source.Open( plainModel, sizeof( plainModel ) ) && PlanMaterial( source, 0, settings, plan, diagnostic ) &&
			   plan.stages.Num( ) == 2 && plan.stages[ 0 ].diffuse && !plan.nativeSpecular &&
			   WriteMaterial( source, plan, "textures/test/turret", armorImages, 2, turret, settings, diagnostic ),
		   "Plain model skin rejected its authored lightingSpecular detail" );
	turret.bytes.Append( 0 );
	const char *plainModelText = reinterpret_cast<const char *>( turret.bytes.Ptr( ) );
	Check( strstr( plainModelText, "blend specularmap" ) && strstr( plainModelText, "textures/test/highlight" ) &&
			   !strstr( plainModelText, "map _white" ),
		   "Plain model lost authored highlight image" );
	Check( !PlanMaterial( source, 1, settings, plan, diagnostic ), "World layer acquired model-only detail" );
	const unsigned char worldHighlight[] =
		"textures/test/copper {\n{ map $lightmap }\n{ map metal blendFunc GL_DST_COLOR GL_ZERO }\n"
		"{ map highlight blendFunc GL_SRC_ALPHA GL_ONE detail alphaGen lightingSpecular }\n}";
	materialFile_t copper;
	Check( source.Open( worldHighlight, sizeof( worldHighlight ) ) &&
			   PlanMaterial( source, 0, settings, plan, diagnostic ) && plan.stages.Num( ) == 2 &&
			   plan.stages[ 0 ].diffuse && !plan.nativeSpecular &&
			   WriteMaterial( source, plan, "textures/test/copper", armorImages, 2, copper, settings, diagnostic ),
		   "Lightmapped world rejected its authored specular detail" );
	copper.bytes.Append( 0 );
	const char *copperText = reinterpret_cast<const char *>( copper.bytes.Ptr( ) );
	Check( strstr( copperText, "blend specularmap" ) && strstr( copperText, "textures/test/highlight" ) &&
			   !strstr( copperText, "map _white" ),
		   "Lightmapped world lost its highlight texture" );
	const unsigned char glassShell[] =
		"models/test/tube {\nq3map_nolightmap\ncull twosided\n"
		"{ map tube blendFunc GL_SRC_ALPHA GL_ONE_MINUS_SRC_ALPHA }\n"
		"{ map chrome blendFunc GL_SRC_ALPHA GL_ONE_MINUS_SRC_ALPHA alphaGen const 0.5 tcGen environment }\n}";
	const char	  *tubeImages[] = { "textures/test/tube", "textures/test/chrome" };
	materialFile_t tubeFile;
	Check( source.Open( glassShell, sizeof( glassShell ) ) && PlanMaterial( source, 0, settings, plan, diagnostic ) &&
			   plan.translucent && plan.twoSided && plan.nativeReflectionStage == 1 &&
			   plan.reflectionAlpha == 127.0f / 255.0f &&
			   WriteMaterial( source, plan, "textures/test/tube", tubeImages, 2, tubeFile, settings, diagnostic ),
		   "Glass must retain the authored translucent chrome layer" );
	tubeFile.bytes.Append( 0 );
	const char *tubeText = reinterpret_cast<const char *>( tubeFile.bytes.Ptr( ) );
	Check( strstr( tubeText, "blend gl_src_alpha, gl_one_minus_src_alpha\nalpha " ) &&
			   strstr( tubeText, "textures/test/chrome" ),
		   "Glass lost reflection blend factors" );
	const unsigned char crateGlass[] =
		"models/test/pane {\nsurfaceparm trans\nq3map_nolightmap\ncull twosided\n"
		"{ map models/test/pane blendFunc GL_SRC_ALPHA GL_ONE_MINUS_SRC_ALPHA rgbGen lightingDiffuse }\n}\n"
		"models/test/liquid {\nsurfaceparm trans\nq3map_nolightmap\n"
		"{ map models/test/liquid blendFunc blend rgbGen lightingDiffuse alphaGen const 0.5 }\n}";
	Check( source.Open( crateGlass, sizeof( crateGlass ) ) && PlanMaterial( source, 0, settings, plan, diagnostic ) &&
			   plan.translucent && plan.twoSided && plan.stages.Num( ) == 1 &&
			   plan.stages[ 0 ].blend == MATERIAL_ALPHA && !plan.stages[ 0 ].diffuse,
		   "Static model glass must preserve straight alpha" );
	Check( PlanMaterial( source, 1, settings, plan, diagnostic ) && plan.translucent && !plan.twoSided &&
			   plan.stages.Num( ) == 1 && plan.stages[ 0 ].constantAlpha &&
			   plan.stages[ 0 ].color[ 3 ] == 127.0f / 255.0f,
		   "Static model liquid lost constant alpha" );
	const unsigned char maskedTube[] =
		"textures/test/feed {\nq3map_nolightmap\n{ map bolt rgbGen identity tcMod scroll 0 1 }\n"
		"{ map pipe blendFunc GL_ONE_MINUS_SRC_ALPHA GL_SRC_ALPHA rgbGen vertex tcMod scale 1 0.6 }\n"
		"{ map spec blendFunc GL_SRC_ALPHA GL_ONE detail alphaGen lightingSpecular tcMod scale 1 0.6 }\n}";
	Check( source.Open( maskedTube, sizeof( maskedTube ) ) && PlanMaterial( source, 0, settings, plan, diagnostic ) &&
			   plan.stages.Num( ) == 3 && !plan.nativeSpecular && plan.stages[ 0 ].modifierCount == 1 &&
			   plan.stages[ 1 ].sourceFactor == FACTOR_ONE_MINUS_SRC_ALPHA &&
			   plan.stages[ 1 ].destinationFactor == FACTOR_SRC_ALPHA && plan.stages[ 2 ].sourceAlphaSpecular &&
			   plan.stages[ 2 ].modifierCount == 1,
		   "Scrolling tube lost mask or specular transform" );
	const unsigned char reflectedArmor[] =
		"models/armor {\n{ map metal }\n{ map environment blendFunc GL_SRC_ALPHA GL_ONE tcGen environment }\n"
		"{ map highlight blendFunc GL_SRC_ALPHA GL_ONE detail alphaGen lightingSpecular }\n}";
	const char	  *armorLayers[] = { "textures/test/metal", "textures/test/highlight", "textures/test/cube" };
	materialFile_t reflected;
	Check( source.Open( reflectedArmor, sizeof( reflectedArmor ) ) &&
			   PlanMaterial( source, 0, settings, plan, diagnostic ) && plan.nativeReflectionStage == 1 &&
			   plan.nativeReflectionAlpha && plan.nativeReflectionGain == 1.0f &&
			   WriteMaterial( source, plan, "textures/test/armor", armorLayers, 3, reflected, settings, diagnostic ),
		   "model reflection before textured specular failed" );
	reflected.bytes.Append( 0 );
	const char *armorCube =
		strstr( reinterpret_cast<const char *>( reflected.bytes.Ptr( ) ), "cubeMap \"textures/test/cube\"" );
	Check( armorCube && strstr( armorCube, "blend specularmap" ) && strstr( armorCube, "textures/test/highlight" ),
		   "model reflection displaced its specular texture" );
	const unsigned char engineSkin[] =
		"models/engine {\nq3map_nolightmap\n{ map metal rgbGen lightingDiffuse }\n"
		"{ map light blendFunc add glow rgbGen identity }\n"
		"{ map highlight blendFunc GL_SRC_ALPHA GL_ONE detail alphaGen lightingSpecular }\n}";
	const char	  *engineImages[] = { "textures/test/metal", "textures/test/light", "textures/test/highlight" };
	materialFile_t engine;
	Check( source.Open( engineSkin, sizeof( engineSkin ) ) && PlanMaterial( source, 0, settings, plan, diagnostic ) &&
			   WriteMaterial( source, plan, "textures/test/engine", engineImages, 3, engine, settings, diagnostic ),
		   "model glow before specular failed" );
	engine.bytes.Append( 0 );
	const char *engineText = reinterpret_cast<const char *>( engine.bytes.Ptr( ) );
	const char *emission   = strstr( engineText, "blend add" );
	Check( emission && strstr( emission, "blend specularmap" ) && strstr( emission, "textures/test/highlight" ) &&
			   !strstr( engineText, "map _white" ),
		   "engine glow or textured specular lost" );
	const unsigned char forceGem[]	= "models/gem {\nq3map_nolightmap\n{ map gem blendFunc GL_ONE GL_ZERO }\n"
									  "{ map gem blendFunc GL_SRC_ALPHA GL_ONE alphaGen lightingSpecular }\n"
									  "{ map gem blendFunc add rgbGen wave sin 0.4 0.28 0.5 0.45 tcMod rotate 16 }\n}";
	const char		   *gemImages[] = { "textures/test/gem", "textures/test/gem", "textures/test/gem" };
	materialFile_t		gem;
	Check( source.Open( forceGem, sizeof( forceGem ) ) && PlanMaterial( source, 0, settings, plan, diagnostic ) &&
			   WriteMaterial( source, plan, "textures/test/gem", gemImages, 3, gem, settings, diagnostic ),
		   "Force crystal material conversion failed" );
	gem.bytes.Append( 0 );
	const char *gemText	  = reinterpret_cast<const char *>( gem.bytes.Ptr( ) );
	const char *highlight = strstr( gemText, "blend specularmap" );
	const char *glow	  = highlight != NULL ? strstr( highlight, "blend add" ) : NULL;
	Check( glow != NULL && strstr( glow, "sinTable" ) && strstr( glow, "rotate time" ),
		   "Force crystal lost its highlight or its animated glow" );
	const unsigned char skies[] =
		"textures/sky {\nsurfaceparm sky\nnotc\nq3map_sun 1 .5 .25 100 0 90\nskyParms textures/sky/day 512 -\n}\n"
		"textures/clouds {\nsurfaceparm sky\nskyParms textures/sky/day 512 -\n{map clouds.tga}\n}\n"
		"textures/missing {\nsurfaceparm sky\n}\n"
		"textures/inner {\nskyParms textures/sky/day 512 textures/sky/inner\n}\n"
		"textures/negative {\nskyParms textures/sky/day -1 -\n}\n"
		"textures/normal {\nnotc\n{map panel.tga}\n}\n"
		"textures/cloudsky {\nsurfaceparm sky\nnotc\nskyParms textures/sky/day 128 -\n"
		"{map cloudlayer2 blendFunc blend tcMod scroll 0 0.00225 tcMod scale 4 4}\n}\n";
	Check( source.Open( skies, sizeof( skies ) ) && PlanMaterial( source, 0, settings, plan, diagnostic ) &&
			   plan.sourceSky && plan.sourceNoCompression && plan.stages.Num( ) == 0 && plan.sourceCloudHeight == 512 &&
			   plan.noShadows && plan.nonSolid && strcmp( plan.skyBox, "textures/sky/day" ) == 0 &&
			   plan.retainedLightingLines == 1,
		   "sky plan lost authored projection/lighting metadata" );
	const char	  *cube[ 6 ] = { "textures/test/cube_forward.tga", "textures/test/cube_back.tga",
								 "textures/test/cube_left.tga",	   "textures/test/cube_right.tga",
								 "textures/test/cube_up.tga",	   "textures/test/cube_down.tga" };
	materialFile_t sky;
	Check( WriteMaterial( source, plan, "textures/test/sky", cube, 6, sky, settings, diagnostic ),
		   "native sky write failed" );
	sky.bytes.Append( 0 );
	const char *skyText = reinterpret_cast<const char *>( sky.bytes.Ptr( ) );
	Check( strstr( skyText, "qer_editorimage \"textures/test/cube_forward.tga\"" ) &&
			   strstr( skyText, "cameraCubeMap \"textures/test/cube\"\ntexgen skybox" ) &&
			   strstr( skyText, "forceHighQuality\n" ) && !strstr( skyText, "diffusemap" ) &&
			   !strstr( skyText, "bumpmap" ) && strstr( skyText, "noShadows\n" ),
		   "sky generated a lit 2D receiver" );
	const char *invalidCube[ 6 ];
	for ( int i = 0; i < 6; ++i ) {
		invalidCube[ i ] = cube[ i ];
	}
	invalidCube[ 2 ] = "textures/test/other_left.tga";
	materialFile_t invalidSky;
	Check( !WriteMaterial( source, plan, "textures/test/sky", invalidCube, 6, invalidSky, settings, diagnostic ) &&
			   invalidSky.bytes.Num( ) == 0,
		   "mismatched cube roots emitted partial material" );
	Check( SourceSkyFaceName( -1 ) == NULL && NativeSkyFaceName( 6 ) == NULL &&
			   strcmp( SourceSkyFaceName( 0 ), "rt" ) == 0 && strcmp( NativeSkyFaceName( 0 ), "forward" ) == 0 &&
			   strcmp( SourceSkyFaceName( 3 ), "ft" ) == 0 && strcmp( NativeSkyFaceName( 3 ), "right" ) == 0,
		   "source/native sky face ordering changed" );
	for ( int i = 1; i < 5; ++i ) {
		Check( !PlanMaterial( source, i, settings, plan, diagnostic ) && !plan.valid,
			   "unsupported cloud, missing/inner cube or malformed height silently accepted" );
	}
	Check( PlanMaterial( source, 5, settings, plan, diagnostic ) && !plan.sourceSky && plan.skyBox[ 0 ] == '\0' &&
			   plan.sourceNoCompression,
		   "sky state leaked to a regular uncompressed material" );
	const char *cloudImages[] = {
		cube[ 0 ], cube[ 1 ], cube[ 2 ], cube[ 3 ], cube[ 4 ], cube[ 5 ], "textures/test/cloud.png" };
	materialFile_t	   cloudy;
	materialSettings_t portalSky = settings;
	portalSky.academySky		 = true;
	Check( PlanMaterial( source, 6, portalSky, plan, diagnostic ) && plan.sourceCloudHeight == 128 &&
			   !WriteMaterial( source, plan, "textures/test/sky", cloudImages, 6, cloudy, portalSky, diagnostic ) &&
			   WriteMaterial( source, plan, "textures/test/sky", cloudImages, 7, cloudy, portalSky, diagnostic ),
		   "cloud dependency missing or ignored" );
	cloudy.bytes.Append( 0 );
	const char *cloud = strstr( reinterpret_cast<const char *>( cloudy.bytes.Ptr( ) ),
								"if ( global7 >= 0 )\ntexgen skyCloud 128\nblend blend" );
	Check( cloud && strstr( cloud, "scale 4, 4\nscroll " ) && strstr( cloud, "map \"textures/test/cloud.png\"" ),
		   "cloud layer lost its gate, projection, transform order or image" );
	const unsigned char openSky[] =
		"textures/test/sky {\nsurfaceparm sky\nsun 255 255 255 355 345 85\nskyParms - 512 -\n}\n";
	materialFile_t skyMask;
	Check( source.Open( openSky, sizeof( openSky ) ) && PlanMaterial( source, 0, settings, plan, diagnostic ) &&
			   plan.sourceSky && !plan.HasSkyCube( ) && plan.retainedLightingLines == 1 &&
			   WriteMaterial( source, plan, "textures/test/mask", NULL, 0, skyMask, settings, diagnostic ),
		   "Sky without an outer box must retain the sun without requiring cube faces" );
	skyMask.bytes.Append( 0 );
	const char *maskText = reinterpret_cast<const char *>( skyMask.bytes.Ptr( ) );
	Check( strstr( maskText, "\nsky\nforceOpaque\n" ) && !strstr( maskText, "cameraCubeMap" ),
		   "Sky without a cube lost opaque coverage" );
	if ( failures == 0 ) {
		printf( "Native material fixtures passed\n" );
	}
	return failures != 0 ? 1 : 0;
}

static int Length( const char *path ) {
	FILE *file = fopen( path, "rb" );
	if ( file == NULL ) {
		return 0;
	}
	const bool sought = fseek( file, 0, SEEK_END ) == 0;
	const long length = sought ? ftell( file ) : -1;
	fclose( file );
	return length >= 0 && uint64_t( length ) <= 0x7fffffffu ? int( length ) : 0;
}

int ModelBackingFixture( const char *base, const char *overridePath ) {
	const unsigned char portal[] = "textures/test/mirror {\nportal\n{ map textures/portal_image blendFunc add }\n}\n"
								   "textures/test/other {\n{ map textures/portal_image }\n}\n";
	shaderView_t		portalShader;
	char				portalImage[ 512 ];
	const unsigned char authored[] =
		"models/test/pod {\nq3map_nolightmap\nq3map_onlyvertexlighting\n"
		"{ map textures/shield alphaFunc GE128 blendFunc GL_ONE GL_ZERO rgbGen identity tcMod stretch sin 1.65 -1 0 3 "
		"}\n"
		"{ map models/test/pod blendFunc GL_ONE GL_ONE_MINUS_SRC_ALPHA rgbGen lightingDiffuse }\n}\n";
	assetSet_t			 assets;
	shaderView_t		 source;
	materialPlan_t		 plan;
	materialSettings_t	 settings;
	materialDiagnostic_t diagnostic;
	settings.modelAssets = &assets;
	Check( assets.Add( base, Length( base ) ) && source.Open( authored, sizeof( authored ) ) &&
			   PlanMaterial( source, 0, settings, plan, diagnostic ) && plan.stages.Num( ) == 2 && !plan.translucent &&
			   !plan.stages[ 0 ].diffuse && plan.stages[ 0 ].alphaTest == MATERIAL_ALPHA_GE128 &&
			   plan.stages[ 1 ].destinationFactor == FACTOR_ONE_MINUS_SRC_ALPHA,
		   "JPEG with passing alpha test lost its premultiplied overlay" );
	Check( portalShader.Open( portal, sizeof( portal ) ) &&
			   MissingPortalImage( assets, portalShader, 0, portalImage ) &&
			   !strcmp( portalImage, "textures/portal_image" ) &&
			   !MissingPortalImage( assets, portalShader, 1, portalImage ),
		   "missing first image must reject only the portal binding" );
	Check( assets.Add( overridePath, Length( overridePath ) ) &&
			   !PlanMaterial( source, 0, settings, plan, diagnostic ) && diagnostic.error == MATERIAL_UNSUPPORTED,
		   "a TGA override was incorrectly treated as opaque" );
	Check( !MissingPortalImage( assets, portalShader, 0, portalImage ), "present portal image was discarded" );
	return failures ? 1 : 0;
}

int AssetFixture( const char *first, const char *second, const char *image ) {
	assetSet_t		 sources;
	bool			 ok = sources.Add( first, Length( first ) ) && sources.Add( second, Length( second ) );
	assetReference_t reference;
	ok = ok && sources.Image( image, reference );
	idList<unsigned char> bytes;
	if ( ok && !reference.builtin ) {
		ok = sources.Read( reference, bytes );
	}
	char hash[ 65 ] = { 0 };
	if ( ok && !reference.builtin ) {
		unsigned char digest[ 32 ];
		idCrypto::SHA256( bytes.Ptr( ), size_t( bytes.Num( ) ), digest );
		const char *hex = "0123456789abcdef";
		for ( int i = 0; i < 32; ++i ) {
			hash[ i * 2 ]	  = hex[ digest[ i ] >> 4 ];
			hash[ i * 2 + 1 ] = hex[ digest[ i ] & 15 ];
		}
	}
	printf( "{\"ok\":%s,\"archive\":%d,\"builtin\":%s,\"sha256\":\"%s\"}\n", ok ? "true" : "false", reference.archive,
			reference.builtin ? "true" : "false", hash );
	return ok ? 0 : 1;
}

int LibraryFixture( int argc, char **argv ) {
	assetSet_t assets;
	for ( int i = 6; i < argc; ++i ) {
		if ( !assets.Add( argv[ i ], Length( argv[ i ] ) ) ) {
			return 2;
		}
	}
	librarySettings_t settings;
	settings.shaders.limits.memoryLimit		  = size_t( strtoull( argv[ 2 ], NULL, 10 ) );
	settings.shaders.limits.maximumReferences = strtoull( argv[ 3 ], NULL, 10 );
	if ( strcmp( argv[ 4 ], "cancel" ) == 0 ) {
		settings.shaders.limits.cancelled = Cancel;
	} else if ( strcmp( argv[ 4 ], "files" ) == 0 ) {
		settings.maximumFiles = 0;
	} else if ( strcmp( argv[ 4 ], "definitions" ) == 0 ) {
		settings.maximumDefinitions = 0;
	}
	shaderLibrary_t			   library;
	const bool				   ok		  = library.Open( assets, settings );
	const int				   selected =
		strcmp( argv[ 4 ], "model" ) == 0 ? library.FindModelShader( argv[ 5 ] ) : library.Find( argv[ 5 ] );
	const libraryDefinition_t *definition = library.Definition( selected );
	const libraryFile_t		  *file		  = definition != NULL ? library.File( definition->file ) : NULL;
	int						   matches	  = 0;
	const char				  *selectedName = definition != NULL ? definition->name : argv[ 5 ];
	for ( int index = selected; index >= 0; index = library.Find( selectedName, index ) ) {
		++matches;
	}
	char hash[ 65 ] = { 0 };
	if ( file != NULL ) {
		const shaderRecord_t *record = file->view.Shader( definition->shader );
		unsigned char		  digest[ 32 ];
		idCrypto::SHA256( file->bytes.Ptr( ) + record->offset, size_t( record->length ), digest );
		const char *hex = "0123456789abcdef";
		for ( int i = 0; i < 32; ++i ) {
			hash[ i * 2 ]	  = hex[ digest[ i ] >> 4 ];
			hash[ i * 2 + 1 ] = hex[ digest[ i ] & 15 ];
		}
	}
	int planned = 0;
	for ( int i = 0; i < library.Count( ); ++i ) {
		const libraryDefinition_t *candidate = library.Definition( i );
		const libraryFile_t		  *owner	 = library.File( candidate->file );
		materialPlan_t			   plan;
		materialDiagnostic_t	   diagnostic;
		if ( PlanMaterial( owner->view, candidate->shader, materialSettings_t( ), plan, diagnostic ) ) {
			++planned;
		}
	}
	// The library owns its immutable bytes and views, not handles into assetSet.
	assets.Close( );
	const bool owned = file == NULL || file->view.IsValid( );
	printf( "{\"ok\":%s,\"error\":%d,\"files\":%d,\"definitions\":%d,\"duplicates\":%d,\"matches\":%d,"
			"\"selectedFile\":\"%s\",\"selectedShader\":%d,\"sha256\":\"%s\",\"planned\":%d,\"owned\":%s,"
			"\"references\":%llu,\"peakMemoryBytes\":%llu}\n",
			ok ? "true" : "false", int( library.Diagnostic( ).error ), library.FileCount( ), library.Count( ),
			library.DuplicateCount( ), matches, file != NULL ? file->source.name : "",
			definition != NULL ? definition->shader : -1, hash, planned, owned ? "true" : "false",
			static_cast<unsigned long long>( library.Diagnostic( ).references ),
			static_cast<unsigned long long>( library.Diagnostic( ).peakMemoryBytes ) );
	library.Close( );
	Check( !library.IsValid( ) && library.Count( ) == 0 && library.File( 0 ) == NULL, "library close retained views" );
	return ok && owned && failures == 0 ? 0 : 1;
}
