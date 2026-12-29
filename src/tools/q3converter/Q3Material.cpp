// Copyright (C) 2026 JKX
#include "Q3Material.h"
#include "../../idlib/math/Math.h" // IWYU pragma: keep (Random.h prerequisite)
#include "../../idlib/math/Random.h"
#include "Q3Archive.h"
#include "Q3Assets.h"

namespace q3converter {
namespace {
// Raven's surface types describe impacts and footsteps, not optical measurements.
// Keep mixed panels and painted finishes dielectric. A metal footstep alone doesn't
// establish exposed metal. Never infer a finish from a generated output stem.
static const char *GeneratedProfile( const shaderView_t &source, const materialPlan_t &plan ) {
	if ( plan.translucent || plan.sourceSky || plan.sourceForcefield || plan.sourcePortal || plan.sourceSprite ||
		 plan.stages.Num( ) != ( plan.terrainBlend ? 2 : 1 ) || plan.stages[ 0 ].video ||
		 plan.stages[ 0 ].frameCount != 1 || !plan.stages[ 0 ].diffuse || plan.sourceWaveDeform ||
		 plan.stages[ 0 ].tintMask || plan.stages[ 0 ].alphaTest != MATERIAL_ALPHA_NONE || plan.stages[ 0 ].glow ||
		 plan.stages[ 0 ].modifierCount || plan.stages[ 0 ].environment || plan.sourceFog ) {
		return NULL;
	}
	if ( plan.terrainBlend ) {
		const materialStage_t &layer = plan.stages[ 1 ];
		if ( !layer.diffuse || layer.video || layer.frameCount != 1 || layer.tintMask ||
			 layer.alphaTest != MATERIAL_ALPHA_NONE || layer.glow || layer.modifierCount || layer.environment ) {
			return NULL;
		}
	}
	if ( plan.sourceMaterial > 0 ) {
		// Indexed in RavenMaterialId order. Glass and water retain their authored response.
		static const char *const profiles[ 32 ] = {
			NULL,	  "wood",	 "wood",	 "metal",	 "metal",	 "foliage", "foliage", "soil",
			"soil",	  "stone",	 NULL,		 "concrete", "polished", NULL,		"soil",	   "polished",
			"skin",	  "soil",	 NULL,		 "foliage",	 "foliage",	 "fabric",	"fabric",  "stone",
			"rubber", "plastic", "polished", "fabric",	 "concrete", NULL,		"armor",   "machinery" };
		return plan.sourceMaterial < 32 ? profiles[ plan.sourceMaterial ] : NULL;
	}
	char name[ 512 ];
	if ( plan.implicitImage ) {
		idStr::Copynz( name, plan.stages[ 0 ].image, sizeof( name ) );
	} else if ( !source.CopyToken( source.Shader( plan.sourceShader )->nameToken, name, sizeof( name ) ) ) {
		return NULL;
	}
	const char *leaf = strrchr( name, '/' );
	leaf			 = leaf ? leaf + 1 : name;

	struct hint_t {
		const char *prefix;
		const char *profile;
	};

	static const hint_t hints[] = { { "paint", "painted" },		{ "caution", "painted" },	  { "rust", "painted" },
									{ "panel", "machinery" },	{ "wallpanel", "machinery" }, { "pipe", "machinery" },
									{ "vent", "machinery" },	{ "metal", "metal" },		  { "steel", "metal" },
									{ "concrete", "concrete" }, { "cement", "concrete" },	  { "rock", "stone" },
									{ "stone", "stone" },		{ "brick", "concrete" },	  { "wood", "wood" },
									{ "bark", "wood" },			{ "dirt", "soil" },			  { "grass", "foliage" },
									{ "sand", "soil" },			{ "carpet", "fabric" },		  { "cloth", "fabric" } };
	for ( const hint_t &hint : hints ) {
		if ( !idStr::Icmpn( leaf, hint.prefix, int( strlen( hint.prefix ) ) ) ) {
			return hint.profile;
		}
	}
	return plan.sourceMetalSteps || plan.surface.metalSteps ? "painted" : NULL;
}

static bool Fail( const shaderView_t &source, materialDiagnostic_t &diagnostic, materialError_t error, int token ) {
	diagnostic.error			= error;
	diagnostic.token			= token;
	const shaderToken_t *record = source.Token( token );
	diagnostic.line				= record != NULL ? record->line : 0;
	return false;
}

static bool Poll( const shaderView_t &source, const materialSettings_t &settings, materialDiagnostic_t &diagnostic,
				  int token ) {
	if ( diagnostic.references == settings.limits.maximumReferences ) {
		return Fail( source, diagnostic, MATERIAL_WORK_LIMIT, token );
	}
	if ( settings.limits.cancelled != NULL && settings.limits.cancelled( settings.limits.context ) ) {
		return Fail( source, diagnostic, MATERIAL_CANCELLED, token );
	}
	++diagnostic.references;
	return true;
}

static bool SurfaceParm( const shaderView_t &source, int token, materialPlan_t &plan ) {
	if ( source.Equal( token, "sky" ) ) {
		plan.sourceSky = true;
	} else if ( source.Equal( token, "nonsolid" ) ) {
		plan.nonSolid = true;
	} else if ( source.Equal( token, "nomarks" ) ) {
		plan.noMarks = true;
		plan.surface.flags |= SURFACE_NO_MARKS;
	} else if ( source.Equal( token, "metalsteps" ) ) {
		plan.sourceMetalSteps = true;
	} else if ( source.Equal( token, "slick" ) ) {
		plan.surface.flags |= SURFACE_SLICK;
	} else if ( source.Equal( token, "nodamage" ) ) {
		plan.surface.flags |= SURFACE_NO_DAMAGE;
	} else if ( source.Equal( token, "noimpact" ) ) {
		plan.surface.flags |= SURFACE_NO_IMPACT;
	} else if ( source.Equal( token, "nosteps" ) ) {
		plan.surface.flags |= SURFACE_NO_STEPS;
	} else if ( source.Equal( token, "nonopaque" ) ) {
		plan.sourceNonOpaque = true;
	} else if ( source.Equal( token, "forcesight" ) ) {
		plan.sourceForceSight = true;
	} else if ( source.Equal( token, "forcefield" ) ) {
		plan.sourceForcefield = true;
		++plan.approximations;
	} else if ( source.Equal( token, "playerclip" ) || source.Equal( token, "shotclip" ) ) {
		// Clip contents come from the compiled BSP brushes. They do not make
		// a visible shader stage solid or change its draw mode.
		return true;
	} else if ( source.Equal( token, "fog" ) ) {
		plan.sourceFog = true;
	} else if ( source.Equal( token, "water" ) ) {
		plan.sourceWater = true;
		plan.nonSolid	 = true;
	} else if ( source.Equal( token, "lava" ) ) {
		plan.sourceLava = true;
		plan.nonSolid	= true;
	} else if ( source.Equal( token, "slime" ) ) {
		plan.sourceSlime = true;
		plan.nonSolid	 = true;
	} else if ( source.Equal( token, "detail" ) ) {
		plan.sourceDetail = true;
	} else if ( source.Equal( token, "nolightmap" ) ) {
		plan.sourceNoLightmap = true;
		++plan.retainedLightingLines;
		++plan.approximations;
	} else if ( source.Equal( token, "nodlight" ) ) {
		plan.sourceNoDynamicLight = true;
		++plan.approximations;
	} else if ( !source.Equal( token, "trans" ) ) {
		return false;
	}
	return true;
}

static const char *FactorName( materialBlendFactor_t factor ) {
	const char *names[ FACTOR_COUNT ] = { "gl_zero",
										  "gl_one",
										  "gl_src_color",
										  "gl_one_minus_src_color",
										  "gl_dst_color",
										  "gl_one_minus_dst_color",
										  "gl_src_alpha",
										  "gl_one_minus_src_alpha",
										  "gl_dst_alpha",
										  "gl_one_minus_dst_alpha",
										  "gl_src_alpha_saturate" };
	return factor >= FACTOR_ZERO && factor < FACTOR_COUNT ? names[ factor ] : NULL;
}

static bool Blend( const shaderView_t &source, int &cursor, int end, materialStage_t &stage ) {
	if ( cursor >= end ) {
		return false;
	}
	const int first = cursor++;
	materialBlendFactor_t src	= FACTOR_COUNT;
	materialBlendFactor_t dst	= FACTOR_COUNT;
	if ( source.Equal( first, "add" ) ) {
		src = FACTOR_ONE;
		dst = FACTOR_ONE;
	} else if ( source.Equal( first, "filter" ) ) {
		src = FACTOR_DST_COLOR;
		dst = FACTOR_ZERO;
	} else if ( source.Equal( first, "blend" ) ) {
		src = FACTOR_SRC_ALPHA;
		dst = FACTOR_ONE_MINUS_SRC_ALPHA;
	} else {
		if ( cursor >= end ) {
			return false;
		}
		const int second = cursor++;
		for ( int i = 0; i < FACTOR_COUNT; ++i ) {
			if ( source.Equal( first, FactorName( materialBlendFactor_t( i ) ) ) ) {
				src = materialBlendFactor_t( i );
			}
			if ( source.Equal( second, FactorName( materialBlendFactor_t( i ) ) ) ) {
				dst = materialBlendFactor_t( i );
			}
		}
	}
	// Native Q4 accepts these factors in source position only.
	if ( src == FACTOR_COUNT || dst == FACTOR_COUNT || dst == FACTOR_DST_COLOR || dst == FACTOR_ONE_MINUS_DST_COLOR ||
		 dst == FACTOR_SRC_ALPHA_SATURATE ) {
		return false;
	}
	stage.sourceFactor		= src;
	stage.destinationFactor = dst;
	stage.blend				= MATERIAL_CUSTOM;
	if ( src == FACTOR_ONE && dst == FACTOR_ZERO ) {
		stage.blend = MATERIAL_OPAQUE;
	} else if ( src == FACTOR_ONE && dst == FACTOR_ONE ) {
		stage.blend = MATERIAL_ADD;
	} else if ( ( src == FACTOR_DST_COLOR && dst == FACTOR_ZERO ) ||
				( src == FACTOR_ZERO && dst == FACTOR_SRC_COLOR ) ) {
		stage.blend = MATERIAL_FILTER;
	} else if ( src == FACTOR_SRC_ALPHA && dst == FACTOR_ONE_MINUS_SRC_ALPHA ) {
		stage.blend = MATERIAL_ALPHA;
	} else if ( src == FACTOR_SRC_ALPHA && dst == FACTOR_ONE ) {
		stage.blend = MATERIAL_ALPHA_ADD;
	}
	return true;
}

static const char *WaveName( materialWave_t::kind_t kind ) {
	const char *names[] = { "", "sin", "noise", "square", "triangle", "sawtooth", "inversesawtooth", "random" };
	return kind >= materialWave_t::NONE && kind <= materialWave_t::RANDOM_STEP ? names[ kind ] : NULL;
}

static const char *WaveSuffix( materialWave_t::kind_t kind ) {
	const char *names[] = {
		"", "", "_waveNoise", "_waveSquare", "_waveTriangle", "_waveSaw", "_waveInverseSaw", "_waveRandom" };
	return kind >= materialWave_t::NOISE && kind <= materialWave_t::RANDOM_STEP ? names[ kind ] : NULL;
}

static bool VideoPath( const char *path, char ( &normalized )[ 512 ], bool sourcePath ) {
	if ( !archiveView_t::Normalize( path, normalized ) || strlen( normalized ) <= 6 ||
		 memcmp( normalized, "video/", 6 ) != 0 ) {
		return false;
	}
	const char *name = normalized + 6;
	const char *leaf = strrchr( name, '/' );
	if ( sourcePath && leaf != NULL ) {
		return false;
	}
	leaf				  = leaf == NULL ? name : leaf + 1;
	const char *extension = strrchr( leaf, '.' );
	if ( extension != NULL ) {
		return extension != leaf && strcmp( extension, ".roq" ) == 0;
	}
	if ( !sourcePath || strlen( leaf ) > 251 ) {
		return false;
	}
	memcpy( normalized + strlen( normalized ), ".roq", sizeof( ".roq" ) );
	return true;
}

static bool OpaqueModelBacking( const materialStage_t &stage, const assetSet_t *assets ) {
	if ( stage.alphaTest == MATERIAL_ALPHA_NONE ) {
		return true;
	}
	// JPEG samples have alpha 1. Keep the GE128 test in the native pass,
	// but accept an overlay only if the winning image cannot cut holes.
	assetReference_t image;
	return assets && stage.alphaTest == MATERIAL_ALPHA_GE128 && !stage.video && !stage.animated &&
		   stage.frameCount == 1 && !stage.constantAlpha && stage.alphaWave.kind == materialWave_t::NONE &&
		   !stage.vertexColor && !stage.inverseVertexColor && !stage.sourceAlphaSpecular &&
		   stage.portalFadeDistance == 0.0f && assets->Image( stage.image, image ) && strlen( image.name ) > 4 &&
		   strcmp( image.name + strlen( image.name ) - 4, ".jpg" ) == 0;
}

static bool AdditiveBackingLayers( const materialPlan_t &plan, int kept ) {
	for ( int i = 1; i < kept; ++i ) {
		if ( plan.stages[ i ].blend != MATERIAL_ADD ) {
			return false;
		}
	}
	return true;
}

static bool VideoStageSupported( const materialStage_t &stage, int stageCount ) {
	return stageCount == 1 && stage.blend == MATERIAL_ADD && stage.frameCount == 1 && !stage.animated &&
		   !stage.depthWrite && !stage.diffuse && !stage.environment && stage.alphaTest == MATERIAL_ALPHA_NONE;
}

struct surfaceSpriteOption_t {
	const char *name;
	int			arguments;
};

static const surfaceSpriteOption_t *SurfaceSpriteOption( const shaderView_t &source, int key ) {
	static const surfaceSpriteOption_t options[] = {
		{ "ssfademax", 1 },	 { "ssfadescale", 1 },	  { "ssvariance", 2 }, { "sswind", 1 },	  { "sswindidle", 1 },
		{ "ssvertskew", 1 }, { "sshangdown", 0 },	  { "ssanyangle", 0 }, { "ssfaceup", 0 }, { "ssfxduration", 1 },
		{ "ssfxgrow", 2 },	 { "ssfxalpharange", 2 }, { "ssfxweather", 0 } };
	for ( const surfaceSpriteOption_t &option : options ) {
		if ( source.Equal( key, option.name ) ) {
			return &option;
		}
	}
	return NULL;
}

static bool ValidateSurfaceSpriteOption( const shaderView_t &source, const surfaceSpriteOption_t &option, int key,
										 int cursor, int end, float fadeDistance, bool &effect, bool &facing ) {
	if ( fadeDistance == 0 || end - cursor != option.arguments ) {
		return false;
	}
	if ( source.Equal( key, "ssfxweather" ) ) {
		if ( !effect ) {
			return false;
		}
		effect = false;
		return true;
	}
	if ( option.arguments == 0 ) {
		if ( facing ) {
			return false;
		}
		facing = true;
		return true;
	}
	for ( int i = cursor; i < end; ++i ) {
		float value;
		if ( !source.Number( i, value ) || value > 1000000 || ( value < 0 && !source.Equal( key, "ssfadescale" ) ) ||
			 ( source.Equal( key, "ssfademax" ) && value <= fadeDistance ) ||
			 ( source.Equal( key, "ssfxduration" ) && value == 0 ) ||
			 ( source.Equal( key, "ssfxalpharange" ) && value > 1 ) ) {
			return false;
		}
	}
	return true;
}

static bool Stage( const shaderView_t &source, int index, const materialSettings_t &settings, materialStage_t &stage,
				   materialDiagnostic_t &diagnostic, int &approximations, bool *terrainBlend = NULL ) {
	stage							  = materialStage_t( );
	stage.sourceStage				  = index;
	const shaderStage_t *record		  = source.Stage( index );
	bool				 rgbVertex	  = false;
	bool				 alphaVertex  = false;
	bool				 rgbInverse	  = false;
	bool				 alphaInverse = false;
	float				 fadeDistance	   = 0;
	bool				 spriteEffect	   = false;
	bool				 spriteFacing	   = false;
	for ( int i = record->firstDirective; i < record->firstDirective + record->directiveCount; ++i ) {
		const shaderDirective_t *directive = source.Directive( i );
		int						 cursor	   = directive->firstToken;
		const int				 end	   = cursor + directive->tokenCount;
		while ( cursor < end ) {
			const int key = cursor++;
			if ( !Poll( source, settings, diagnostic, key ) ) {
				return false;
			}
			if ( source.Equal( key, "surfacesprites" ) ) {
				if ( stage.surfaceSprites || end - cursor != 5 ||
					 ( !source.Equal( cursor, "vertical" ) && !source.Equal( cursor, "oriented" ) &&
					   !source.Equal( cursor, "flattened" ) && !source.Equal( cursor, "effect" ) ) ) {
					return Fail( source, diagnostic, MATERIAL_BAD_SOURCE, key );
				}
				spriteEffect = source.Equal( cursor++, "effect" );
				for ( int axis = 0; axis < 3; ++axis ) {
					float dimension;
					if ( !source.Number( cursor++, dimension ) || dimension <= 0 || dimension > 1000000 ) {
						return Fail( source, diagnostic, MATERIAL_BAD_SOURCE, key );
					}
				}
				if ( !source.Number( cursor++, fadeDistance ) || fadeDistance < 32 || fadeDistance > 1000000 ) {
					return Fail( source, diagnostic, MATERIAL_BAD_SOURCE, key );
				}
				stage.surfaceSprites = true;
			} else if ( const surfaceSpriteOption_t *option = SurfaceSpriteOption( source, key ) ) {
				if ( !ValidateSurfaceSpriteOption( source, *option, key, cursor, end, fadeDistance, spriteEffect,
												   spriteFacing ) ) {
					return Fail( source, diagnostic, MATERIAL_BAD_SOURCE, key );
				}
				cursor = end;
			} else if ( source.Equal( key, "map" ) || source.Equal( key, "clampmap" ) ) {
				if ( cursor >= end || stage.image[ 0 ] != '\0' ||
					 !source.CopyToken( cursor++, stage.image, sizeof( stage.image ) ) ) {
					return Fail( source, diagnostic, MATERIAL_BAD_SOURCE, key );
				}
				stage.clamp = source.Equal( key, "clampmap" );
				char normalized[ 512 ];
				if ( !archiveView_t::Normalize( stage.image, normalized ) ) {
					return Fail( source, diagnostic, MATERIAL_BAD_SOURCE, key );
				}
				memcpy( stage.image, normalized, strlen( normalized ) + 1 );
			} else if ( source.Equal( key, "videomap" ) ) {
				char name[ 512 ];
				if ( cursor >= end || stage.image[ 0 ] != '\0' || !source.CopyToken( cursor++, name, sizeof( name ) ) ||
					 !VideoPath( name, stage.image, true ) ) {
					return Fail( source, diagnostic, MATERIAL_BAD_SOURCE, key );
				}
				stage.video = true;
			} else if ( source.Equal( key, "animmap" ) || source.Equal( key, "oneshotanimmap" ) ||
						source.Equal( key, "clampanimmap" ) ) {
				if ( stage.image[ 0 ] != '\0' || end - cursor < 2 || !source.Number( cursor++, stage.frameRate ) ||
					 stage.frameRate < 0 || stage.frameRate > 1000000 || end - cursor > MAX_MATERIAL_FRAMES ) {
					return Fail( source, diagnostic, MATERIAL_BAD_SOURCE, key );
				}
				stage.frameCount = end - cursor;
				stage.animated	 = true;
				stage.oneShot	 = source.Equal( key, "oneshotanimmap" );
				stage.clamp		 = source.Equal( key, "clampanimmap" );
				for ( int frame = 0; cursor < end; ++frame ) {
					char  name[ 512 ];
					char *target = frame == 0 ? stage.image : stage.frameImages[ frame - 1 ];
					if ( !source.CopyToken( cursor++, name, sizeof( name ) ) ||
						 !archiveView_t::Normalize( name, target ) || strcmp( target, "$lightmap" ) == 0 ) {
						return Fail( source, diagnostic, MATERIAL_BAD_SOURCE, key );
					}
				}
				++approximations;
			} else if ( source.Equal( key, "blendfunc" ) ) {
				if ( !Blend( source, cursor, end, stage ) ) {
					return Fail( source, diagnostic, MATERIAL_UNSUPPORTED, key );
				}
			} else if ( source.Equal( key, "alphafunc" ) ) {
				if ( cursor >= end ) {
					return Fail( source, diagnostic, MATERIAL_BAD_SOURCE, key );
				}
				if ( source.Equal( cursor, "ge128" ) ) {
					stage.alphaTest = MATERIAL_ALPHA_GE128;
				} else if ( source.Equal( cursor, "gt0" ) ) {
					stage.alphaTest = MATERIAL_ALPHA_GT0;
				} else if ( source.Equal( cursor, "lt128" ) ) {
					stage.alphaTest = MATERIAL_ALPHA_LT128;
				} else if ( source.Equal( cursor, "ge192" ) ) {
					stage.alphaTest = MATERIAL_ALPHA_GE192;
				} else {
					return Fail( source, diagnostic, MATERIAL_UNSUPPORTED, cursor );
				}
				++cursor;
			} else if ( source.Equal( key, "rgbgen" ) || source.Equal( key, "alphagen" ) ) {
				if ( cursor >= end ) {
					return Fail( source, diagnostic, MATERIAL_BAD_SOURCE, key );
				}
				const bool rgb = source.Equal( key, "rgbgen" );
				if ( rgb ) {
					stage.constantRgb = false;
					stage.rgbWave	  = materialWave_t( );
					for ( int channel = 0; channel < 3; ++channel ) {
						stage.color[ channel ] = 1;
					}
					rgbVertex					= false;
					rgbInverse					= false;
					stage.sourceLightingDiffuse = false;
				} else {
					stage.constantAlpha = false;
					stage.alphaWave		= materialWave_t( );
					stage.color[ 3 ]	= 1;
					stage.portalFadeDistance  = 0;
					stage.sourceAlphaSpecular = false;
					alphaVertex	 = false;
					alphaInverse = false;
				}
				if ( !rgb && source.Equal( cursor, "portal" ) ) {
					++cursor;
					stage.portalFadeDistance = 256;
					if ( cursor < end && !source.Number( cursor++, stage.portalFadeDistance ) ) {
						return Fail( source, diagnostic, MATERIAL_BAD_SOURCE, key );
					}
					if ( stage.portalFadeDistance <= 0 || stage.portalFadeDistance > 1000000 ) {
						return Fail( source, diagnostic, MATERIAL_BAD_SOURCE, key );
					}
					continue;
				} else if ( source.Equal( cursor, "wave" ) ) {
					++cursor;
					materialWave_t &wave = rgb ? stage.rgbWave : stage.alphaWave;
					for ( int kind = materialWave_t::SIN; cursor < end && kind <= materialWave_t::RANDOM_STEP;
						  ++kind ) {
						if ( source.Equal( cursor, WaveName( static_cast<materialWave_t::kind_t>( kind ) ) ) ) {
							wave.kind = static_cast<materialWave_t::kind_t>( kind );
							break;
						}
					}
					if ( wave.kind == materialWave_t::NONE ) {
						return Fail( source, diagnostic, MATERIAL_UNSUPPORTED, cursor );
					}
					++cursor;
					for ( int value = 0; value < 4; ++value ) {
						if ( cursor >= end || !source.Number( cursor++, wave.values[ value ] ) ||
							 wave.values[ value ] < -1000000 || wave.values[ value ] > 1000000 ) {
							return Fail( source, diagnostic, MATERIAL_BAD_SOURCE, key );
						}
					}
					++approximations;
					continue;
				} else if ( source.Equal( cursor, "const" ) ) {
					++cursor;
					if ( rgb && ( cursor >= end || source.Token( cursor++ )->kind != SHADER_LPAREN ) ) {
						return Fail( source, diagnostic, MATERIAL_BAD_SOURCE, key );
					}
					for ( int channel = rgb ? 0 : 3; channel < ( rgb ? 3 : 4 ); ++channel ) {
						float value;
						if ( cursor >= end || !source.Number( cursor++, value ) || value < 0 || value > 1 ) {
							return Fail( source, diagnostic, MATERIAL_BAD_SOURCE, key );
						}
						stage.color[ channel ] = float( int( value * 255.0f ) ) / 255.0f;
					}
					if ( rgb && ( cursor >= end || source.Token( cursor++ )->kind != SHADER_RPAREN ) ) {
						return Fail( source, diagnostic, MATERIAL_BAD_SOURCE, key );
					}
					if ( rgb ) {
						stage.constantRgb = true;
					} else {
						stage.constantAlpha = true;
					}
					continue;
				} else if ( source.Equal( cursor, "vertex" ) || ( rgb && source.Equal( cursor, "exactvertex" ) ) ) {
					if ( rgb ) {
						rgbVertex = true;
						stage.sourceVertexLighting = source.Equal( cursor, "vertex" );
						// Raven's rgbGen vertex selects vertex alpha when the current alpha mode is identity.
						if ( source.Equal( cursor, "vertex" ) && !alphaInverse && !stage.constantAlpha &&
							 stage.alphaWave.kind == materialWave_t::NONE ) {
							alphaVertex = true;
						}
					} else {
						alphaVertex = true;
					}
				} else if ( source.Equal( cursor, "oneminusvertex" ) ) {
					if ( rgb ) {
						rgbInverse = true;
					} else {
						alphaInverse = true;
					}
				} else if ( rgb && ( source.Equal( cursor, "lightingdiffuse" ) ||
									 ( settings.actorFill && source.Equal( cursor, "lightingdiffuseentity" ) ) ) ) {
					stage.sourceLightingDiffuse = true;
					stage.entityTint			= source.Equal( cursor, "lightingdiffuseentity" );
					++approximations;
				} else if ( !rgb && source.Equal( cursor, "lightingspecular" ) ) {
					stage.sourceAlphaSpecular = true;
				} else if ( !source.Equal( cursor, "identity" ) &&
							!( rgb && source.Equal( cursor, "identitylighting" ) ) ) {
					return Fail( source, diagnostic, MATERIAL_UNSUPPORTED, cursor );
				}
				if ( source.Equal( cursor, "identitylighting" ) ) {
					++approximations;
				}
				++cursor;
			} else if ( source.Equal( key, "glow" ) ) {
				stage.glow = true;
			} else if ( source.Equal( key, "detail" ) ) {
				stage.detail = true;
			} else if ( source.Equal( key, "tcmod" ) ) {
				if ( stage.modifierCount == 4 ) {
					return Fail( source, diagnostic, MATERIAL_WORK_LIMIT, key );
				}
				if ( cursor >= end ) {
					return Fail( source, diagnostic, MATERIAL_BAD_SOURCE, key );
				}
				materialStage_t::modifier_t &modifier  = stage.modifiers[ stage.modifierCount++ ];
				int							 arguments = 0;
				if ( source.Equal( cursor, "scroll" ) ) {
					modifier.kind = materialStage_t::UV_SCROLL;
					arguments	  = 2;
					++approximations;
				} else if ( source.Equal( cursor, "entitytranslate" ) && settings.assumeZeroEntityTextureOffset ) {
					// Raven scrolls by shaderTexCoord on the current render entity.
					// Static MD3 pickups and BSP surfaces have no per-entity shift.
					if ( stage.environment ) {
						--stage.modifierCount;
					}
					modifier.kind = materialStage_t::UV_SCROLL;
					++approximations;
				} else if ( source.Equal( cursor, "scale" ) ) {
					modifier.kind = materialStage_t::UV_SCALE;
					arguments	  = 2;
				} else if ( source.Equal( cursor, "transform" ) ) {
					// RB_CalcTransformTexCoords with an identity linear part
					// is a fixed offset, independent of the shader clock.
					for ( int i = 0; i < 4; ++i ) {
						float coefficient;
						if ( cursor + 1 + i >= end || !source.Number( cursor + 1 + i, coefficient ) ) {
							return Fail( source, diagnostic, MATERIAL_BAD_SOURCE, key );
						}
						if ( coefficient != ( i == 0 || i == 3 ? 1.0f : 0.0f ) ) {
							return Fail( source, diagnostic, MATERIAL_UNSUPPORTED, cursor );
						}
					}
					cursor += 4;
					modifier.kind = materialStage_t::UV_TRANSLATE;
					arguments	  = 2;
				} else if ( source.Equal( cursor, "rotate" ) ) {
					modifier.kind = materialStage_t::UV_ROTATE;
					arguments	  = 1;
					++approximations;
				} else if ( source.Equal( cursor, "stretch" ) ) {
					++cursor;
					for ( int kind = materialWave_t::SIN; cursor < end && kind <= materialWave_t::RANDOM_STEP;
						  ++kind ) {
						if ( source.Equal( cursor, WaveName( static_cast<materialWave_t::kind_t>( kind ) ) ) ) {
							modifier.wave = static_cast<materialWave_t::kind_t>( kind );
							break;
						}
					}
					if ( modifier.wave == materialWave_t::NONE ) {
						return Fail( source, diagnostic, MATERIAL_UNSUPPORTED, cursor );
					}
					modifier.kind = materialStage_t::UV_STRETCH;
					arguments	  = 4;
					++approximations;
				} else if ( source.Equal( cursor, "turb" ) ) {
					modifier.kind = materialStage_t::UV_TURB;
					arguments	  = 4;
					++approximations;
				} else {
					return Fail( source, diagnostic, MATERIAL_UNSUPPORTED, cursor );
				}
				++cursor;
				for ( int argument = 0; argument < arguments; ++argument ) {
					if ( cursor >= end || !source.Number( cursor++, modifier.values[ argument ] ) ||
						 modifier.values[ argument ] < -1000000 || modifier.values[ argument ] > 1000000 ) {
						return Fail( source, diagnostic, MATERIAL_BAD_SOURCE, key );
					}
				}
			} else if ( source.Equal( key, "depthwrite" ) ) {
				stage.depthWrite = true;
			} else if ( source.Equal( key, "depthfunc" ) && cursor < end && source.Equal( cursor, "equal" ) ) {
				stage.depthEqual = true;
				++cursor;
				++approximations;
			} else if ( source.Equal( key, "tcgen" ) && cursor < end &&
						( source.Equal( cursor, "base" ) || source.Equal( cursor, "environment" ) ||
						  ( source.Equal( cursor, "lightmap" ) && strcmp( stage.image, "$lightmap" ) == 0 ) ) ) {
				stage.environment = source.Equal( cursor, "environment" );
				++cursor;
			} else {
				return Fail( source, diagnostic, MATERIAL_UNSUPPORTED, key );
			}
		}
	}
	if ( stage.image[ 0 ] == '\0' ) {
		return Fail( source, diagnostic, MATERIAL_BAD_SOURCE, -1 );
	}
	if ( terrainBlend && alphaVertex && !rgbVertex && !rgbInverse && !alphaInverse && stage.blend == MATERIAL_ALPHA &&
		 stage.alphaTest == MATERIAL_ALPHA_NONE && !stage.depthWrite && !stage.animated && !stage.environment ) {
		*terrainBlend	  = true;
		stage.vertexColor = true;
		stage.diffuse	  = true;
		return true;
	}
	// Native vertexColor modulates all channels. Independent source channels need
	// geometry attribute preparation; never silently tint RGB to recover alpha.
	// Procedural sprites generate their own vertex channels. Their exactVertex RGB
	// does not require the receiver mesh to supply per-vertex alpha.
	const bool spriteRgb		 = stage.surfaceSprites && rgbVertex && !stage.sourceVertexLighting && !alphaVertex;
	const bool alphaUnused		 = stage.alphaTest == MATERIAL_ALPHA_NONE && stage.blend != MATERIAL_ALPHA &&
								   stage.blend != MATERIAL_ALPHA_ADD && stage.blend != MATERIAL_CUSTOM;
	const bool opaqueVertexAlpha = settings.vertexAlphaIsOpaque && rgbVertex && stage.constantAlpha && !alphaVertex &&
								   !rgbInverse && !alphaInverse;
	if ( ( ( rgbVertex != alphaVertex || rgbInverse != alphaInverse ) && !alphaUnused && !opaqueVertexAlpha &&
		   !spriteRgb ) ||
		 ( alphaVertex && !rgbVertex ) || ( alphaInverse && !rgbInverse ) || ( rgbVertex && rgbInverse ) ) {
		return Fail( source, diagnostic, MATERIAL_UNSUPPORTED,
					 record->firstDirective < source.DirectiveCount( )
						 ? source.Directive( record->firstDirective )->firstToken
						 : -1 );
	}
	stage.vertexColor		 = rgbVertex;
	stage.inverseVertexColor = rgbInverse;
	return true;
}

class materialWriter_t {
public:
	materialWriter_t( idFile &target, const materialSettings_t &options, materialDiagnostic_t &result )
		: file( target ), settings( options ), diagnostic( result ) {
	}

	bool Text( const char *text ) {
		return Bytes( text, strlen( text ) );
	}

	bool Bytes( const void *data, size_t length ) {
		if ( diagnostic.error != MATERIAL_OK ) {
			return false;
		}
		if ( length > settings.outputLimit - diagnostic.bytesWritten ) {
			diagnostic.error = MATERIAL_OUTPUT_LIMIT;
			return false;
		}
		const int written = file.Write( data, int( length ) );
		if ( written > 0 && size_t( written ) <= length ) {
			diagnostic.bytesWritten += uint64_t( written );
		}
		if ( written != int( length ) ) {
			diagnostic.error = MATERIAL_WRITE_ERROR;
			return false;
		}
		return true;
	}

	bool Scalar( float value ) {
		char text[ 64 ];
		idStr::snPrintf( text, sizeof( text ), "%.9g", double( value ) );
		for ( int i = 0; text[ i ] != '\0'; ++i ) {
			if ( text[ i ] == ',' ) {
				text[ i ] = '.';
			}
		}
		return Text( text );
	}

	void Clock( ) {
		// Raven's EF_DISABLE_SHADER_ANIM makes the current render time
		// the entity's start time. Resume on the global clock when cleared.
		// BSP flares use parm11 for their minimum radius, never a stop flag.
		Text( settings.entityShaderClock && !settings.surfaceFlare ? "( time * ( parm11 == 0 ) )" : "time" );
	}

	void WaveValue( materialWave_t::kind_t kind, const float values[ 4 ], const char *nativeName ) {
		Scalar( values[ 0 ] );
		Text( " + " );
		Scalar( values[ 1 ] );
		Text( " * " );
		if ( kind == materialWave_t::RANDOM_STEP ) {
			Text( "( " );
		}
		if ( kind == materialWave_t::SIN ) {
			Text( "sinTable[ " );
			Scalar( values[ 2 ] );
			Text( " + " );
			Clock( );
			Text( " * " );
			Scalar( values[ 3 ] );
		} else {
			Text( nativeName );
			Text( WaveSuffix( kind ) );
			if ( kind == materialWave_t::RANDOM_STEP ) {
				// Raven random uses millisecond phase and a threshold, not a rate.
				Text( "[ ( " );
				Clock( );
				Text( " * 1000 + " );
				Scalar( values[ 2 ] );
				Text( " ) / 256" );
			} else if ( kind == materialWave_t::NOISE ) {
				Text( "[ ( " );
				Clock( );
				Text( " + " );
				Scalar( values[ 2 ] );
				Text( " ) * " );
				Scalar( values[ 3 ] );
				Text( " / 256" );
			} else {
				Text( "[ " );
				Scalar( values[ 2 ] );
				Text( " + " );
				Clock( );
				Text( " * " );
				Scalar( values[ 3 ] );
			}
		}
		Text( " ]" );
		if ( kind == materialWave_t::RANDOM_STEP ) {
			Text( " <= " );
			Scalar( values[ 3 ] );
			Text( " )" );
		}
	}

	void Wave( const materialWave_t &wave, const char *nativeName ) {
		Text( nativeName );
		Text( "_waveClamp[ " );
		WaveValue( wave.kind, wave.values, nativeName );
		Text( " ]\n" );
	}

private:
	idFile					 &file;
	const materialSettings_t &settings;
	materialDiagnostic_t	 &diagnostic;
};
} // namespace

const char *materialStage_t::FrameImage( int frame ) const {
	return frame >= 0 && frame < frameCount && frame < MAX_MATERIAL_FRAMES
			   ? ( frame == 0 ? image : frameImages[ frame - 1 ] )
			   : NULL;
}

int MaterialImageCount( const materialPlan_t &plan ) {
	int count = 0;
	for ( int i = 0; i < plan.stages.Num( ); ++i ) {
		if ( plan.stages[ i ].frameCount < 1 || plan.stages[ i ].frameCount > MAX_MATERIAL_FRAMES ||
			 plan.stages[ i ].frameCount > MAX_MATERIAL_IMAGE_STAGES - count ) {
			return -1;
		}
		count += plan.stages[ i ].frameCount;
	}
	return count;
}

bool WriteInverseAlphaEmission( idFile &file, const unsigned char *rgba, size_t length, int width, int height,
								const materialSettings_t &settings, materialDiagnostic_t &diagnostic,
								const mountedGlowFrame_t *glow ) {
	diagnostic = materialDiagnostic_t( );
	if ( rgba == NULL || width < 1 || width > 65535 || height < 1 || height > 65535 ) {
		diagnostic.error = MATERIAL_BAD_SOURCE;
		return false;
	}
	const uint64_t pixels = uint64_t( width ) * uint64_t( height );
	if ( pixels * 4 != length ) {
		diagnostic.error = MATERIAL_BAD_SOURCE;
		return false;
	}
	if ( pixels > settings.limits.maximumReferences ) {
		diagnostic.error = MATERIAL_WORK_LIMIT;
		return false;
	}
	if ( pixels * 4 + 18 > settings.outputLimit ) {
		diagnostic.error = MATERIAL_OUTPUT_LIMIT;
		return false;
	}
	if ( settings.limits.cancelled != NULL && settings.limits.cancelled( settings.limits.context ) ) {
		diagnostic.error = MATERIAL_CANCELLED;
		return false;
	}
	unsigned char header[ 18 ] = { 0 };
	header[ 2 ]				   = 2;
	header[ 12 ]			   = static_cast<unsigned char>( width & 255 );
	header[ 13 ]			   = static_cast<unsigned char>( width >> 8 );
	header[ 14 ]			   = static_cast<unsigned char>( height & 255 );
	header[ 15 ]			   = static_cast<unsigned char>( height >> 8 );
	header[ 16 ]			   = 32;
	header[ 17 ]			   = 0x28;
	materialWriter_t out( file, settings, diagnostic );
	out.Bytes( header, sizeof( header ) );
	unsigned char row[ 4096 ];
	for ( uint64_t first = 0; first < pixels && diagnostic.error == MATERIAL_OK; ) {
		if ( settings.limits.cancelled != NULL && settings.limits.cancelled( settings.limits.context ) ) {
			diagnostic.error = MATERIAL_CANCELLED;
			break;
		}
		const int count = int( Min( pixels - first, uint64_t( sizeof( row ) / 4 ) ) );
		for ( int i = 0; i < count; ++i ) {
			const unsigned char inverse = 255 - rgba[ ( first + i ) * 4 + 3 ];
			const unsigned char *color	 = NULL;
			if ( glow != NULL ) {
				const uint64_t pixel = first + i;
				const int	   x	 = int( pixel % width );
				const int	   y	 = int( pixel / width );
				const int	   u =
					int( ( ( uint64_t( 2 * x + 1 ) * MOUNTED_GLOW_FRAMES + uint64_t( glow->phase ) * 2 * width ) *
						   glow->width / ( uint64_t( 2 * width ) * MOUNTED_GLOW_FRAMES ) ) %
						 glow->width );
				const int v = int( uint64_t( 2 * y + 1 ) * glow->height / ( 2 * height ) );
				color		= glow->rgba + ( v * glow->width + u ) * 4;
			}
			for ( int channel = 0; channel < 3; ++channel ) {
				row[ i * 4 + channel ] = color != NULL ? ( inverse * color[ 2 - channel ] + 127 ) / 255 : inverse;
			}
			row[ i * 4 + 3 ]			= 255;
		}
		out.Bytes( row, count * 4 );
		first += count;
		diagnostic.references += count;
	}
	return diagnostic.error == MATERIAL_OK;
}

void materialPlan_t::Clear( ) {
	excludedSurfaceSpriteStages = 0;
	sourcePortal				= false;
	portalFadeDistance			= 0;
	sourceFog = false;
	fogDepth  = 0;
	for ( int axis = 0; axis < 3; ++axis ) {
		fogColor[ axis ] = 0;
	}
	stages.Clear( );
	sourceSky			  = false;
	sourceNoCompression	  = false;
	skyBox[ 0 ]			  = '\0';
	sourceCloudHeight	  = 0;
	sourceForcefield	  = false;
	sourceForceSight		  = false;
	sourceWater			  = false;
	sourceLava				  = false;
	sourceSlime				  = false;
	sourceFlare[ 0 ]		  = '\0';
	sourceNoVertexShadows = false;
	sourceOpaqueSort		  = false;
	sourceDecalSort			  = false;
	sourceSeeThroughSort  = false;
	sourcePolygonOffset	  = false;
	sourceSprite		  = false;
	terrainBlend			  = false;
	sourceTube				  = false;
	sourceWaveDeform	  = false;
	sourceCrystalReflectionUv = false;
	mountedGlowImage[ 0 ]	  = '\0';
	sourceWaveSpread	  = 0;
	for ( int i = 0; i < 4; ++i ) {
		sourceWave[ i ] = 0;
	}
	sourceTessellationSize = -1;
	nativeSpecular = false;
	for ( int i = 0; i < 3; ++i ) {
		specularColor[ i ] = 0.1f;
	}
	nativeReflectionImage[ 0 ] = '\0';
	nativeReflectionGain		   = 0;
	reflectionInverseAlpha		   = -1;
	reflectionAlpha				   = -1;
	reflectionScale[ 0 ]		   = 1;
	reflectionScale[ 1 ]		   = 1;
	nativeReflectionStage	   = -1;
	reflectionModulatesDestination = false;
	reflectionScreen			   = false;
	reflectionDoubleModulate	   = false;
	nativeReflectionAlpha		   = false;
	replacedEnvironmentStages = 0;
	enabledDetailStages		  = 0;
	surface					 = nativeSurfaceProfile_t( );
	sourceMaterial			 = -1;
	sourceMetalSteps		 = false;
	sourceNoLightmap		 = false;
	sourceOnlyVertexLighting = false;
	sourceNonOpaque			 = false;
	sourceDetail			 = false;
	sourceNoDynamicLight	 = false;
	implicitImage		   = false;
	nativeBodyOverride		   = false;
	valid				   = false;
	translucent			   = false;
	twoSided			   = false;
	noShadows			   = false;
	noMarks				   = false;
	nonSolid			   = false;
	noPicMip			   = false;
	noMipMaps			   = false;
	sourceShader		   = -1;
	excludedLightmapStages = 0;
	retainedLightingLines  = 0;
	editorOnlyLines		   = 0;
	approximations		   = 0;
}

bool IsPortalShader( const shaderView_t &source, int shader ) {
	const shaderRecord_t *record = source.Shader( shader );
	if ( record == NULL ) {
		return false;
	}
	for ( int i = record->firstDirective; i < record->firstDirective + record->directiveCount; ++i ) {
		const shaderDirective_t *directive = source.Directive( i );
		if ( directive->stage == -1 && source.Equal( directive->firstToken, "portal" ) ) {
			return true;
		}
	}
	return false;
}

static bool UsesDetentionPanelMask( const shaderView_t &source, int shader ) {
	const shaderRecord_t *record = source.Shader( shader );
	return record != NULL && source.Equal( record->nameToken, "textures/impdetention/512_512lights" );
}

static void WriteWaterFlow( materialWriter_t &out, const materialStage_t &stage ) {
	for ( int i = 0; i < stage.modifierCount; ++i ) {
		const materialStage_t::modifier_t &modifier = stage.modifiers[ i ];
		if ( modifier.kind == materialStage_t::UV_SCROLL ) {
			out.Clock( );
			out.Text( " * " );
			out.Scalar( modifier.values[ 0 ] );
			out.Text( ", " );
			out.Clock( );
			out.Text( " * " );
			out.Scalar( modifier.values[ 1 ] );
			return;
		}
	}
	out.Text( "0, 0" );
}

// Each reflection stage captures just one plane per frame. Only the still
// basin has one water level. Keep the two moving surfaces in screen space.
static void WriteAcademyWater( materialWriter_t &out, const shaderView_t &source, const materialPlan_t &plan ) {
	const shaderRecord_t *record = source.Shader( plan.sourceShader );
	if ( !record || plan.stages.Num( ) < 2 ) {
		return;
	}
	const bool basin = source.Equal( record->nameToken, "textures/common/Water_Yavin2" );
	const bool falls = source.Equal( record->nameToken, "textures/h_evil/wfall" );
	if ( !basin && !falls && !source.Equal( record->nameToken, "textures/h_evil/lakewater" ) ) {
		return;
	}
	// Capture opaque scenery here. Implicit _currentRender sorting would
	// refract foreground effects drawn at sort close, including saber blades.
	out.Text( "needCurrentRender\nsort medium\n" );
	// Keep Raven's layers underneath the animated normals, including the
	// waterfall foam. A fully opaque pass loses the original water colour.
	if ( basin ) {
		out.Text( "{\nif glslPrograms == 1\nreflectionRenderMap 1024 512\n}\n" );
	}
	out.Text( "{\nif glslPrograms == 1\nblend blend\nalpha " );
	out.Scalar( basin ? 0.68f : falls ? 0.21f : 0.48f );
	out.Text( R"(
glslProgram "glsl/Water.glsl"
shaderParm fRefractionIndexAndPower 1.33, 5
shaderParm vColorLight 0.42, 0.70, 0.68
shaderParm vColorDark 0.14, 0.36, 0.34
shaderParm POTCorrection currentRenderTextureScale
shaderParm TextureTranslateScale )" );
	WriteWaterFlow( out, plan.stages[ 0 ] );
	out.Text( R"(, 0.8, 0.5
shaderParm TextureTranslateScale2 )" );
	WriteWaterFlow( out, plan.stages[ plan.stages.Num( ) - 1 ] );
	out.Text( R"(, 2, 2
shaderParm vFogColor 0.18, 0.35, 0.36, 0.45
shaderParm vDistortionScale 10, 4, 0.65, 0.35
shaderParm localEyePos viewOrigin
shaderTexture NoiseNormalTexture linear uncompressed textures/q4x_q4xdm2/lava1_local.tga
shaderTexture NoiseNormalTexture2 linear uncompressed textures/q4x_q4xdm2/lava1_local.tga
shaderTexture ReflectTexture )" );
	out.Text( basin ? "_reflectionRender" : "_currentRender" );
	out.Text( "\nshaderTexture RefractTexture _currentRender\n}\n" );
}

static bool IsKejimPuzzleOverlay( const shaderView_t &source, int nameToken ) {
	const char *const colors[] = { "red", "green", "blue" };
	for ( const char *color : colors ) {
		for ( int digit = 1; digit <= 3; ++digit ) {
			char shaderName[ 64 ];
			idStr::snPrintf( shaderName, sizeof( shaderName ), "textures/kejim/%s_puzzle0%d", color, digit );
			if ( source.Equal( nameToken, shaderName ) ) {
				return true;
			}
		}
	}
	return false;
}

struct compositeShaderExclusion_t {
	const char	   *sourceMaterial;
	const char	   *bodyImage;
	materialAlpha_t alphaTest;
};

// Explicit native-body policy, keyed by source material rather than map/entity identity.
// These entries intentionally omit the composite's animated/unlit passes.
static const compositeShaderExclusion_t compositeShaderExclusions[] = {
	{ "textures/kejim/compwall01", "textures/kejim/compwall01", MATERIAL_ALPHA_NONE },
	{ "models/map_objects/kejim/dish", "models/map_objects/kejim/dish", MATERIAL_ALPHA_GE128 } };

bool PlanMaterial( const shaderView_t &source, int shader, const materialSettings_t &settings, materialPlan_t &plan,
				   materialDiagnostic_t &diagnostic ) {
	plan.Clear( );
	diagnostic					 = materialDiagnostic_t( );
	const shaderRecord_t *record = source.Shader( shader );
	if ( record == NULL || settings.maximumStages < 0 ) {
		return Fail( source, diagnostic, MATERIAL_BAD_SOURCE, -1 );
	}
	if ( record->stageCount > settings.maximumStages ) {
		return Fail( source, diagnostic, MATERIAL_WORK_LIMIT, record->nameToken );
	}
	diagnostic.requiredBytes = source.MemoryBytes( ) + uint64_t( source.SourceBytes( ) ) + 4096 +
							   uint64_t( record->stageCount + 16 ) * sizeof( materialStage_t );
	if ( diagnostic.requiredBytes > settings.limits.memoryLimit ) {
		return Fail( source, diagnostic, MATERIAL_MEMORY_LIMIT, record->nameToken );
	}
	if ( !Poll( source, settings, diagnostic, record->nameToken ) ) {
		return false;
	}
	for ( const compositeShaderExclusion_t &excluded : compositeShaderExclusions ) {
		if ( !source.Equal( record->nameToken, excluded.sourceMaterial ) ) {
			continue;
		}
		bool foundBody = false;
		for ( int i = record->firstDirective; i < record->firstDirective + record->directiveCount; ++i ) {
			const shaderDirective_t *directive = source.Directive( i );
			if ( !Poll( source, settings, diagnostic, directive->firstToken ) ) {
				return false;
			}
			foundBody = foundBody || ( directive->stage >= 0 && directive->tokenCount == 2 &&
									   ( source.Equal( directive->firstToken, "map" ) ||
										 source.Equal( directive->firstToken, "clampmap" ) ) &&
									   source.Equal( directive->firstToken + 1, excluded.bodyImage ) );
		}
		if ( !foundBody ) {
			return Fail( source, diagnostic, MATERIAL_BAD_SOURCE, record->nameToken );
		}
		const uint64_t references = diagnostic.references;
		if ( references >= settings.limits.maximumReferences ) {
			return Fail( source, diagnostic, MATERIAL_WORK_LIMIT, record->nameToken );
		}
		materialSettings_t bodySettings = settings;
		bodySettings.limits.maximumReferences -= references;
		if ( !PlanImplicitMaterial( excluded.bodyImage, bodySettings, plan, diagnostic ) ) {
			return false;
		}
		diagnostic.references += references;
		plan.stages[ 0 ].alphaTest = excluded.alphaTest;
		plan.nativeBodyOverride	   = true;
		return true;
	}
	bool projected = false;
	// The projected symbol sits on the same plane as the console's world screen.
	plan.sourcePolygonOffset = IsKejimPuzzleOverlay( source, record->nameToken );
	for ( int i = record->firstDirective; i < record->firstDirective + record->directiveCount; ++i ) {
		const shaderDirective_t *directive = source.Directive( i );
		if ( directive->stage != -1 ) {
			continue;
		}
		const int key = directive->firstToken;
		if ( !Poll( source, settings, diagnostic, key ) ) {
			return false;
		}
		if ( source.Equal( key, "portal" ) && directive->tokenCount == 1 ) {
			if ( plan.sourcePortal ) {
				return Fail( source, diagnostic, MATERIAL_BAD_SOURCE, key );
			}
			plan.sourcePortal = true;
		} else if ( source.Equal( key, "fogparms" ) ) {
			if ( plan.fogDepth > 0 || !DecodeShaderFogParameters( source, i, plan.fogColor, plan.fogDepth ) ) {
				return Fail( source, diagnostic, MATERIAL_BAD_SOURCE, key );
			}
		} else if ( source.Equal( key, "skyparms" ) ) {
			char name[ 512 ];
			if ( directive->tokenCount != 4 || !source.CopyToken( key + 1, name, sizeof( name ) ) ||
				 !archiveView_t::Normalize( name, plan.skyBox ) || strlen( plan.skyBox ) > 500 ||
				 !source.Number( key + 2, plan.sourceCloudHeight ) || plan.sourceCloudHeight < 0 ||
				 plan.sourceCloudHeight > 1000000 || !source.Equal( key + 3, "-" ) ) {
				return Fail( source, diagnostic, MATERIAL_UNSUPPORTED, key );
			}
			plan.sourceSky = true;
		} else if ( source.Equal( key, "notc" ) && directive->tokenCount == 1 ) {
			plan.sourceNoCompression = true;
		} else if ( source.Equal( key, "q3map_novertexshadows" ) && directive->tokenCount == 1 ) {
			plan.sourceNoVertexShadows = true;
			++plan.retainedLightingLines;
			++plan.approximations;
		} else if ( source.Equal( key, "polygonoffset" ) && directive->tokenCount == 1 ) {
			plan.sourcePolygonOffset = true;
		} else if ( source.Equal( key, "sort" ) && directive->tokenCount == 2 ) {
			plan.sourceOpaqueSort	  = source.Equal( key + 1, "opaque" );
			plan.sourceDecalSort	  = source.Equal( key + 1, "decal" );
			plan.sourceSeeThroughSort = source.Equal( key + 1, "seethrough" );
			if ( !plan.sourceOpaqueSort && !plan.sourceSeeThroughSort && !plan.sourceDecalSort ) {
				return Fail( source, diagnostic, MATERIAL_UNSUPPORTED, key + 1 );
			}
			plan.approximations += plan.sourceSeeThroughSort ? 1 : 0;
		} else if ( source.Equal( key, "deformvertexes" ) && directive->tokenCount == 2 &&
					( source.Equal( key + 1, "autosprite" ) || source.Equal( key + 1, "autosprite2" ) ) ) {
			if ( plan.sourceSprite || plan.sourceWaveDeform ) {
				return Fail( source, diagnostic, MATERIAL_BAD_SOURCE, key );
			}
			plan.sourceSprite = true;
			plan.sourceTube	  = source.Equal( key + 1, "autosprite2" );
		} else if ( source.Equal( key, "deformvertexes" ) && directive->tokenCount == 8 &&
					source.Equal( key + 1, "wave" ) && source.Equal( key + 3, "sin" ) ) {
			if ( plan.sourceSprite || plan.sourceWaveDeform || !source.Number( key + 2, plan.sourceWaveSpread ) ||
				 plan.sourceWaveSpread < 0 || plan.sourceWaveSpread > 1000000 ) {
				return Fail( source, diagnostic, MATERIAL_BAD_SOURCE, key );
			}
			for ( int i = 0; i < 4; ++i ) {
				if ( !source.Number( key + 4 + i, plan.sourceWave[ i ] ) || plan.sourceWave[ i ] < -1000000 ||
					 plan.sourceWave[ i ] > 1000000 ) {
					return Fail( source, diagnostic, MATERIAL_BAD_SOURCE, key );
				}
			}
			plan.sourceWaveDeform = true;
			++plan.approximations;
		} else if ( source.Equal( key, "q3map_tcgen" ) ) {
			projected = true;
			// Q3Map already projected the base ST coordinates in the BSP. Reapplying
			// the projection here would lose surface offsets and double-scale the image.
			if ( directive->tokenCount != 12 || !source.Equal( key + 1, "ivector" ) ) {
				return Fail( source, diagnostic, MATERIAL_UNSUPPORTED, key );
			}
			for ( int axis = 0; axis < 2; ++axis ) {
				const int first = key + 2 + axis * 5;
				if ( source.Token( first )->kind != SHADER_LPAREN ||
					 source.Token( first + 4 )->kind != SHADER_RPAREN ) {
					return Fail( source, diagnostic, MATERIAL_BAD_SOURCE, first );
				}
				bool nonzero = false;
				for ( int component = 1; component <= 3; ++component ) {
					float value;
					if ( !source.Number( first + component, value ) ) {
						return Fail( source, diagnostic, MATERIAL_BAD_SOURCE, first + component );
					}
					nonzero |= value != 0.0f;
				}
				if ( !nonzero ) {
					return Fail( source, diagnostic, MATERIAL_BAD_SOURCE, first );
				}
			}
		} else if ( source.Equal( key, "q3map_texturesize" ) ) {
			// Q3Map used these dimensions when generating the BSP texture coordinates.
			float width;
			float height;
			if ( directive->tokenCount != 3 || !source.Number( key + 1, width ) || !source.Number( key + 2, height ) ||
				 width <= 0 || height <= 0 ) {
				return Fail( source, diagnostic, MATERIAL_BAD_SOURCE, key );
			}
		} else if ( source.Equal( key, "q3map_shadeangle" ) ) {
			// The input BSP already contains normals from the offline smoothing pass.
			float angle;
			if ( directive->tokenCount != 2 || !source.Number( key + 1, angle ) || angle < 0 || angle > 360 ) {
				return Fail( source, diagnostic, MATERIAL_BAD_SOURCE, key );
			}
		} else if ( directive->tokenCount == 1 &&
					( source.Equal( key, "q3map_nonplanar" ) || source.Equal( key, "q3map_splotchfix" ) ||
					  source.Equal( key, "q3map_alphashadow" ) || source.Equal( key, "q3map_structural" ) ||
					  source.Equal( key, "q3map_vlight" ) || source.Equal( key, "q3map_forcemeta" ) ||
					  source.Equal( key, "q3map_clipmodel" ) ) ) {
			// Q3Map compiler directives have no runtime stage.
			continue;
		} else if ( source.Equal( key, "q3map_tesssize" ) || source.Equal( key, "tesssize" ) ) {
			if ( directive->tokenCount != 2 || !source.Number( key + 1, plan.sourceTessellationSize ) ||
				 plan.sourceTessellationSize < 0 || plan.sourceTessellationSize > 65536 ) {
				return Fail( source, diagnostic, MATERIAL_BAD_SOURCE, key );
			}
			++plan.approximations;
		} else if ( source.Equal( key, "material" ) || source.Equal( key, "q3map_material" ) ) {
			char name[ 64 ];
			if ( directive->tokenCount != 2 || !source.CopyToken( key + 1, name, sizeof( name ) ) ) {
				return Fail( source, diagnostic, MATERIAL_BAD_SOURCE, key );
			}
			plan.sourceMaterial = RavenMaterialId( name );
			if ( plan.sourceMaterial < 0 ) {
				return Fail( source, diagnostic, MATERIAL_UNSUPPORTED, key );
			}
			++plan.approximations;
		} else if ( source.Equal( key, "q3map_nolightmap" ) || source.Equal( key, "q3map_onlyvertexlighting" ) ) {
			if ( directive->tokenCount != 1 ) {
				return Fail( source, diagnostic, MATERIAL_BAD_SOURCE, key );
			}
			plan.sourceNoLightmap = plan.sourceNoLightmap || source.Equal( key, "q3map_nolightmap" );
			plan.sourceOnlyVertexLighting =
				plan.sourceOnlyVertexLighting || source.Equal( key, "q3map_onlyvertexlighting" );
			++plan.retainedLightingLines;
			++plan.approximations;
		} else if ( source.LightingKind( i ) != SHADER_LIGHT_NONE ) {
			++plan.retainedLightingLines;
		} else if ( source.Equal( key, "q3map_flare" ) ) {
			char name[ 512 ];
			if ( directive->tokenCount != 2 || !source.CopyToken( key + 1, name, sizeof( name ) ) ||
				 !archiveView_t::Normalize( name, plan.sourceFlare ) ) {
				return Fail( source, diagnostic, MATERIAL_BAD_SOURCE, key );
			}
			++plan.retainedLightingLines;
			++plan.approximations;
		} else if ( source.Equal( key, "qer_editorimage" ) || source.Equal( key, "qer_trans" ) ||
					( source.Equal( key, "qer_nocarve" ) && directive->tokenCount == 1 ) ) {
			++plan.editorOnlyLines;
		} else if ( source.Equal( key, "cull" ) && directive->tokenCount == 2 ) {
			if ( source.Equal( key + 1, "none" ) || source.Equal( key + 1, "disable" ) ||
				 source.Equal( key + 1, "twosided" ) ) {
				plan.twoSided = true;
			} else if ( source.Equal( key + 1, "back" ) || source.Equal( key + 1, "backsided" ) ) {
				plan.twoSided = false;
			} else {
				return Fail( source, diagnostic, MATERIAL_UNSUPPORTED, key );
			}
		} else if ( source.Equal( key, "surfaceparm" ) && directive->tokenCount == 2 ) {
			if ( !SurfaceParm( source, key + 1, plan ) ) {
				return Fail( source, diagnostic, MATERIAL_UNSUPPORTED, key );
			}
		} else if ( source.Equal( key, "nopicmip" ) && directive->tokenCount == 1 ) {
			plan.noPicMip = true;
		} else if ( source.Equal( key, "nomipmaps" ) && directive->tokenCount == 1 ) {
			plan.noMipMaps = true;
			plan.noPicMip  = true;
		} else {
			return Fail( source, diagnostic, MATERIAL_UNSUPPORTED, key );
		}
	}
	if ( plan.sourcePortal && ( plan.sourceFog || plan.sourceSky || plan.sourceSprite || plan.sourceWaveDeform ) ) {
		return Fail( source, diagnostic, MATERIAL_UNSUPPORTED, record->nameToken );
	}
	plan.surface.type = NativeRavenMaterial( plan.sourceMaterial );
	plan.surface.step = RavenSurfaceStep( plan.sourceMaterial );
	plan.surface.metalSteps = plan.sourceMetalSteps;
	if ( plan.sourceMaterial <= 0 && plan.sourceMetalSteps ) {
		plan.surface.type = SURFACE_METAL;
	}
	if ( plan.sourceFog || plan.fogDepth > 0 ) {
		if ( !plan.sourceFog || plan.fogDepth <= 0 || plan.sourceSky ) {
			return Fail( source, diagnostic, MATERIAL_UNSUPPORTED, record->nameToken );
		}
		if ( record->stageCount == 0 ) {
			plan.nonSolid	  = true;
			plan.noShadows	  = true;
			plan.sourceShader = shader;
			plan.valid		  = true;
			return true;
		}
		// Raven can use the same shader for a fog brush and a drawable surface.
		// Keep fog metadata for the volume and translate its stages independently.
	}
	if ( plan.sourceSky ) {
		if ( record->stageCount > 1 || plan.skyBox[ 0 ] == '\0' || plan.sourceSprite || plan.sourceWaveDeform ||
			 plan.sourceWater || plan.sourceLava || plan.sourceSlime || plan.sourceSeeThroughSort ||
			 plan.sourceOpaqueSort || plan.sourceDecalSort || settings.maximumStages < 1 ) {
			return Fail( source, diagnostic, MATERIAL_UNSUPPORTED, record->nameToken );
		}
		if ( record->stageCount ) {
			plan.stages.SetNum( 1 );
			materialStage_t &cloud = plan.stages[ 0 ];
			if ( !Stage( source, record->firstStage, settings, cloud, diagnostic, plan.approximations ) ) {
				return false;
			}
			if ( !plan.HasSkyCube( ) || plan.sourceCloudHeight <= 0 || settings.maximumStages < 2 ||
				 cloud.blend != MATERIAL_ALPHA || cloud.depthWrite || cloud.alphaTest != MATERIAL_ALPHA_NONE ||
				 cloud.animated || cloud.video || cloud.environment || cloud.surfaceSprites ||
				 cloud.sourceLightingDiffuse || cloud.sourceAlphaSpecular || cloud.vertexColor ||
				 cloud.inverseVertexColor || cloud.entityTint || cloud.glow || cloud.image[ 0 ] == '$' ) {
				return Fail( source, diagnostic, MATERIAL_UNSUPPORTED, record->nameToken );
			}
		}
		plan.noShadows	  = true;
		plan.nonSolid	  = true;
		plan.noMarks	  = true;
		plan.sourceShader = shader;
		plan.valid		  = true;
		return true;
	}
	plan.stages.SetNum( record->stageCount );
	if ( source.Equal( record->nameToken, "models/map_objects/imp_mine/turret_chair_on" ) ) {
		if ( record->stageCount != 2 || !plan.sourceNoLightmap || !plan.sourceOnlyVertexLighting ) {
			return Fail( source, diagnostic, MATERIAL_UNSUPPORTED, record->nameToken );
		}
		materialStage_t	 glow;
		materialStage_t &skin = plan.stages[ 0 ];
		if ( !Stage( source, record->firstStage, settings, glow, diagnostic, plan.approximations ) ||
			 !Stage( source, record->firstStage + 1, settings, skin, diagnostic, plan.approximations ) ) {
			return false;
		}
		if ( strcmp( glow.image, "gfx/effects/redline" ) != 0 || glow.blend != MATERIAL_OPAQUE ||
			 glow.modifierCount != 1 || glow.modifiers[ 0 ].kind != materialStage_t::UV_SCROLL ||
			 glow.modifiers[ 0 ].values[ 0 ] != 2 || glow.modifiers[ 0 ].values[ 1 ] != 0 ||
			 strcmp( skin.image, "models/map_objects/imp_mine/turret_chair" ) != 0 || skin.blend != MATERIAL_ALPHA ||
			 !skin.sourceLightingDiffuse || skin.modifierCount != 0 || skin.animated || glow.animated || skin.video ||
			 glow.video || skin.environment || glow.environment || skin.sourceAlphaSpecular ||
			 glow.sourceAlphaSpecular || skin.alphaTest != MATERIAL_ALPHA_NONE ||
			 glow.alphaTest != MATERIAL_ALPHA_NONE || skin.constantAlpha || glow.constantAlpha || skin.constantRgb ||
			 glow.constantRgb || skin.alphaWave.kind != materialWave_t::NONE ||
			 glow.alphaWave.kind != materialWave_t::NONE || skin.rgbWave.kind != materialWave_t::NONE ||
			 glow.rgbWave.kind != materialWave_t::NONE ) {
			return Fail( source, diagnostic, MATERIAL_UNSUPPORTED, record->nameToken );
		}
		// Use native opaque metal and composite the scrolling overlay into masked frames.
		skin.diffuse			  = true;
		skin.blend				  = MATERIAL_OPAQUE;
		materialStage_t &emission = plan.stages[ 1 ];
		memcpy( emission.image, skin.image, strlen( skin.image ) + 1 );
		emission.blend				  = MATERIAL_ADD;
		emission.inverseAlphaEmission = true;
		emission.animated			  = true;
		emission.frameCount			  = MOUNTED_GLOW_FRAMES;
		emission.frameRate			  = glow.modifiers[ 0 ].values[ 0 ] * MOUNTED_GLOW_FRAMES;
		for ( int frame = 0; frame < MOUNTED_GLOW_FRAMES - 1; ++frame ) {
			memcpy( emission.frameImages[ frame ], skin.image, strlen( skin.image ) + 1 );
		}
		memcpy( plan.mountedGlowImage, glow.image, strlen( glow.image ) + 1 );
		++plan.approximations;
		plan.sourceShader = shader;
		plan.valid		  = true;
		return true;
	}
	const bool generator	  = record->stageCount == 4 && plan.sourceNoLightmap && plan.sourceOnlyVertexLighting &&
								source.Equal( record->nameToken, "models/map_objects/kejim/generator" );
	int	 kept			= 0;
	bool opaqueLightmap = false;
	bool additiveTail	= false;
	for ( int i = record->firstStage; i < record->firstStage + record->stageCount; ++i ) {
		materialStage_t stage;
		const bool		blendCandidate = projected && settings.brushBlendWeights && kept == 1 &&
										 i == record->firstStage + 1 && record->stageCount == 3 &&
										 plan.stages[ 0 ].diffuse && plan.stages[ 0 ].blend == MATERIAL_OPAQUE &&
										 !plan.stages[ 0 ].vertexColor && !plan.stages[ 0 ].inverseVertexColor;
		if ( !Stage( source, i, settings, stage, diagnostic, plan.approximations,
					 blendCandidate ? &plan.terrainBlend : NULL ) ) {
			plan.stages.Clear( );
			return false;
		}
		if ( additiveTail && stage.blend != MATERIAL_ADD ) {
			plan.stages.Clear( );
			return Fail( source, diagnostic, MATERIAL_UNSUPPORTED,
						 source.Directive( source.Stage( i )->firstDirective )->firstToken );
		}
		// Projected vertex-lit terrain stores the layer weight in alpha. The native
		// terrain mesh copies that weight to RGB so both layers can use Q4 lighting.
		if ( projected && settings.brushBlendWeights && kept == 1 && record->stageCount == 2 &&
			 plan.stages[ 0 ].diffuse && plan.stages[ 0 ].blend == MATERIAL_OPAQUE &&
			 plan.stages[ 0 ].sourceVertexLighting && stage.sourceVertexLighting && stage.vertexColor &&
			 stage.blend == MATERIAL_ALPHA && stage.alphaTest == MATERIAL_ALPHA_NONE && !stage.depthWrite &&
			 !stage.animated && !stage.environment ) {
			plan.terrainBlend = true;
			stage.diffuse	  = true;
		}
		// A masked depth prepass and same-image lighting pass form one perforated interaction.
		if ( kept == 1 && record->stageCount == 2 && stage.depthEqual && stage.sourceLightingDiffuse &&
			 stage.blend == MATERIAL_OPAQUE && stage.alphaTest == MATERIAL_ALPHA_NONE && !stage.modifierCount &&
			 !stage.animated && !stage.environment && plan.stages[ 0 ].depthWrite &&
			 plan.stages[ 0 ].alphaTest == MATERIAL_ALPHA_GE128 && !plan.stages[ 0 ].modifierCount &&
			 !plan.stages[ 0 ].animated && plan.stages[ 0 ].sourceFactor == FACTOR_SRC_ALPHA &&
			 plan.stages[ 0 ].destinationFactor == FACTOR_ZERO && !strcmp( plan.stages[ 0 ].image, stage.image ) ) {
			stage.diffuse	 = true;
			stage.depthEqual = false;
			stage.alphaTest	 = MATERIAL_ALPHA_GE128;
			plan.stages[ 0 ] = stage;
			continue;
		}
		// The overlay restores the original diffuse color in proportion to source alpha.
		if ( settings.actorFill && kept == 1 && stage.sourceLightingDiffuse && plan.stages[ 0 ].sourceLightingDiffuse &&
			 stage.blend == MATERIAL_ALPHA && !stage.modifierCount && !stage.animated && !stage.glow &&
			 !idStr::Icmp( stage.image, plan.stages[ 0 ].image ) ) {
			plan.stages[ 0 ].tintMask = plan.stages[ 0 ].entityTint && !stage.entityTint;
			continue;
		}
		if ( stage.sourceAlphaSpecular ) {
			const bool afterGlow = kept == 2 && ( plan.stages[ 1 ].glow || plan.reflectionDoubleModulate ) &&
								   plan.stages[ 1 ].blend == MATERIAL_ADD;
			// A generator skin can mask its additive animation back to the original
			// image before a final independent lightingSpecular detail pass.
			const bool afterMaskedGlow = kept > 2 && kept + 1 == record->stageCount && stage.detail &&
										 stage.blend == MATERIAL_ALPHA_ADD && plan.stages[ 0 ].sourceLightingDiffuse &&
										 plan.stages[ 0 ].blend == MATERIAL_OPAQUE &&
										 plan.stages[ kept - 1 ].sourceFactor == FACTOR_ONE &&
										 plan.stages[ kept - 1 ].destinationFactor == FACTOR_SRC_ALPHA &&
										 !strcmp( plan.stages[ kept - 1 ].image, plan.stages[ 0 ].image ) &&
										 AdditiveBackingLayers( plan, kept - 1 );
			// A plain MD3 skin can carry a separate lightingSpecular detail
			// pass without either compiler lighting directive. The base image
			// must be the model shader itself, not a lightmapped world layer.
			const bool modelDetail =
				kept == 1 && record->stageCount == 2 && !opaqueLightmap && stage.detail &&
				stage.blend == MATERIAL_ALPHA_ADD && !idStr::Icmpn( plan.stages[ 0 ].image, "models/", 7 ) &&
				source.Equal( record->nameToken, plan.stages[ 0 ].image ) && !plan.stages[ 0 ].animated &&
				!plan.stages[ 0 ].video && !plan.stages[ 0 ].modifierCount && !plan.stages[ 0 ].vertexColor &&
				!plan.stages[ 0 ].inverseVertexColor && !plan.stages[ 0 ].constantRgb &&
				plan.stages[ 0 ].rgbWave.kind == materialWave_t::NONE;
			const bool opaqueModelBase =
				( kept == 1 || afterGlow || afterMaskedGlow ) && plan.stages[ 0 ].diffuse &&
				( plan.stages[ 0 ].alphaTest != MATERIAL_ALPHA_NONE || plan.stages[ 0 ].sourceLightingDiffuse ||
				  ( ( modelDetail || plan.sourceNoLightmap || plan.nativeReflectionStage == 1 ) &&
					plan.stages[ 0 ].blend == MATERIAL_OPAQUE ) );
			// A filtered base over an opaque lightmap is also a native diffuse interaction.
			// Its additive detail map supplies the highlight independently of the lightmap.
			const bool reflectedDetail =
				record->stageCount == 4 && plan.nativeReflectionStage == 1 && plan.reflectionModulatesDestination;
			const bool worldDetail =
				kept == 1 && opaqueLightmap && plan.stages[ 0 ].diffuse && plan.stages[ 0 ].blend == MATERIAL_FILTER &&
				( ( record->stageCount == 3 && stage.detail ) || reflectedDetail ) && stage.blend == MATERIAL_ALPHA_ADD;
			// Raven's ground decals reuse their vertex-lit image for a lightingSpecular pass.
			// The backing still blends by texture and vertex alpha over the terrain.
			const bool decalDetail =
				kept == 1 && record->stageCount == 2 && plan.sourcePolygonOffset && plan.sourceNoLightmap &&
				plan.sourceOnlyVertexLighting && plan.translucent && plan.stages[ 0 ].blend == MATERIAL_ALPHA &&
				plan.stages[ 0 ].sourceVertexLighting && !plan.stages[ 0 ].animated && !plan.stages[ 0 ].video &&
				!strcmp( plan.stages[ 0 ].image, stage.image ) && stage.detail && stage.blend == MATERIAL_ALPHA_ADD;
			// A scrolling opaque backing can show through the second layer's
			// inverted alpha. Keep the mask and its specular UVs independent.
			const bool maskedDetail = kept == 2 && record->stageCount == 3 && plan.sourceNoLightmap &&
									  plan.stages[ 0 ].diffuse && plan.stages[ 0 ].blend == MATERIAL_OPAQUE &&
									  plan.stages[ 1 ].sourceFactor == FACTOR_ONE_MINUS_SRC_ALPHA &&
									  plan.stages[ 1 ].destinationFactor == FACTOR_SRC_ALPHA && stage.detail &&
									  stage.blend == MATERIAL_ALPHA_ADD;
			// A lit model skin may add its own RGB while its alpha gates the
			// scrolling backing. The final highlight still uses the skin's UVs.
			const bool additiveMaskedDetail =
				kept == 2 && record->stageCount == 3 && !opaqueLightmap && plan.stages[ 0 ].blend == MATERIAL_OPAQUE &&
				plan.stages[ 1 ].sourceLightingDiffuse && plan.stages[ 1 ].sourceFactor == FACTOR_ONE &&
				plan.stages[ 1 ].destinationFactor == FACTOR_SRC_ALPHA && stage.detail &&
				stage.blend == MATERIAL_ALPHA_ADD;
			const bool specularBlend = stage.blend == MATERIAL_ALPHA_ADD || stage.blend == MATERIAL_ALPHA;
			const bool nativeHighlight =
				( opaqueModelBase || worldDetail || decalDetail || maskedDetail || additiveMaskedDetail ) &&
				specularBlend && !stage.environment && !stage.video && !stage.animated && !stage.surfaceSprites &&
				!stage.glow && !stage.depthWrite && stage.alphaTest == MATERIAL_ALPHA_NONE && !plan.sourceSprite &&
				!plan.sourcePortal;
			if ( nativeHighlight ) {
				// Q4 evaluates the authored highlight texture against its native lights.
				plan.nativeSpecular = false;
			} else if ( kept != 0 || !opaqueLightmap || stage.blend != MATERIAL_FILTER ||
						stage.alphaTest != MATERIAL_ALPHA_NONE || stage.surfaceSprites || plan.sourcePortal ||
						plan.sourceSprite ) {
				return Fail( source, diagnostic, MATERIAL_UNSUPPORTED, record->nameToken );
			}
			// Native light interactions replace the Raven vertex lighting calculation.
			++plan.approximations;
		}
		if ( stage.surfaceSprites ) {
			if ( stage.video || plan.sourcePortal || plan.sourceSprite ) {
				return Fail( source, diagnostic, MATERIAL_UNSUPPORTED, record->nameToken );
			}
			++plan.excludedSurfaceSpriteStages;
			++plan.approximations;
			continue;
		}
		if ( stage.video && !VideoStageSupported( stage, record->stageCount ) ) {
			plan.stages.Clear( );
			return Fail( source, diagnostic, MATERIAL_UNSUPPORTED,
						 source.Directive( source.Stage( i )->firstDirective )->firstToken );
		}
		if ( plan.sourcePortal ) {
			if ( stage.portalFadeDistance > 0 ) {
				if ( plan.portalFadeDistance > 0 || strcmp( stage.image, "gfx/colors/black" ) != 0 ||
					 stage.sourceFactor != FACTOR_ONE || stage.destinationFactor != FACTOR_ONE_MINUS_SRC_ALPHA ||
					 stage.animated || stage.video || stage.environment || stage.modifierCount != 0 ||
					 stage.alphaTest != MATERIAL_ALPHA_NONE || stage.rgbWave.kind != materialWave_t::NONE ||
					 stage.vertexColor || stage.inverseVertexColor || stage.constantRgb ) {
					return Fail( source, diagnostic, MATERIAL_UNSUPPORTED, record->nameToken );
				}
				// Neither native subview has a distance-dependent black overlay.
				plan.portalFadeDistance = stage.portalFadeDistance;
				++plan.approximations;
			} else if ( stage.environment && stage.blend == MATERIAL_ADD && stage.frameCount == 1 && !stage.video &&
						!stage.depthWrite && stage.alphaTest == MATERIAL_ALPHA_NONE ) {
				// The native mirror already supplies a live reflection. Omit Raven's additive 2D fake reflection.
				++plan.approximations;
			} else if ( !stage.environment && !stage.video && stage.blend != MATERIAL_OPAQUE &&
						!stage.sourceLightingDiffuse && strcmp( stage.image, "$lightmap" ) != 0 ) {
				// The opaque mirror stage already fills depth under the overlays.
				stage.depthWrite	  = false;
				plan.stages[ kept++ ] = stage;
			} else {
				return Fail( source, diagnostic, MATERIAL_UNSUPPORTED, record->nameToken );
			}
			continue;
		}
		// On a flare RB_SurfaceFlare also consumes alphaGen portal as the
		// sprite radius. Only pass it through when alpha cannot affect RGB.
		if ( stage.portalFadeDistance > 0 &&
			 !( settings.surfaceFlare && record->stageCount == 1 && stage.sourceFactor == FACTOR_ONE &&
				( stage.destinationFactor == FACTOR_ONE || stage.destinationFactor == FACTOR_ONE_MINUS_SRC_COLOR ) &&
				stage.alphaTest == MATERIAL_ALPHA_NONE && !stage.depthWrite ) ) {
			return Fail( source, diagnostic, MATERIAL_UNSUPPORTED, record->nameToken );
		}
		if ( generator ) {
			const bool	lightning = kept < 3;
			const char *image	  = kept < 2	? "gfx/misc/lightning3"
									: kept == 2 ? "gfx/misc/lightningflash"
												: "models/map_objects/kejim/generator";
			if ( strcmp( stage.image, image ) != 0 || stage.environment || stage.depthWrite ||
				 stage.blend != ( kept == 1 || kept == 2 ? MATERIAL_ADD : MATERIAL_OPAQUE ) ||
				 stage.alphaTest != ( lightning ? MATERIAL_ALPHA_NONE : MATERIAL_ALPHA_GE128 ) ||
				 stage.sourceLightingDiffuse == lightning ||
				 ( lightning ? stage.frameCount != 2 || stage.oneShot ||
								   strcmp( stage.FrameImage( 1 ), "gfx/colors/black" ) != 0
							 : stage.animated ) ) {
				plan.stages.Clear( );
				return Fail( source, diagnostic, MATERIAL_UNSUPPORTED, record->nameToken );
			}
			// The shell overwrites lightning outside its mask. Keep the authored stage order
			// and use ambient shading for the shell so native diffuse cannot overwrite it out of order.
			stage.ignoreAlphaTest = lightning;
			if ( !lightning ) {
				++plan.approximations;
			}
			plan.stages[ kept++ ] = stage;
			continue;
		}
		if ( strcmp( stage.image, "$lightmap" ) == 0 ) {
			// A doubled lightmap multiplies the preceding environment color. Bind
			// native lighting first and apply the same symmetric blend to the cube.
			if ( plan.nativeReflectionStage == 0 && !plan.translucent && record->stageCount == 3 &&
				 i == record->firstStage + 1 && stage.sourceFactor == FACTOR_DST_COLOR &&
				 stage.destinationFactor == FACTOR_SRC_COLOR && !stage.modifierCount && !stage.depthWrite &&
				 stage.alphaTest == MATERIAL_ALPHA_NONE && !stage.vertexColor && !stage.inverseVertexColor &&
				 !stage.constantRgb && stage.rgbWave.kind == materialWave_t::NONE ) {
				plan.reflectionDoubleModulate = true;
			}
			opaqueLightmap = opaqueLightmap || stage.blend == MATERIAL_OPAQUE;
			++plan.excludedLightmapStages;
			if ( record->stageCount != 1 || !opaqueLightmap || stage.alphaTest != MATERIAL_ALPHA_NONE ||
				 stage.modifierCount != 0 || stage.environment || stage.animated || stage.vertexColor ||
				 stage.inverseVertexColor || stage.constantRgb || stage.constantAlpha ||
				 stage.rgbWave.kind != materialWave_t::NONE || stage.alphaWave.kind != materialWave_t::NONE ||
				 stage.sourceLightingDiffuse || stage.glow || stage.detail ) {
				continue;
			}
			// A standalone lightmap has no authored albedo. Relight a neutral white receiver.
			memcpy( stage.image, "_white", sizeof( "_white" ) );
			++plan.approximations;
		}
		if ( stage.detail ) {
			++plan.enabledDetailStages;
		}
		const bool crystalReflection =
			kept == 0 && record->stageCount == 3 && plan.twoSided && !plan.sourceSprite && stage.environment &&
			source.Equal( record->nameToken, "models/map_objects/kejim/crystals2" ) &&
			strcmp( stage.image, "gfx/effects/reflection" ) == 0 && stage.blend == MATERIAL_ADD &&
			stage.modifierCount == 1 && stage.modifiers[ 0 ].kind == materialStage_t::UV_SCALE &&
			stage.modifiers[ 0 ].values[ 0 ] == 3 && stage.modifiers[ 0 ].values[ 1 ] == 3 && !stage.animated &&
			!stage.video && !stage.detail && !stage.glow && !stage.depthWrite && !stage.vertexColor &&
			!stage.inverseVertexColor && !stage.constantRgb && !stage.constantAlpha &&
			stage.alphaTest == MATERIAL_ALPHA_NONE && stage.rgbWave.kind == materialWave_t::NONE &&
			stage.alphaWave.kind == materialWave_t::NONE;
		if ( crystalReflection ) {
			// Raven projects a 2D image from the view direction. Native Q4
			// reflection texgen expects a cube, so retain the scaled mesh UVs.
			stage.environment			   = false;
			plan.sourceCrystalReflectionUv = true;
			++plan.approximations;
		}
		const bool doubleModulate =
			stage.sourceFactor == FACTOR_DST_COLOR && stage.destinationFactor == FACTOR_SRC_COLOR;
		const bool modulateDestination =
			stage.sourceFactor == FACTOR_DST_COLOR && stage.destinationFactor == FACTOR_ONE;
		const bool screen = stage.sourceFactor == FACTOR_ONE && stage.destinationFactor == FACTOR_ONE_MINUS_SRC_COLOR;
		// A model may use texture alpha alone for the reflection before its specular pass.
		const bool reflectedModel = kept == 1 && record->stageCount == 3 && plan.stages[ 0 ].diffuse &&
									plan.stages[ 0 ].blend == MATERIAL_OPAQUE && !opaqueLightmap;
		const bool alphaWeighted  = stage.blend == MATERIAL_ALPHA_ADD && ( stage.constantAlpha || reflectedModel );
		// Glass can mix chrome over a translucent skin without writing depth.
		const bool glass = kept == 1 && record->stageCount == 2 && plan.translucent &&
						   plan.stages[ 0 ].blend == MATERIAL_ALPHA && stage.blend == MATERIAL_ALPHA &&
						   stage.constantAlpha && !opaqueLightmap;
		// Academy cockpit glass mixes chrome into the lit base. Preserve both
		// blend factors: pre-darkening the cube alone would leave the base intact.
		const bool inverseAlpha = settings.actorFill && kept == 1 && plan.stages[ 0 ].diffuse &&
								  plan.stages[ 0 ].blend == MATERIAL_OPAQUE && stage.constantAlpha &&
								  stage.sourceFactor == FACTOR_ONE_MINUS_SRC_ALPHA &&
								  stage.destinationFactor == FACTOR_SRC_ALPHA;
		const bool opaqueGlass = record->stageCount == 1 && plan.sourceForcefield && plan.sourceNoLightmap &&
								 stage.color[ 0 ] == 1 && stage.color[ 1 ] == 1 && stage.color[ 2 ] == 1;
		const bool reflectionBase =
			i == record->firstStage && ( record->stageCount > 1 || opaqueGlass ) && stage.blend == MATERIAL_OPAQUE &&
			!stage.constantAlpha &&
			( stage.modifierCount == 0 ||
			  ( stage.modifierCount == 1 && stage.modifiers[ 0 ].kind == materialStage_t::UV_SCALE &&
				stage.modifiers[ 0 ].values[ 0 ] > 0 && stage.modifiers[ 0 ].values[ 0 ] <= 1 &&
				stage.modifiers[ 0 ].values[ 1 ] > 0 && stage.modifiers[ 0 ].values[ 1 ] <= 1 ) );
		// Academy overlays a glowing environment pass on some lit models.
		// Glow tags this additive pass for Raven's separate bloom buffer.
		// Keep the full reflection in the normal pass, just like other glow stages.
		const bool modelGlow = stage.glow && stage.blend == MATERIAL_ADD && kept == 1 && record->stageCount == 2 &&
							   plan.stages[ 0 ].diffuse && plan.stages[ 0 ].sourceLightingDiffuse &&
							   plan.stages[ 0 ].blend == MATERIAL_OPAQUE && stage.modifierCount == 0;
		// A crystal shell can consist entirely of this pass. It adds light
		// over the scene without sealing the surface or writing depth.
		// Raven's glow flag selects the bloom pass. The untagged
		// nonopaque crystals use the same additive reflection in the main pass.
		const bool glassBacking = i == record->firstStage && record->stageCount == 2 && plan.sourceForcefield &&
								  plan.sourceNonOpaque && plan.sourceNoLightmap;
		const bool additiveShell =
			( record->stageCount == 1 || glassBacking ) &&
			( stage.glow || ( ( plan.sourceNonOpaque || plan.sourcePolygonOffset ) && plan.sourceNoLightmap ) ) &&
			stage.blend == MATERIAL_ADD && !stage.constantAlpha && stage.modifierCount == 0;
		const bool scaledReflection = kept == 1 && ( ( doubleModulate && plan.stages[ 0 ].diffuse ) || glass ) &&
									  stage.modifierCount == 1 &&
									  stage.modifiers[ 0 ].kind == materialStage_t::UV_SCALE &&
									  stage.modifiers[ 0 ].values[ 0 ] > 0 && stage.modifiers[ 0 ].values[ 1 ] > 0;
		if ( stage.environment && ( kept > 0 || reflectionBase || additiveShell ) && !plan.sourceSprite &&
			 !plan.nativeReflectionImage[ 0 ] && !plan.replacedEnvironmentStages &&
			 ( reflectionBase || stage.blend == MATERIAL_ADD || alphaWeighted || inverseAlpha || glass ||
			   modulateDestination || doubleModulate || screen ) &&
			 stage.image[ 0 ] != '$' && strcmp( stage.image, "_white" ) != 0 && !stage.clamp &&
			 ( !stage.constantRgb || opaqueGlass ) && !stage.sourceLightingDiffuse && !stage.sourceAlphaSpecular &&
			 !stage.animated && stage.frameCount == 1 &&
			 ( reflectionBase || scaledReflection || stage.modifierCount == 0 ||
			   ( stage.modifierCount == 1 && stage.modifiers[ 0 ].kind == materialStage_t::UV_SCROLL ) ) &&
			 !stage.video && !stage.depthWrite && stage.alphaTest == MATERIAL_ALPHA_NONE && !stage.vertexColor &&
			 !stage.inverseVertexColor && ( !stage.glow || modelGlow || additiveShell ) &&
			 stage.alphaWave.kind == materialWave_t::NONE && stage.rgbWave.kind == materialWave_t::NONE ) {
			// Preserve the environment pass at its authored position among the retained stages.
			if ( additiveShell ) {
				plan.translucent = true;
				plan.noShadows	 = true;
			}
			memcpy( plan.nativeReflectionImage, stage.image, strlen( stage.image ) + 1 );
			plan.nativeReflectionGain	= alphaWeighted && stage.constantAlpha ? stage.color[ 3 ] : 1.0f;
			plan.nativeReflectionAlpha	= alphaWeighted;
			plan.reflectionInverseAlpha = inverseAlpha ? stage.color[ 3 ] : -1.0f;
			plan.reflectionAlpha		= glass ? stage.color[ 3 ] : -1.0f;
			if ( ( reflectionBase || scaledReflection ) && stage.modifierCount == 1 ) {
				plan.reflectionScale[ 0 ] = stage.modifiers[ 0 ].values[ 0 ];
				plan.reflectionScale[ 1 ] = stage.modifiers[ 0 ].values[ 1 ];
			} else if ( stage.modifierCount == 1 ) {
				plan.reflectionScroll[ 0 ] = stage.modifiers[ 0 ].values[ 0 ];
				plan.reflectionScroll[ 1 ] = stage.modifiers[ 0 ].values[ 1 ];
			}
			plan.reflectionModulatesDestination = modulateDestination;
			plan.reflectionScreen				= screen;
			plan.reflectionDoubleModulate		= doubleModulate;
			plan.nativeReflectionStage			= kept;
			plan.nativeSpecular					= false;
			++plan.approximations;
			continue;
		}
		if ( stage.environment ) {
			if ( plan.sourceSprite || kept == 0 || stage.frameCount != 1 || plan.replacedEnvironmentStages != 0 ||
				 plan.nativeReflectionImage[ 0 ] || stage.glow || stage.vertexColor || stage.inverseVertexColor ||
				 stage.depthWrite || stage.alphaTest != MATERIAL_ALPHA_NONE ||
				 stage.rgbWave.kind != materialWave_t::NONE || stage.alphaWave.kind != materialWave_t::NONE ||
				 ( stage.blend != MATERIAL_ADD && stage.blend != MATERIAL_ALPHA_ADD ) ) {
				return Fail( source, diagnostic, MATERIAL_UNSUPPORTED,
							 source.Directive( source.Stage( i )->firstDirective )->firstToken );
			}
			for ( int channel = 0; channel < 3; ++channel ) {
				plan.specularColor[ channel ] =
					0.06f * stage.color[ channel ] * ( stage.blend == MATERIAL_ALPHA_ADD ? stage.color[ 3 ] : 1.0f );
			}
			plan.nativeSpecular = true;
			++plan.replacedEnvironmentStages;
			++plan.approximations;
			continue;
		}
		// A GL_ONE, GL_ZERO pulse fully replaces the model's lit pass at
		// every fragment. Keep its waveform ahead of the additive highlights.
		const bool replaceLitBase = kept == 1 && plan.sourceOnlyVertexLighting && plan.sourceNoLightmap &&
									!plan.sourceSprite && stage.blend == MATERIAL_OPAQUE &&
									stage.rgbWave.kind != materialWave_t::NONE && !stage.depthWrite &&
									stage.alphaTest == MATERIAL_ALPHA_NONE && plan.stages[ 0 ].sourceLightingDiffuse &&
									plan.stages[ 0 ].blend == MATERIAL_OPAQUE && !plan.stages[ 0 ].glow &&
									plan.stages[ 0 ].alphaTest == MATERIAL_ALPHA_NONE;
		if ( replaceLitBase ) {
			kept				= 0;
			plan.nativeSpecular = false;
		}
		// An unmasked replace animation overwrites the preceding lightmap-filtered base.
		if ( kept == 1 && opaqueLightmap && !plan.sourceSprite && stage.animated && stage.blend == MATERIAL_OPAQUE &&
			 stage.alphaTest == MATERIAL_ALPHA_NONE && plan.stages[ 0 ].blend == MATERIAL_FILTER &&
			 plan.stages[ 0 ].alphaTest == MATERIAL_ALPHA_NONE && !plan.stages[ 0 ].detail && !plan.stages[ 0 ].glow ) {
			kept = 0;
			++plan.approximations;
		}
		if ( kept == 1 && record->stageCount == 2 && !plan.sourceSprite && stage.blend == MATERIAL_OPAQUE &&
			 stage.alphaTest == MATERIAL_ALPHA_NONE && plan.stages[ 0 ].blend == MATERIAL_ADD &&
			 plan.stages[ 0 ].alphaTest == MATERIAL_ALPHA_NONE && !plan.stages[ 0 ].depthWrite &&
			 !plan.stages[ 0 ].glow ) {
			// GL_ONE, GL_ZERO replaces the preceding additive color at every covered fragment.
			kept = 0;
		}
		// Axial sprites can have a depth-writing cutout lit by a second lightmap pass.
		// Keep the diffuse mask for Q4 interactions on those surfaces.
		if ( kept == 0 && plan.sourceSprite && !( plan.sourceTube && stage.blend == MATERIAL_OPAQUE ) ) {
			// The retail mine lamp uses a JPEG with implicit opaque alpha. Its Raven GE128
			// test is a no-op, but native alpha testing makes the sprite a depth-writing quad.
			if ( stage.alphaTest == MATERIAL_ALPHA_GE128 && stage.sourceFactor == FACTOR_ONE &&
				 stage.destinationFactor == FACTOR_ONE_MINUS_SRC_COLOR &&
				 source.Equal( record->nameToken, "textures/imp_mine/light" ) &&
				 strcmp( stage.image, "textures/imp_mine/light" ) == 0 ) {
				stage.alphaTest = MATERIAL_ALPHA_NONE;
			}
			plan.translucent = stage.blend != MATERIAL_OPAQUE;
			plan.noShadows	 = true;
		} else if ( kept == 0 && plan.nativeReflectionStage == 0 ) {
			// Keep the cover after the reflection. The lightmapped variant
			// filters the reflected lighting through the siding image.
			if ( plan.reflectionDoubleModulate
					 ? stage.blend != MATERIAL_FILTER
					 : stage.blend != MATERIAL_ALPHA && ( stage.sourceFactor != FACTOR_ONE_MINUS_SRC_ALPHA ||
														  stage.destinationFactor != FACTOR_SRC_ALPHA ) ) {
				return Fail( source, diagnostic, MATERIAL_UNSUPPORTED, record->nameToken );
			}
			stage.diffuse	 = false;
		} else if ( kept == 0 ) {
			// A depth-writing inverse-alpha grate leaves the destination visible at high alpha.
			if ( record->stageCount == 1 && stage.depthWrite && plan.sourceNoLightmap && stage.vertexColor &&
				 stage.sourceFactor == FACTOR_ONE && stage.destinationFactor == FACTOR_SRC_ALPHA &&
				 stage.alphaTest == MATERIAL_ALPHA_NONE && !stage.animated && !stage.video ) {
				stage.alphaTest = MATERIAL_ALPHA_LT128;
				++plan.approximations;
			}
			// The E-Web's two-sided grating uses the same lit alpha mask as a hair
			// card, followed by a lightingSpecular detail image. Keep the mask on
			// the diffuse interaction so both passes see the same coverage.
			bool maskedHighlight = false;
			if ( plan.twoSided && plan.sourceNoLightmap && record->stageCount == 2 && i == record->firstStage &&
				 stage.sourceLightingDiffuse && stage.blend == MATERIAL_ALPHA && !stage.depthWrite && !stage.animated &&
				 !stage.environment && !stage.video && !stage.modifierCount ) {
				materialStage_t highlight;
				int				estimates = 0;
				if ( !Stage( source, i + 1, settings, highlight, diagnostic, estimates ) ) {
					return false;
				}
				maskedHighlight =
					highlight.detail && highlight.sourceAlphaSpecular && highlight.blend == MATERIAL_ALPHA_ADD;
			}
			const bool actorCutout = maskedHighlight || ( !stage.depthWrite && settings.actorFill &&
														  stage.sourceLightingDiffuse && record->stageCount == 1 );
			if ( ( stage.depthWrite || actorCutout ) && stage.blend == MATERIAL_ALPHA &&
				 stage.alphaTest == MATERIAL_ALPHA_NONE && ( stage.vertexColor || stage.sourceLightingDiffuse ) &&
				 ( plan.twoSided || ( stage.sourceLightingDiffuse && stage.depthWrite ) ) ) {
				plan.actorCutout		= actorCutout;
				stage.alphaTest			= MATERIAL_ALPHA_GE128;
				stage.blend				= MATERIAL_OPAQUE;
				stage.sourceFactor		= FACTOR_ONE;
				stage.destinationFactor = FACTOR_ZERO;
				++plan.approximations;
			}
			const bool opaqueBase = stage.blend == MATERIAL_OPAQUE ||
									( stage.blend == MATERIAL_FILTER && opaqueLightmap ) ||
									stage.alphaTest != MATERIAL_ALPHA_NONE;
			// A translucent Q4 diffuse interaction already adds light with ONE, ONE
			// and leaves depth unchanged. Keep later glow layers independent and
			// avoid adding a specular highlight to this lightingDiffuse pass.
			const bool additiveDiffuse =
				settings.modelAssets && plan.sourceNoLightmap && plan.sourceOnlyVertexLighting &&
				stage.sourceLightingDiffuse && stage.blend == MATERIAL_ADD && !stage.glow && !stage.depthWrite &&
				stage.alphaTest == MATERIAL_ALPHA_NONE && !stage.video && !stage.animated && !stage.environment;
			stage.diffuse		 = ( opaqueBase && !replaceLitBase ) || additiveDiffuse;
			plan.nativeSpecular	 = plan.nativeSpecular || ( stage.diffuse && !additiveDiffuse );
			plan.translucent	 = !opaqueBase;
			plan.noShadows	 = plan.translucent;
		}
		// Raven uses vertex lighting on the premultiplied crystal enclosure.
		// Keep its base and alpha as an ambient stage because the SDK's
		// native diffuse interaction would discard the authored blend.
		const bool additiveGlow = stage.glow && stage.blend == MATERIAL_ADD && plan.sourceNoLightmap;
		const bool modelMask = kept == 1 && record->stageCount == 3 && !opaqueLightmap &&
							   plan.stages[ 0 ].blend == MATERIAL_OPAQUE && !plan.stages[ 0 ].sourceLightingDiffuse &&
							   source.Equal( record->nameToken, stage.image );
		const bool invertedMask = kept == 1 && stage.sourceLightingDiffuse && stage.sourceFactor == FACTOR_ONE &&
								  stage.destinationFactor == FACTOR_SRC_ALPHA && ( plan.sourceNoLightmap || modelMask );
		// Single-pass actor shaders can request lightingDiffuse directly without
		// the compiler-only vertex-lighting directive (for example Rodian fins).
		const bool singleLitSkin = record->stageCount == 1 && stage.sourceLightingDiffuse && !stage.environment &&
								   !stage.video && !stage.animated;
		const bool actorAlpha	 = singleLitSkin && !stage.depthWrite;
		// Academy uses the same premultiplied catwalk on BSP faces and static
		// models. On the model lightingDiffuse replaces vertex RGB, but depth
		// writing and the original source alpha still apply.
		const bool depthWritingSkin =
			singleLitSkin && plan.twoSided && stage.depthWrite && stage.alphaTest == MATERIAL_ALPHA_NONE;
		const bool ambientVertexLitBase = kept == 0 && plan.sourceNoLightmap &&
										  ( plan.sourceOnlyVertexLighting || actorAlpha || depthWritingSkin ) &&
										  !plan.sourceSprite && stage.sourceFactor == FACTOR_ONE &&
										  stage.destinationFactor == FACTOR_ONE_MINUS_SRC_ALPHA;
		const bool bactaShell =
			kept == 1 && record->stageCount == 2 && plan.sourceNoLightmap && plan.sourceOnlyVertexLighting &&
			plan.sourceSeeThroughSort && source.Equal( record->nameToken, "models/items/bacta" ) &&
			plan.stages[ 0 ].blend == MATERIAL_ADD && strcmp( plan.stages[ 0 ].image, "textures/kejim/coolant" ) == 0 &&
			stage.blend == MATERIAL_ALPHA && strcmp( stage.image, "models/items/bacta" ) == 0;
		const bool scrollingBase	 = kept == 1 && plan.stages[ 0 ].modifierCount == 1 &&
									   plan.stages[ 0 ].modifiers[ 0 ].kind == materialStage_t::UV_SCROLL &&
									   source.Equal( record->nameToken, stage.image );
		const bool premultipliedSkin = stage.sourceFactor == FACTOR_ONE &&
									   stage.destinationFactor == FACTOR_ONE_MINUS_SRC_ALPHA &&
									   source.Equal( record->nameToken, stage.image );
		// Raven's ParseStage restores depth writes on ONE, ZERO. The opaque
		// backing already wrote depth, so the skin can blend without writing
		// depth again before the additive lights on a model.
		const bool modelOverlay = stage.blend == MATERIAL_ALPHA && source.Equal( record->nameToken, stage.image );
		const bool depthWritingOverlay = modelOverlay && stage.depthWrite;
		const bool finalStage		   = i == record->firstStage + record->stageCount - 1;
		const bool vertexLitAlphaOverlay =
			kept > 0 && ( finalStage || depthWritingOverlay || ( settings.modelAssets && modelOverlay ) ) &&
			plan.sourceNoLightmap && ( plan.sourceOnlyVertexLighting || scrollingBase ) && !plan.sourceSprite &&
			stage.sourceLightingDiffuse && ( stage.blend == MATERIAL_ALPHA || premultipliedSkin ) &&
			plan.stages[ 0 ].blend == MATERIAL_OPAQUE && !plan.stages[ 0 ].sourceLightingDiffuse &&
			OpaqueModelBacking( plan.stages[ 0 ], settings.modelAssets ) && !plan.stages[ 0 ].depthWrite &&
			AdditiveBackingLayers( plan, kept );
		if ( vertexLitAlphaOverlay && !finalStage && !depthWritingOverlay ) {
			additiveTail = true;
		}
		const bool vertexLitCutoutOverlay =
			kept > 0 && i == record->firstStage + record->stageCount - 1 && plan.sourceNoLightmap &&
			plan.sourceOnlyVertexLighting && !plan.sourceSprite && stage.sourceLightingDiffuse &&
			stage.blend == MATERIAL_OPAQUE && stage.alphaTest == MATERIAL_ALPHA_GE128 &&
			plan.stages[ 0 ].blend == MATERIAL_OPAQUE && !plan.stages[ 0 ].sourceLightingDiffuse &&
			plan.stages[ 0 ].alphaTest == MATERIAL_ALPHA_NONE;
		// Academy's animated model frames use the reverse alpha factors over
		// two scrolling layers. Leave both layers independent of scene lights.
		const bool inverseFrame =
			kept == 2 && record->stageCount == 3 && plan.sourceNoLightmap && stage.sourceLightingDiffuse &&
			plan.stages[ 0 ].blend == MATERIAL_OPAQUE && !plan.stages[ 0 ].sourceLightingDiffuse &&
			plan.stages[ 1 ].sourceFactor == FACTOR_ONE_MINUS_SRC_ALPHA &&
			plan.stages[ 1 ].destinationFactor == FACTOR_ONE_MINUS_SRC_ALPHA &&
			stage.sourceFactor == FACTOR_ONE_MINUS_SRC_ALPHA && stage.destinationFactor == FACTOR_SRC_ALPHA;
		if ( vertexLitAlphaOverlay || vertexLitCutoutOverlay || inverseFrame || ( invertedMask && modelMask ) ) {
			// Keep the unlit backing image and the mask in separate ordered passes.
			plan.stages[ 0 ].diffuse = false;
			plan.nativeSpecular		 = false;
		}
		// The last X-wing canopy pass restores the glass color by texture
		// alpha over the reflection and lightingSpecular highlight.
		const bool canopy = kept == 2 && record->stageCount == 4 && plan.reflectionInverseAlpha >= 0.0f &&
							plan.stages[ 1 ].sourceAlphaSpecular && stage.sourceLightingDiffuse && !stage.environment &&
							!stage.depthWrite && !stage.video && !stage.animated;
		// Static glass and the liquid inside share the visor's straight-alpha
		// blend. Preserve texture or constant alpha without an actor cutout.
		const bool modelGlass	 = actorAlpha && ( plan.twoSided || stage.constantAlpha ) && plan.sourceNoLightmap &&
								   !idStr::Icmpn( stage.image, "models/", 7 ) &&
								   source.Equal( record->nameToken, stage.image );
		const bool glassSkin	 = kept == 0 && record->stageCount == 2 && plan.twoSided && plan.sourceNoLightmap &&
								   stage.sourceLightingDiffuse && !idStr::Icmpn( stage.image, "models/", 7 ) &&
								   !stage.depthWrite && !stage.animated && !stage.video;
		const bool reflectedSkin = kept == 0 && record->stageCount == 2 && plan.nativeReflectionStage == 0 &&
								   plan.sourceNoLightmap && !plan.translucent && stage.sourceLightingDiffuse &&
								   source.Equal( record->nameToken, stage.image );
		const bool straightAlpha =
			( ( settings.actorFill && ( actorAlpha || canopy ) ) || modelGlass || glassSkin || reflectedSkin ) &&
			stage.blend == MATERIAL_ALPHA && !plan.sourceSprite;
		// Single-pass pilot visors modulate the framebuffer with both authored color factors.
		const bool actorFilter = settings.actorFill && actorAlpha && stage.sourceFactor == FACTOR_DST_COLOR &&
								 stage.destinationFactor == FACTOR_SRC_COLOR;
		// Animated equipment screens multiply the background by their first layer,
		// then draw the model frame over it using straight or premultiplied alpha.
		const bool screenFrame =
			kept > 0 && i == record->firstStage + record->stageCount - 1 && plan.sourceNoLightmap &&
			stage.sourceLightingDiffuse && !stage.depthWrite && !stage.animated && !stage.video &&
			plan.stages[ 0 ].sourceFactor == FACTOR_ONE && plan.stages[ 0 ].destinationFactor == FACTOR_SRC_COLOR &&
			( AdditiveBackingLayers( plan, kept ) || ( kept == 2 && plan.stages[ 1 ].sourceFactor == FACTOR_DST_COLOR &&
													   plan.stages[ 1 ].destinationFactor == FACTOR_ONE ) ) &&
			( stage.blend == MATERIAL_ALPHA ||
			  ( stage.sourceFactor == FACTOR_ONE && stage.destinationFactor == FACTOR_ONE_MINUS_SRC_ALPHA ) );
		// The tiled base receives native lighting. The second stage multiplies
		// it by the model skin at its own UV scale instead of adding a second light.
		const bool detailFilter = kept == 1 && record->stageCount == 2 && plan.sourceNoLightmap &&
								  plan.stages[ 0 ].diffuse && plan.stages[ 0 ].sourceLightingDiffuse && stage.detail &&
								  stage.sourceLightingDiffuse && stage.blend == MATERIAL_FILTER && !stage.animated &&
								  !stage.video && !stage.depthWrite;
		if ( actorFilter || straightAlpha || inverseFrame || screenFrame || detailFilter ||
			 ( invertedMask && modelMask ) ||
			 ( singleLitSkin && ambientVertexLitBase && !plan.sourceOnlyVertexLighting ) || vertexLitAlphaOverlay ||
			 vertexLitCutoutOverlay || ( bactaShell && stage.sourceLightingDiffuse ) ) {
			// A native diffuse interaction would discard the authored alpha blend.
			++plan.approximations;
		}
		// Raven's depth-writing displays and premultiplied floor panels retain
		// their blend factors. Q4 establishes depth once for the whole material.
		const bool blendedDepth =
			stage.depthWrite && !stage.diffuse && plan.sourceNoLightmap && !stage.animated && !stage.video &&
			stage.alphaTest == MATERIAL_ALPHA_NONE &&
			( kept == 0
				  ? ( stage.blend == MATERIAL_ALPHA || stage.blend == MATERIAL_FILTER ||
					  ( stage.sourceFactor == FACTOR_ONE && ( stage.destinationFactor == FACTOR_ONE_MINUS_SRC_ALPHA ||
															  stage.destinationFactor == FACTOR_SRC_COLOR ) ) )
				  : ( ( plan.stages[ 0 ].depthWrite && stage.blend == MATERIAL_ADD ) ||
					  ( vertexLitAlphaOverlay && depthWritingOverlay ) ) );
		if ( blendedDepth && kept == 0 ) {
			plan.translucent = false;
		}
		if ( ( kept != 0 && stage.blend == MATERIAL_OPAQUE && !vertexLitCutoutOverlay ) ||
			 ( stage.depthWrite && !stage.diffuse && !blendedDepth ) ||
			 ( stage.sourceLightingDiffuse && !stage.diffuse && !ambientVertexLitBase && !straightAlpha &&
			   !actorFilter && !additiveGlow && !invertedMask && !bactaShell && !vertexLitAlphaOverlay &&
			   !vertexLitCutoutOverlay && !inverseFrame && !screenFrame && !detailFilter ) ) {
			plan.stages.Clear( );
			return Fail( source, diagnostic, MATERIAL_UNSUPPORTED,
						 source.Directive( source.Stage( i )->firstDirective )->firstToken );
		}
		plan.stages[ kept++ ] = stage;
	}
	if ( plan.sourceCrystalReflectionUv &&
		 ( kept != 3 || strcmp( plan.stages[ 1 ].image, "models/map_objects/kejim/crystals2" ) != 0 ||
		   plan.stages[ 1 ].sourceFactor != FACTOR_DST_COLOR ||
		   plan.stages[ 1 ].destinationFactor != FACTOR_SRC_COLOR ||
		   strcmp( plan.stages[ 2 ].image, "models/map_objects/kejim/crystals" ) != 0 ||
		   plan.stages[ 2 ].blend != MATERIAL_ALPHA ) ) {
		plan.stages.Clear( );
		return Fail( source, diagnostic, MATERIAL_UNSUPPORTED, record->nameToken );
	}
	if ( plan.terrainBlend ) {
		if ( kept != 2 || plan.excludedLightmapStages != record->stageCount - 2 ) {
			return Fail( source, diagnostic, MATERIAL_UNSUPPORTED, record->nameToken );
		}
		plan.stages[ 0 ].vertexColor		= false;
		plan.stages[ 0 ].inverseVertexColor = true;
	}
	plan.stages.SetNum( kept, false );
	if ( kept == 1 && plan.excludedLightmapStages == 1 && plan.stages[ 0 ].diffuse &&
		 plan.stages[ 0 ].alphaTest != MATERIAL_ALPHA_NONE && plan.stages[ 0 ].destinationFactor == FACTOR_SRC_ALPHA &&
		 ( plan.stages[ 0 ].sourceFactor == FACTOR_ONE ||
		   plan.stages[ 0 ].sourceFactor == FACTOR_ONE_MINUS_DST_COLOR ) ) {
		if ( settings.maximumStages < 2 ) {
			return Fail( source, diagnostic, MATERIAL_WORK_LIMIT, record->nameToken );
		}
		// Use equivalent positive alpha coverage for the thin bars under MSAA.
		// A masked ambient pass supplies the texture where direct light misses the grate.
		materialStage_t overlay = plan.stages[ 0 ];
		overlay.diffuse			= false;
		overlay.blend			= MATERIAL_ADD;
		overlay.constantRgb		= true;
		for ( int channel = 0; channel < 3; ++channel ) {
			overlay.color[ channel ] = 0.65f;
		}
		plan.stages.Append( overlay );
		plan.noPicMip		= true;
		plan.nativeSpecular = false;
		++kept;
		++plan.approximations;
	}
	if ( UsesDetentionPanelMask( source, shader ) && kept == 2 && plan.stages[ 1 ].sourceFactor == FACTOR_ONE &&
		 plan.stages[ 1 ].destinationFactor == FACTOR_SRC_ALPHA ) {
		// Raven multiplied the moving background by the stationary panel alpha.
		// Approximate its motion with a pulse on the same colored lamp pixels.
		materialStage_t &lamps			   = plan.stages[ 1 ];
		plan.stages[ 0 ]				   = lamps;
		plan.stages[ 0 ].blend			   = MATERIAL_OPAQUE;
		plan.stages[ 0 ].sourceFactor	   = FACTOR_ONE;
		plan.stages[ 0 ].destinationFactor = FACTOR_ZERO;
		plan.stages[ 0 ].diffuse		   = true;
		lamps.blend						   = MATERIAL_ALPHA_ADD;
		lamps.sourceFactor				   = FACTOR_SRC_ALPHA;
		lamps.destinationFactor			   = FACTOR_ONE;
		lamps.rgbWave.kind				   = materialWave_t::SIN;
		lamps.rgbWave.values[ 0 ]		   = 0.45f;
		lamps.rgbWave.values[ 1 ]		   = 0.25f;
		lamps.rgbWave.values[ 3 ]		   = 0.6f;
		plan.nativeSpecular				   = false;
	}
	if ( kept > 0 && plan.excludedLightmapStages == 0 && !plan.sourceOnlyVertexLighting &&
		 plan.replacedEnvironmentStages == 0 ) {
		materialStage_t &base = plan.stages[ 0 ];
		// Raven's unlit image and waveform bases supply the framebuffer color used by later passes.
		if ( base.diffuse && base.blend == MATERIAL_OPAQUE && base.alphaTest == MATERIAL_ALPHA_NONE &&
			 !base.depthWrite && !base.vertexColor && !base.inverseVertexColor && !base.sourceLightingDiffuse &&
			 ( plan.sourceNoLightmap || base.rgbWave.kind != materialWave_t::NONE ) ) {
			base.diffuse		= false;
			plan.nativeSpecular = false;
		}
	}
	// Editable brush faces have no BSP lighting samples. Let native lights
	// illuminate the base texture once. Keep exact colors and terrain masks.
	// Projected single-layer terrain can omit q3map_nolightmap. Its vertex RGB
	// is baked illumination too. Only the two-layer material consumes the mask.
	if ( settings.brushBlendWeights && ( plan.sourceNoLightmap || ( projected && kept == 1 ) ) && !plan.terrainBlend &&
		 kept > 0 ) {
		materialStage_t &base = plan.stages[ 0 ];
		if ( base.diffuse && base.blend == MATERIAL_OPAQUE && base.sourceVertexLighting &&
			 base.alphaTest == MATERIAL_ALPHA_NONE && !base.depthWrite ) {
			base.vertexColor = false;
		}
		// Translucent backdrops use an ambient pass. Their image supplies the
		// leaf coverage when the BSP proves that vertex alpha is fully opaque.
		const bool singleBase = kept == 1 || ( kept == 2 && plan.stages[ 1 ].sourceAlphaSpecular );
		if ( singleBase && plan.sourceOnlyVertexLighting && settings.vertexAlphaIsOpaque && settings.brushVertexLight &&
			 base.sourceVertexLighting && base.blend == MATERIAL_ALPHA && !base.depthWrite &&
			 base.alphaTest == MATERIAL_ALPHA_NONE && !base.constantRgb ) {
			base.vertexColor = false;
			base.constantRgb = true;
			for ( int channel = 0; channel < 3; ++channel ) {
				base.color[ channel ] = settings.brushVertexLight[ channel ];
			}
			++plan.approximations;
		}
	}
	if ( MaterialImageCount( plan ) < 0 ) {
		plan.stages.Clear( );
		return Fail( source, diagnostic, MATERIAL_WORK_LIMIT, record->nameToken );
	}
	if ( plan.sourceForceSight ) {
		// Both Academy renderers cull the whole surface without Sight. Only
		// accept ambient stages whose entire draw can be gated by the view.
		if ( !plan.translucent || !kept || plan.nativeReflectionImage[ 0 ] || plan.nativeSpecular ) {
			return Fail( source, diagnostic, MATERIAL_UNSUPPORTED, record->nameToken );
		}
		for ( int i = 0; i < kept; ++i ) {
			if ( plan.stages[ i ].diffuse || plan.stages[ i ].frameCount != 1 ||
				 plan.stages[ i ].inverseAlphaEmission ) {
				return Fail( source, diagnostic, MATERIAL_UNSUPPORTED, record->nameToken );
			}
		}
	}
	if ( plan.sourcePortal ) {
		plan.noShadows = true;
	} else if ( kept == 0 && plan.nativeReflectionStage != 0 ) {
		return Fail( source, diagnostic, MATERIAL_UNSUPPORTED, record->nameToken );
	}
	plan.sourceShader = shader;
	plan.valid		  = true;
	return true;
}

bool PlanImplicitMaterial( const char *image, const materialSettings_t &settings, materialPlan_t &plan,
						   materialDiagnostic_t &diagnostic ) {
	plan.Clear( );
	diagnostic = materialDiagnostic_t( );
	shaderView_t context;
	char		 normalized[ 512 ];
	if ( !archiveView_t::Normalize( image, normalized ) || normalized[ 0 ] == '$' ||
		 strcmp( normalized, "_white" ) == 0 ) {
		return Fail( context, diagnostic, MATERIAL_BAD_SOURCE, -1 );
	}
	if ( settings.maximumStages < 1 ) {
		return Fail( context, diagnostic, MATERIAL_WORK_LIMIT, -1 );
	}
	diagnostic.requiredBytes =
		sizeof( shaderView_t ) + sizeof( materialPlan_t ) + sizeof( materialStage_t ) * 16 + 8192;
	if ( diagnostic.requiredBytes > settings.limits.memoryLimit ) {
		return Fail( context, diagnostic, MATERIAL_MEMORY_LIMIT, -1 );
	}
	if ( !Poll( context, settings, diagnostic, -1 ) ) {
		return false;
	}
	plan.stages.SetNum( 1 );
	materialStage_t &stage = plan.stages[ 0 ];
	stage				   = materialStage_t( );
	memcpy( stage.image, normalized, strlen( normalized ) + 1 );
	stage.diffuse		= true;
	plan.nativeSpecular = true;
	plan.implicitImage	= true;
	plan.approximations = 1;
	plan.valid			= true;
	return true;
}

static void WriteNativeSpecular( materialWriter_t &out, const materialPlan_t &plan, const char *mask ) {
	out.Text( "{\nblend specularmap\n" );
	out.Text( mask );
	out.Text( "map _white\n" );
	const char *components[ 3 ] = { "red ", "green ", "blue " };
	for ( int channel = 0; channel < 3; ++channel ) {
		out.Text( components[ channel ] );
		out.Scalar( plan.specularColor[ channel ] );
		out.Text( "\n" );
	}
	out.Text( "}\n" );
}

static bool WriteMaterialDeclaration( const shaderView_t &source, const materialPlan_t &plan, const char *nativeName,
									  const char *const *resolvedImages, int resolvedCount, idFile &file,
									  const materialSettings_t &settings, materialDiagnostic_t &diagnostic ) {
	diagnostic = materialDiagnostic_t( );
	char	   checked[ 512 ];
	const int  cubeImages = plan.HasSkyCube( ) ? 6 : 0;
	const int  imageCount = cubeImages + MaterialImageCount( plan );
	const bool reflection = plan.nativeReflectionImage[ 0 ] != '\0';
	if ( ( plan.sourceSprite && ( plan.sourceSky || plan.sourceWaveDeform || plan.implicitImage ) ) || imageCount < 0 ||
		 resolvedCount < imageCount + int( reflection ) || !plan.valid ||
		 ( plan.sourceSky
			   ? plan.stages.Num( ) > 1 || settings.maximumStages < 1 + plan.stages.Num( ) ||
					 ( plan.stages.Num( ) && ( !cubeImages || imageCount != 7 || plan.sourceCloudHeight <= 0 ) )
			   : !plan.sourcePortal && plan.stages.Num( ) < 1 && !reflection ) ||
		 ( plan.sourcePortal && ( !settings.boundWorldMirror || plan.sourceSky || plan.implicitImage ) ) ||
		 plan.stages.Num( ) > settings.maximumStages || NativeSurfaceName( plan.surface.type ) == NULL ||
		 plan.surface.flags >= SURFACE_FLAG_COUNT || ( ( imageCount != 0 || reflection ) && resolvedImages == NULL ) ||
		 ( !plan.implicitImage && source.Shader( plan.sourceShader ) == NULL ) ||
		 ( plan.implicitImage && ( plan.sourceShader != -1 || plan.stages.Num( ) != 1 ) ) ||
		 !archiveView_t::Normalize( nativeName, checked ) ) {
		return Fail( source, diagnostic, MATERIAL_BAD_SOURCE, -1 );
	}
	if ( reflection && ( plan.sourceSky || plan.nativeReflectionStage < 0 ||
						 plan.nativeReflectionStage > plan.stages.Num( ) || resolvedImages[ imageCount ] == NULL ||
						 !archiveView_t::Normalize( resolvedImages[ imageCount ], checked ) ) ) {
		return Fail( source, diagnostic, MATERIAL_BAD_SOURCE, -1 );
	}
	char cubeRoot[ 512 ] = { 0 };
	if ( plan.HasSkyCube( ) ) {
		if ( plan.implicitImage || plan.nativeSpecular || plan.translucent ||
			 !archiveView_t::Normalize( plan.skyBox, checked ) || resolvedImages[ 0 ] == NULL ) {
			return Fail( source, diagnostic, MATERIAL_BAD_SOURCE, -1 );
		}
		const size_t firstLength  = strlen( resolvedImages[ 0 ] );
		const size_t suffixLength = strlen( "_forward.tga" );
		if ( firstLength <= suffixLength || firstLength >= sizeof( cubeRoot ) ||
			 strcmp( resolvedImages[ 0 ] + firstLength - suffixLength, "_forward.tga" ) != 0 ) {
			return Fail( source, diagnostic, MATERIAL_BAD_SOURCE, -1 );
		}
		memcpy( cubeRoot, resolvedImages[ 0 ], firstLength - suffixLength );
		for ( int face = 0; face < 6; ++face ) {
			char	  expected[ 512 ];
			const int length =
				idStr::snPrintf( expected, sizeof( expected ), "%s_%s.tga", cubeRoot, NativeSkyFaceName( face ) );
			if ( length < 0 || length >= int( sizeof( expected ) ) || resolvedImages[ face ] == NULL ||
				 strcmp( expected, resolvedImages[ face ] ) != 0 || !archiveView_t::Normalize( expected, checked ) ) {
				return Fail( source, diagnostic, MATERIAL_BAD_SOURCE, -1 );
			}
		}
	}
	int			imageOffset			 = cubeImages;
	int entityModeStageCount = 0;
	const char *editorImage			 = plan.HasSkyCube( ) ? resolvedImages[ 0 ] : NULL;
	bool		plainDiffuse		 = false;
	for ( int i = 0; i < plan.stages.Num( ); ++i ) {
		const materialStage_t &stage = plan.stages[ i ];
		// NetRadiant can infer a plain diffuse image, but not a Q4 image program,
		// additive pass, video or cubemap. Prefer the base image over any glow.
		if ( stage.diffuse ) {
			plainDiffuse = stage.alphaTest != MATERIAL_ALPHA_LT128;
		}
		if ( !bspView_t::FloatIsFinite( stage.frameRate ) || stage.frameRate < 0 || stage.frameRate > 1000000 ||
			 ( !stage.animated && ( stage.frameCount != 1 || stage.frameRate != 0 || stage.oneShot ) ) ||
			 ( stage.video && !VideoStageSupported( stage, plan.stages.Num( ) ) ) ) {
			return Fail( source, diagnostic, MATERIAL_BAD_SOURCE, -1 );
		}
		if ( settings.entityModeFrames && stage.frameCount > 1 ) {
			if ( stage.frameCount != 2 || stage.oneShot || stage.blend != MATERIAL_ADD ) {
				return Fail( source, diagnostic, MATERIAL_BAD_SOURCE, -1 );
			}
			++entityModeStageCount;
		}
		if ( stage.modifierCount < 0 || stage.modifierCount > 4 ) {
			return Fail( source, diagnostic, MATERIAL_BAD_SOURCE, -1 );
		}
		for ( int modifier = 0; modifier < stage.modifierCount; ++modifier ) {
			if ( stage.modifiers[ modifier ].kind < materialStage_t::UV_SCROLL ||
				 stage.modifiers[ modifier ].kind > materialStage_t::UV_STRETCH ) {
				return Fail( source, diagnostic, MATERIAL_BAD_SOURCE, -1 );
			}
			const materialWave_t::kind_t wave = stage.modifiers[ modifier ].wave;
			if ( wave < materialWave_t::NONE || wave > materialWave_t::RANDOM_STEP ||
				 ( stage.modifiers[ modifier ].kind == materialStage_t::UV_STRETCH ? wave == materialWave_t::NONE
																				   : wave != materialWave_t::NONE ) ) {
				return Fail( source, diagnostic, MATERIAL_BAD_SOURCE, -1 );
			}
			for ( int component = 0; component < 4; ++component ) {
				const float value = stage.modifiers[ modifier ].values[ component ];
				if ( !bspView_t::FloatIsFinite( value ) || value < -1000000 || value > 1000000 ) {
					return Fail( source, diagnostic, MATERIAL_BAD_SOURCE, -1 );
				}
			}
		}
		if ( stage.environment ||
			 ( stage.blend == MATERIAL_CUSTOM &&
			   ( FactorName( stage.sourceFactor ) == NULL || FactorName( stage.destinationFactor ) == NULL ||
				 stage.destinationFactor == FACTOR_DST_COLOR || stage.destinationFactor == FACTOR_ONE_MINUS_DST_COLOR ||
				 stage.destinationFactor == FACTOR_SRC_ALPHA_SATURATE ) ) ) {
			return Fail( source, diagnostic, MATERIAL_BAD_SOURCE, -1 );
		}
		for ( int channel = 0; channel < 2; ++channel ) {
			const materialWave_t &wave = channel == 0 ? stage.rgbWave : stage.alphaWave;
			if ( wave.kind < materialWave_t::NONE || wave.kind > materialWave_t::RANDOM_STEP ||
				 ( wave.kind != materialWave_t::NONE && ( channel == 0 ? stage.constantRgb : stage.constantAlpha ) ) ) {
				return Fail( source, diagnostic, MATERIAL_BAD_SOURCE, -1 );
			}
			for ( int value = 0; value < 4; ++value ) {
				if ( !bspView_t::FloatIsFinite( wave.values[ value ] ) || wave.values[ value ] < -1000000 ||
					 wave.values[ value ] > 1000000 ) {
					return Fail( source, diagnostic, MATERIAL_BAD_SOURCE, -1 );
				}
			}
		}
		for ( int channel = 0; channel < 4; ++channel ) {
			if ( !bspView_t::FloatIsFinite( stage.color[ channel ] ) || stage.color[ channel ] < 0 ||
				 stage.color[ channel ] > 1 ) {
				return Fail( source, diagnostic, MATERIAL_BAD_SOURCE, -1 );
			}
		}
		for ( int frame = 0; frame < stage.frameCount; ++frame ) {
			const char *image = resolvedImages[ imageOffset++ ];
			if ( image == NULL ||
				 ( stage.video ? !VideoPath( image, checked, false )
							   : strcmp( image, "_white" ) != 0 && !archiveView_t::Normalize( image, checked ) ) ) {
				return Fail( source, diagnostic, MATERIAL_BAD_SOURCE, -1 );
			}
			if ( frame == 0 && !stage.video && strcmp( image, "_white" ) != 0 &&
				 ( editorImage == NULL || stage.diffuse ) ) {
				editorImage = image;
			}
		}
	}
	if ( settings.entityModeFrames && entityModeStageCount != 1 ) {
		return Fail( source, diagnostic, MATERIAL_BAD_SOURCE, -1 );
	}
	for ( int channel = 0; channel < 3; ++channel ) {
		if ( !bspView_t::FloatIsFinite( plan.specularColor[ channel ] ) || plan.specularColor[ channel ] < 0 ||
			 plan.specularColor[ channel ] > 1 ) {
			return Fail( source, diagnostic, MATERIAL_BAD_SOURCE, -1 );
		}
	}
	if ( plan.sourceWaveDeform ) {
		if ( !bspView_t::FloatIsFinite( plan.sourceWaveSpread ) || plan.sourceWaveSpread < 0 ||
			 plan.sourceWaveSpread > 1000000 ) {
			return Fail( source, diagnostic, MATERIAL_BAD_SOURCE, -1 );
		}
		for ( int i = 0; i < 4; ++i ) {
			if ( !bspView_t::FloatIsFinite( plan.sourceWave[ i ] ) || plan.sourceWave[ i ] < -1000000 ||
				 plan.sourceWave[ i ] > 1000000 ) {
				return Fail( source, diagnostic, MATERIAL_BAD_SOURCE, -1 );
			}
		}
	}
	diagnostic.requiredBytes = source.MemoryBytes( ) + uint64_t( source.SourceBytes( ) ) +
							   uint64_t( plan.stages.NumAllocated( ) ) * sizeof( materialStage_t ) + 4096;
	if ( diagnostic.requiredBytes > settings.limits.memoryLimit ) {
		return Fail( source, diagnostic, MATERIAL_MEMORY_LIMIT, -1 );
	}
	materialWriter_t out( file, settings, diagnostic );
	if ( !Poll( source, settings, diagnostic,
				plan.implicitImage ? -1 : source.Shader( plan.sourceShader )->nameToken ) ) {
		return false;
	}
	bool waves = false;
	bool tables[ materialWave_t::RANDOM_STEP + 1 ] = { false };
	for ( int i = 0; i < plan.stages.Num( ); ++i ) {
		waves = waves || plan.stages[ i ].rgbWave.kind != materialWave_t::NONE ||
				plan.stages[ i ].alphaWave.kind != materialWave_t::NONE;
		tables[ plan.stages[ i ].rgbWave.kind ]	  = true;
		tables[ plan.stages[ i ].alphaWave.kind ] = true;
		for ( int modifier = 0; modifier < plan.stages[ i ].modifierCount; ++modifier ) {
			tables[ plan.stages[ i ].modifiers[ modifier ].wave ] = true;
		}
	}
	if ( waves ) {
		out.Text( "table " );
		out.Text( nativeName );
		out.Text( "_waveClamp { clamp { 0, 1 } }\n" );
	}
	for ( int table = materialWave_t::NOISE; table <= materialWave_t::RANDOM_STEP; ++table ) {
		if ( !tables[ table ] ) {
			continue;
		}
		out.Text( "table " );
		out.Text( nativeName );
		out.Text( WaveSuffix( static_cast<materialWave_t::kind_t>( table ) ) );
		out.Text( table == materialWave_t::NOISE ? " { { " : " { snap { " );
		idRandom random( 0x31415926 );
		const int count = table == materialWave_t::NOISE || table == materialWave_t::RANDOM_STEP ? 256 : 1024;
		for ( int i = 0; i < count; ++i ) {
			if ( !Poll( source, settings, diagnostic, -1 ) ) {
				return false;
			}
			if ( i != 0 ) {
				out.Text( ", " );
			}
			const float phase = float( i ) / 1024.0f;
			float		value;
			if ( table == materialWave_t::NOISE ) {
				value = random.CRandomFloat( );
			} else if ( table == materialWave_t::RANDOM_STEP ) {
				value = 1 + random.CRandomFloat( );
			} else if ( table == materialWave_t::SQUARE ) {
				value = i < 512 ? 1.0f : -1.0f;
			} else if ( table == materialWave_t::TRIANGLE ) {
				value = i < 256 ? phase * 4 : ( i < 768 ? 2 - phase * 4 : phase * 4 - 4 );
			} else {
				value = table == materialWave_t::SAW ? phase : 1 - phase;
			}
			out.Scalar( value );
		}
		out.Text( " } }\n" );
	}
	for ( int i = 0; i < plan.stages.Num( ); ++i ) {
		const materialStage_t &stage = plan.stages[ i ];
		if ( stage.frameCount < 2 || stage.oneShot || ( settings.entityModeFrames && !stage.inverseAlphaEmission ) ) {
			continue;
		}
		out.Text( "table " );
		out.Text( nativeName );
		char suffix[ 64 ];
		idStr::snPrintf( suffix, sizeof( suffix ), "_frames%d { snap { ", i );
		out.Text( suffix );
		for ( int frame = 0; frame < stage.frameCount; ++frame ) {
			if ( !Poll( source, settings, diagnostic, -1 ) ) {
				return false;
			}
			if ( frame != 0 ) {
				out.Text( ", " );
			}
			out.Scalar( float( frame ) );
		}
		out.Text( " } }\n" );
	}
	out.Text( nativeName );
	out.Text( "\n{\n" );
	if ( !plainDiffuse ) {
		if ( editorImage == NULL ) {
			editorImage = plan.stages.Num( ) && plan.stages[ 0 ].video ? "textures/editor/gui.tga"
																	   : "textures/common/flatblack.tga";
		}
		out.Text( "qer_editorimage \"" );
		out.Text( editorImage );
		out.Text( "\"\n" );
	}
	if ( plan.sourceCrystalReflectionUv ) {
		out.Text( "// Raven crystal reflection uses scaled mesh UVs in this conversion.\n" );
	}
	if ( plan.sourceWater ) {
		out.Text( "water\n" );
	}
	if ( plan.sourceLava ) {
		out.Text( "lava\n" );
	}
	if ( plan.sourceSlime ) {
		out.Text( "slime\n" );
	}
	if ( plan.sourceFlare[ 0 ] != '\0' ) {
		out.Text( "// Raven q3map_flare " );
		out.Text( plan.sourceFlare );
		out.Text( "; compiled flare rendering is not converted.\n" );
	}
	if ( plan.excludedSurfaceSpriteStages != 0 ) {
		out.Text( "// Omitted Raven surface sprite stages: " );
		out.Scalar( float( plan.excludedSurfaceSpriteStages ) );
		out.Text( ".\n" );
	}
	if ( plan.sourceOpaqueSort ) {
		out.Text( "sort opaque\n" );
	} else if ( plan.sourceDecalSort ) {
		out.Text( "sort decal\n" );
	} else if ( plan.sourceSeeThroughSort ) {
		out.Text( "sort medium\n" );
	}
	if ( plan.sourcePolygonOffset ) {
		out.Text( "polygonOffset 1\n" );
	}
	if ( plan.sourceSprite ) {
		out.Text( plan.sourceTube ? "discrete\ndeform tube\n" : "discrete\ndeform sprite\n" );
	}
	if ( plan.sourceWaveDeform ) {
		// Native normal expansion retains the temporal wave. The source's
		// position-dependent phase spread remains an explicit approximation.
		out.Text( "deform expand ( " );
		out.Scalar( plan.sourceWave[ 0 ] );
		out.Text( " + " );
		out.Scalar( plan.sourceWave[ 1 ] );
		out.Text( " * sinTable[ " );
		out.Scalar( plan.sourceWave[ 2 ] );
		out.Text( " + " );
		out.Clock( );
		out.Text( " * " );
		out.Scalar( plan.sourceWave[ 3 ] );
		out.Text( " ] )\n" );
	}
	const char *profile = GeneratedProfile( source, plan );
	if ( profile ) {
		out.Text( "pbrProfile " );
		out.Text( profile );
		out.Text( "\n" );
	}
	const char *metal = MetalStepDescription( plan.surface );
	if ( plan.surface.step != STEP_NATIVE || *metal ) {
		out.Text( "description \"" );
		out.Text( SurfaceStepDescription( plan.surface.step ) );
		if ( plan.surface.step != STEP_NATIVE && *metal ) {
			out.Text( " " );
		}
		out.Text( metal );
		out.Text( "\"\n" );
	}
	const char *surfaceType = NativeSurfaceName( plan.surface.type );
	if ( surfaceType[ 0 ] != '\0' ) {
		out.Text( surfaceType );
		out.Text( "\n" );
	}
	const unsigned int surfaceFlags =
		plan.surface.flags | ( plan.noMarks ? SURFACE_NO_MARKS : 0 ) | ( plan.sourceForcefield ? SURFACE_REFLECT : 0 );
	for ( int bit = 0; bit < SURFACE_FLAG_BITS; ++bit ) {
		if ( ( surfaceFlags & ( 1u << bit ) ) != 0 ) {
			out.Text( NativeSurfaceFlagName( bit ) );
			out.Text( "\n" );
		}
	}
	if ( plan.translucent ) {
		out.Text( "translucent\n" );
	}
	if ( plan.noShadows ) {
		out.Text( "noShadows\n" );
	}
	if ( settings.noSelfShadow ) {
		out.Text( "noSelfShadow\n" );
	}
	if ( plan.twoSided ) {
		out.Text( "twoSided\n" );
		// Native twoSided implies no shadows. Keep the thin cards from shadowing themselves.
		const bool cutout = !plan.translucent && plan.stages.Num( ) > 0 && plan.stages[ 0 ].diffuse &&
							plan.stages[ 0 ].alphaTest != MATERIAL_ALPHA_NONE;
		if ( ( plan.actorCutout || cutout ) && !plan.noShadows ) {
			out.Text( "forceShadows\n" );
			if ( !settings.noSelfShadow ) {
				out.Text( "noSelfShadow\n" );
			}
		}
	}
	if ( plan.nonSolid ) {
		out.Text( "nonsolid\n" );
	}
	if ( plan.sourceSky ) {
		// Raven skips the outer box for skyParms - <height> -. Preserve the
		// sky surface and its sun without requesting nonexistent cube faces.
		if ( !plan.HasSkyCube( ) ) {
			// A stage-free Q4 material otherwise defaults to translucent coverage.
			out.Text( "sky\nforceOpaque\nnoOverlays\n}\n" );
			return diagnostic.error == MATERIAL_OK;
		}
		out.Text( "sky\nnoOverlays\n{\n" );
		if ( settings.academySky ) {
			// rvCameraPortalSky draws this cube in the secondary view. Only
			// suppress it when the player is compositing that view behind the map.
			out.Text( "if ( global7 >= 0 )\n" );
		}
		if ( plan.sourceNoCompression ) {
			out.Text( "forceHighQuality\n" );
		}
		out.Text( "cameraCubeMap \"" );
		out.Text( cubeRoot );
		out.Text( "\"\ntexgen skybox\nrgb 1\n}\n" );
		if ( !plan.stages.Num( ) ) {
			out.Text( "}\n" );
			return diagnostic.error == MATERIAL_OK;
		}
	}
	if ( plan.sourcePortal ) {
		if ( plan.portalFadeDistance > 0 ) {
			out.Text( "// Raven portal alpha range " );
			out.Scalar( plan.portalFadeDistance );
			out.Text( settings.remotePortal ? " is not applied by the native remote view.\n"
											: " is not applied by the native mirror.\n" );
		}
		// mirrorRenderMap sets TG_SCREEN implicitly. Unlike a security feed,
		// Raven's linked view projects through the window using screen coordinates.
		out.Text( settings.remotePortal ? "{\nblend gl_one, gl_zero\nremoteRenderMap 512 512\nscreen\nrgb 1\n}\n"
										: "{\nblend gl_one, gl_zero\nmirrorRenderMap 512 512\nrgb 1\n}\n" );
	}
	bool texturedSpecular = false;
	for ( int i = 1; i < plan.stages.Num( ); ++i ) {
		const materialStage_t &stage = plan.stages[ i ];
		if ( stage.sourceAlphaSpecular && ( stage.blend == MATERIAL_ALPHA_ADD || stage.blend == MATERIAL_ALPHA ) ) {
			texturedSpecular = true;
			break;
		}
	}
	if ( texturedSpecular || ( UsesDetentionPanelMask( source, plan.sourceShader ) && !plan.nativeSpecular ) ) {
		out.Text( "bumpmap _flat\n" );
	}
	if ( plan.nativeSpecular && !plan.terrainBlend ) {
		out.Text( "bumpmap _flat\n" );
		WriteNativeSpecular( out, plan, "" );
	}
	imageOffset = cubeImages;
	for ( int i = 0; i <= plan.stages.Num( ); ++i ) {
		if ( reflection && i == plan.nativeReflectionStage ) {
			if ( i == 0 && plan.reflectionDoubleModulate ) {
				out.Text( "{\nblend diffusemap\nmap _white\n}\n" );
			}
			if ( plan.reflectionAlpha >= 0.0f ) {
				out.Text( "{\nblend gl_src_alpha, gl_one_minus_src_alpha\nalpha " );
				out.Scalar( plan.reflectionAlpha );
				out.Text( "\n" );
			} else if ( plan.reflectionInverseAlpha >= 0.0f ) {
				out.Text( "{\nblend gl_one_minus_src_alpha, gl_src_alpha\nalpha " );
				out.Scalar( plan.reflectionInverseAlpha );
				out.Text( "\n" );
			} else {
				out.Text( plan.reflectionScreen					? "{\nblend gl_one, gl_one_minus_src_color\n"
						  : plan.reflectionDoubleModulate		? "{\nblend gl_dst_color, gl_src_color\n"
						  : i == 0 && !plan.translucent			? "{\nblend gl_one, gl_zero\n"
						  : plan.reflectionModulatesDestination ? "{\nblend gl_dst_color, gl_one\n"
																: "{\nblend add\n" );
			}
			if ( plan.reflectionScroll[ 0 ] || plan.reflectionScroll[ 1 ] ) {
				out.Text( "scroll " );
				out.Clock( );
				out.Text( " * " );
				out.Scalar( plan.reflectionScroll[ 0 ] );
				out.Text( ", " );
				out.Clock( );
				out.Text( " * " );
				out.Scalar( plan.reflectionScroll[ 1 ] );
				out.Text( "\n" );
			}
			out.Text( "texgen reflect\ncubeMap \"" );
			out.Text( resolvedImages[ imageCount ] );
			out.Text( "\"\n}\n" );
		}
		if ( i == plan.stages.Num( ) ) {
			break;
		}
		const materialStage_t &stage = plan.stages[ i ];
		// Native interactions share one vertex-color mode for diffuse and
		// specular. A single unmasked highlight would also unmask the last
		// diffuse stage, adding a whole second texture at the terrain edge.
		if ( plan.terrainBlend ) {
			out.Text( "bumpmap _flat\n" );
		}
		for ( int frame = 0; frame < stage.frameCount; ++frame ) {
			if ( !Poll( source, settings, diagnostic, -1 ) ) {
				return false;
			}
			if ( stage.glow && frame == 0 ) {
				out.Text( "// Raven glow stage; selective bloom is not converted.\n" );
			}
			out.Text( "{\n" );
			if ( plan.sourceSky ) {
				if ( settings.academySky ) {
					out.Text( "if ( global7 >= 0 )\n" );
				}
				out.Text( "texgen skyCloud " );
				out.Scalar( plan.sourceCloudHeight );
				out.Text( "\n" );
			}
			if ( stage.inverseAlphaEmission ) {
				out.Text( "if ( parm10 == 0 && " );
				out.Text( nativeName );
				char suffix[ 64 ];
				idStr::snPrintf( suffix, sizeof( suffix ), "_frames%d[ ", i );
				out.Text( suffix );
				out.Clock( );
				out.Text( " * " );
				out.Scalar( stage.frameRate / stage.frameCount );
				out.Text( " ] == " );
				out.Scalar( float( frame ) );
				out.Text( " )\n" );
			} else if ( settings.entityModeFrames && stage.frameCount > 1 ) {
				out.Text( "if ( parm7 == " );
				out.Scalar( float( frame ) );
				out.Text( " )\n" );
			} else if ( stage.frameCount > 1 ) {
				out.Text( "if ( ( parm8 == 0 && ( " );
				if ( stage.oneShot ) {
					if ( frame != 0 ) {
						out.Clock( );
						out.Text( " * " );
						out.Scalar( stage.frameRate );
						out.Text( " >= " );
						out.Scalar( float( frame ) );
					}
					if ( frame != stage.frameCount - 1 ) {
						if ( frame != 0 ) {
							out.Text( " && " );
						}
						out.Clock( );
						out.Text( " * " );
						out.Scalar( stage.frameRate );
						out.Text( " < " );
						out.Scalar( float( frame + 1 ) );
					}
				} else {
					out.Clock( );
					out.Text( frame == 0 ? " < 0 || " : " >= 0 && " );
					out.Text( nativeName );
					char suffix[ 64 ];
					idStr::snPrintf( suffix, sizeof( suffix ), "_frames%d[ ", i );
					out.Text( suffix );
					out.Clock( );
					out.Text( " * " );
					out.Scalar( stage.frameRate );
					out.Text( " / " );
					out.Scalar( float( stage.frameCount ) );
					out.Text( " ] == " );
					out.Scalar( float( frame ) );
				}
				out.Text( " ) ) || ( parm8 != 0 && " );
				if ( stage.oneShot ) {
					out.Text( frame == stage.frameCount - 1 ? "parm9 >= " : "parm9 == " );
				} else {
					out.Text( "( parm9 % " );
					out.Scalar( float( stage.frameCount ) );
					out.Text( " ) == " );
				}
				out.Scalar( float( frame ) );
				out.Text( " ) )\n" );
			}
			if ( plan.sourceForceSight ) {
				out.Text( "if ( global6 > 0 )\n" );
			}
			out.Text( "blend " );
			if ( stage.diffuse ) {
				out.Text( "diffusemap\n" );
			} else if ( texturedSpecular && stage.sourceAlphaSpecular ) {
				out.Text( "specularmap\n" );
			} else if ( stage.blend == MATERIAL_ADD ) {
				out.Text( "add\n" );
			} else if ( stage.blend == MATERIAL_ALPHA_ADD ) {
				out.Text( "gl_src_alpha, gl_one\n" );
			} else if ( stage.blend == MATERIAL_ALPHA ) {
				out.Text( "blend\n" );
			} else if ( stage.blend == MATERIAL_FILTER ) {
				out.Text( "filter\n" );
			} else if ( stage.blend == MATERIAL_CUSTOM ) {
				out.Text( FactorName( stage.sourceFactor ) );
				out.Text( ", " );
				out.Text( FactorName( stage.destinationFactor ) );
				out.Text( "\n" );
			} else {
				out.Text( "gl_one, gl_zero\n" );
			}
			if ( plan.noPicMip ) {
				out.Text( "nopicmip\n" );
			}
			if ( plan.sourceNoCompression ) {
				out.Text( "forceHighQuality\n" );
			}
			if ( plan.noMipMaps ) {
				out.Text( "linear\n" );
			}
			if ( stage.clamp ) {
				out.Text( "clamp\n" );
			}
			if ( stage.vertexColor && ( plan.terrainBlend || !settings.vertexColorIsWhite ) ) {
				out.Text( "vertexColor\n" );
			}
			if ( stage.inverseVertexColor ) {
				out.Text( "inverseVertexColor\n" );
			}
			if ( stage.entityTint ) {
				out.Text( "red parm0\ngreen parm1\nblue parm2\n" );
			}
			if ( stage.rgbWave.kind != materialWave_t::NONE ) {
				out.Text( "rgb " );
				out.Wave( stage.rgbWave, nativeName );
			}
			if ( stage.alphaWave.kind != materialWave_t::NONE ) {
				out.Text( "alpha " );
				out.Wave( stage.alphaWave, nativeName );
			}
			if ( stage.constantRgb ) {
				const char *components[ 3 ] = { "red ", "green ", "blue " };
				for ( int channel = 0; channel < 3; ++channel ) {
					out.Text( components[ channel ] );
					out.Scalar( stage.color[ channel ] );
					out.Text( "\n" );
				}
			}
			if ( stage.constantAlpha ) {
				out.Text( "alpha " );
				out.Scalar( stage.color[ 3 ] );
				out.Text( "\n" );
			}
			if ( stage.sourceAlphaSpecular && !texturedSpecular ) {
				out.Text( "// Raven lightingSpecular changed only the replaced framebuffer alpha.\n" );
			}
			if ( stage.ignoreAlphaTest ) {
				out.Text( "ignoreAlphaTest\n" );
			}
			const bool invertCutout =
				stage.alphaTest == MATERIAL_ALPHA_LT128 &&
				( stage.diffuse || ( stage.blend == MATERIAL_ADD && plan.stages[ 0 ].diffuse &&
									 plan.stages[ 0 ].alphaTest == MATERIAL_ALPHA_LT128 &&
									 strcmp( stage.FrameImage( frame ), plan.stages[ 0 ].FrameImage( 0 ) ) == 0 ) );
			if ( stage.alphaTest == MATERIAL_ALPHA_GE128 || invertCutout ) {
				out.Text( "alphaTest 0.5\n" );
			} else if ( stage.alphaTest == MATERIAL_ALPHA_GE192 ) {
				out.Text( "alphaTest 0.75\n" );
			} else if ( stage.alphaTest == MATERIAL_ALPHA_GT0 ) {
				out.Text( "alphaTest 0\n" );
			} else if ( stage.alphaTest == MATERIAL_ALPHA_LT128 ) {
				out.Text( "alphaFunc less\nalphaTest 0.5\n" );
			}
			// Native Q4 postmultiplies each authored matrix; Raven applies source
			// modifiers sequentially to the coordinates, so emit them in reverse.
			for ( int index = stage.modifierCount - 1; index >= 0; --index ) {
				const materialStage_t::modifier_t &modifier = stage.modifiers[ index ];
				if ( modifier.kind == materialStage_t::UV_ROTATE ) {
					out.Text( "rotate " );
					out.Clock( );
					out.Text( " * " );
					out.Scalar( -modifier.values[ 0 ] / 360.0f );
				} else if ( modifier.kind == materialStage_t::UV_STRETCH ) {
					// Raven reciprocates the wave about UV (0.5, 0.5). Its exact-zero
					// frame is undefined; use identity there, avoiding NaN matrices.
					out.Text( "centerScale " );
					for ( int axis = 0; axis < 2; ++axis ) {
						if ( axis != 0 ) {
							out.Text( ", " );
						}
						out.Text( "1 / ( " );
						for ( int copy = 0; copy < 2; ++copy ) {
							if ( copy != 0 ) {
								out.Text( " + ( " );
							}
							out.WaveValue( modifier.wave, modifier.values, nativeName );
						}
						out.Text( " == 0 ) )" );
					}
				} else if ( modifier.kind == materialStage_t::UV_TURB ) {
					out.Text( "scroll " );
					for ( int axis = 0; axis < 2; ++axis ) {
						if ( axis != 0 ) {
							out.Text( ", " );
						}
						out.Scalar( modifier.values[ 1 ] );
						out.Text( " * sinTable[ " );
						out.Scalar( modifier.values[ 2 ] );
						out.Text( " + " );
						out.Clock( );
						out.Text( " * " );
						out.Scalar( modifier.values[ 3 ] );
						out.Text( " ]" );
					}
				} else {
					out.Text( modifier.kind == materialStage_t::UV_SCALE	   ? "scale "
							  : modifier.kind == materialStage_t::UV_TRANSLATE ? "translate "
																			   : "scroll " );
					for ( int axis = 0; axis < 2; ++axis ) {
						if ( axis != 0 ) {
							out.Text( ", " );
						}
						if ( modifier.kind == materialStage_t::UV_SCROLL ) {
							out.Clock( );
							out.Text( " * " );
						}
						out.Scalar( modifier.values[ axis ] );
					}
				}
				out.Text( "\n" );
			}
			if ( invertCutout ) {
				out.Text( "map invertAlpha( \"" );
			} else {
				out.Text( stage.video ? "videoMap loop \"" : "map \"" );
			}
			if ( stage.tintMask ) {
				const char *base = settings.tintLayerSource ? settings.tintLayerSource : resolvedImages[ imageOffset ];
				const char *extension = strrchr( base, '.' );
				if ( !extension || idStr::Icmp( extension, ".png" ) || !archiveView_t::Normalize( base, checked ) ) {
					return false;
				}
				out.Bytes( base, extension - base );
				out.Text( "_tint.png\"\n}\n{\nblend diffusemap\nmap \"" );
				out.Bytes( base, extension - base );
				out.Text( "_fixed.png" );
				++imageOffset;
			} else {
				out.Text( resolvedImages[ imageOffset++ ] );
			}
			out.Text( invertCutout ? "\" )\n}\n" : "\"\n}\n" );
		}
		if ( plan.terrainBlend && plan.nativeSpecular ) {
			WriteNativeSpecular( out, plan, stage.inverseVertexColor ? "inverseVertexColor\n" : "vertexColor\n" );
		}
	}

	if ( settings.actorFill && plan.mountedGlowImage[ 0 ] == '\0' && !plan.translucent && !plan.sourceSprite &&
		 !plan.sourceWaveDeform ) {
		int image = 0;
		for ( int i = 0; i < plan.stages.Num( ); ++i ) {
			const materialStage_t &stage = plan.stages[ i ];
			if ( stage.diffuse && stage.frameCount == 1 && stage.modifierCount == 0 &&
				 stage.alphaTest == MATERIAL_ALPHA_NONE && !stage.vertexColor && !stage.inverseVertexColor &&
				 !stage.constantRgb && stage.rgbWave.kind == materialWave_t::NONE ) {
				if ( !Poll( source, settings, diagnostic, -1 ) ) {
					return false;
				}
				// Actor MD5 materials reserve parm10 for Raven's optional
				// extra ambient fill. The map and other models never see it.
				out.Text( "{\nif ( parm10 > 0 )\nblend add\nrgb parm10\n" );
				if ( stage.clamp ) {
					out.Text( "clamp\n" );
				}
				out.Text( "map \"" );
				out.Text( resolvedImages[ image ] );
				out.Text( "\"\n}\n" );
				break;
			}
			image += stage.frameCount;
		}
	}
	if ( settings.academyWater && plan.sourceWater && plan.translucent ) {
		WriteAcademyWater( out, source, plan );
	}
	if ( plan.ForceOpaque( ) ) {
		out.Text( "forceOpaque\n" );
	}
	out.Text( "}\n" );
	// The afterimage needs the skinned diffuse image without the opaque
	// lighting passes. The source remains available for split tint masks.
	if ( settings.actorImages && !plan.sourceSprite && !plan.sourceWaveDeform && !plan.mountedGlowImage[ 0 ] ) {
		int image = 0;
		for ( int i = 0; i < plan.stages.Num( ); ++i ) {
			const materialStage_t &stage = plan.stages[ i ];
			if ( stage.diffuse && stage.frameCount == 1 && !stage.video ) {
				out.Text( nativeName );
				out.Text( "_speed\n{\ntranslucent\nnoShadows\n{\nblend blend\n" );
				out.Text( stage.entityTint ? "red parm0\ngreen parm1\nblue parm2\n" : "rgb parm4\n" );
				out.Text( "alpha parm3\nmap \"" );
				if ( stage.tintMask ) {
					// The source alpha selects fixed RGB, not transparency. Fade
					// both layers but attenuate the background only once.
					const char *base = settings.tintLayerSource ? settings.tintLayerSource : resolvedImages[ image ];
					const char *extension = strrchr( base, '.' );
					if ( !extension || idStr::Icmp( extension, ".png" ) ||
						 !archiveView_t::Normalize( base, checked ) ) {
						return false;
					}
					out.Bytes( base, extension - base );
					out.Text( "_tint.png\"\n}\n{\nblend gl_src_alpha, gl_one\nrgb parm4\nalpha parm3\nmap \"" );
					out.Bytes( base, extension - base );
					out.Text( "_fixed.png" );
				} else {
					out.Text( resolvedImages[ image ] );
				}
				out.Text( "\"\n}\n}\n" );
				break;
			}
			image += stage.frameCount;
		}
	}
	return diagnostic.error == MATERIAL_OK;
}

bool WriteMaterial( const shaderView_t &source, const materialPlan_t &plan, const char *nativeName,
					const char *const *resolvedImages, int resolvedCount, idFile &file,
					const materialSettings_t &settings, materialDiagnostic_t &diagnostic ) {
	if ( !WriteMaterialDeclaration( source, plan, nativeName, resolvedImages, resolvedCount, file, settings,
									diagnostic ) ) {
		return false;
	}
	if ( !plan.sourcePortal || !settings.remotePortal ) {
		return true;
	}
	// A cycling surface can become a mirror on any link. Share the authored
	// overlay images and account for both declarations against one budget.
	materialSettings_t mirror = settings;
	mirror.remotePortal		  = false;
	mirror.outputLimit -= diagnostic.bytesWritten;
	mirror.limits.maximumReferences -= diagnostic.references;
	const uint64_t bytes	  = diagnostic.bytesWritten;
	const uint64_t references = diagnostic.references;
	char		   name[ 512 ];
	if ( strlen( nativeName ) + sizeof( "_mirror" ) > sizeof( name ) ) {
		return Fail( source, diagnostic, MATERIAL_BAD_SOURCE, -1 );
	}
	idStr::snPrintf( name, sizeof( name ), "%s_mirror", nativeName );
	const bool written =
		WriteMaterialDeclaration( source, plan, name, resolvedImages, resolvedCount, file, mirror, diagnostic );
	diagnostic.bytesWritten += bytes;
	diagnostic.references += references;
	return written;
}

const char *SourceSkyFaceName( int index ) {
	const char *names[ 6 ] = { "rt", "lf", "bk", "ft", "up", "dn" };
	return index >= 0 && index < 6 ? names[ index ] : NULL;
}

const char *NativeSkyFaceName( int index ) {
	const char *names[ 6 ] = { "forward", "back", "left", "right", "up", "down" };
	return index >= 0 && index < 6 ? names[ index ] : NULL;
}
} // namespace q3converter
