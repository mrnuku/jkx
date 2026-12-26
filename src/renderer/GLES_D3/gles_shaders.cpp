// Copyright (C) 2026 DarkMatter Productions
//
/*
===============================================================================

	gles_d3 -- shader source lookup.

	The sources themselves live one stage per file under GLES_D3/glsl/,
	following the d3es/neo/renderer/glsl convention: complete programs in raw
	string literals, `#version` and precision included, so a file can be
	pasted into a validator unchanged and a disk override
	(r_glesD3ShaderPath) is byte-identical to what ships.

	This file is only the id -> source and id -> name mapping.


===============================================================================
*/

#ifdef OPENQ4_RENDERER_GLES_MODULE

#include "../../idlib/precompiled.h"
#pragma hdrstop

#include "../tr_local.h"
#include "gles_program.h"
#include "glsl/glsl_shaders.h"

static const char * const glesSkyCloudShaderFP = R"(#version 300 es
precision highp float;
uniform sampler2D uTexture0;
uniform vec4 uColor;
uniform vec4 uTexMatrixS;
uniform vec4 uTexMatrixT;
uniform float uCloudHeight;
in vec3 vTexDir;
in vec4 vColor;
out vec4 fragColor;
)"
#define SKY_CLOUD_GLSL(body) #body
#include "../SkyCloud.glsl"
#undef SKY_CLOUD_GLSL
R"(
void main() {
    vec4 st = vec4(skyCloudUV(vTexDir, uCloudHeight), 0.0, 1.0);
    vec2 uv = vec2(dot(st, uTexMatrixS), dot(st, uTexMatrixT));
    fragColor = texture(uTexture0, uv) * uColor * vColor;
}
)";

/*
====================
R_GLESD3_EmbeddedShaderSource
====================
*/
const char *R_GLESD3_EmbeddedShaderSource( glesD3ProgramId_t id, GLenum stage ) {
	const bool vertex = ( stage == GL_VERTEX_SHADER );
	switch ( id ) {
		case GLESD3_PROGRAM_DEBUG:
			return vertex ? glesDebugShaderVP : glesDebugShaderFP;
		case GLESD3_PROGRAM_MATERIAL:
			return vertex ? glesMaterialShaderVP : glesMaterialShaderFP;
		case GLESD3_PROGRAM_INTERACTION:
			return vertex ? glesInteractionShaderVP : glesInteractionShaderFP;
		case GLESD3_PROGRAM_STENCIL_SHADOW:
			return vertex ? glesStencilShadowShaderVP : glesStencilShadowShaderFP;
		case GLESD3_PROGRAM_FOG:
			return vertex ? glesFogShaderVP : glesFogShaderFP;
		case GLESD3_PROGRAM_BLEND_LIGHT:
			return vertex ? glesBlendLightShaderVP : glesBlendLightShaderFP;
		case GLESD3_PROGRAM_CUBEMAP:
			return vertex ? glesCubeMapShaderVP : glesCubeMapShaderFP;
		case GLESD3_PROGRAM_SKY_CLOUD:
			return vertex ? glesCubeMapShaderVP : glesSkyCloudShaderFP;
		case GLESD3_PROGRAM_ENVIRONMENT:
			return vertex ? glesEnvironmentShaderVP : glesEnvironmentShaderFP;
		case GLESD3_PROGRAM_BUMPY_ENVIRONMENT:
			return vertex ? glesBumpyEnvironmentShaderVP : glesBumpyEnvironmentShaderFP;
		case GLESD3_PROGRAM_HEATHAZE:
			return vertex ? glesHeatHazeShaderVP : glesHeatHazeShaderFP;
		case GLESD3_PROGRAM_HEATHAZE_MASK:
			return vertex ? glesHeatHazeShaderVP : glesHeatHazeMaskShaderFP;
		case GLESD3_PROGRAM_MONOCHROME:
			return vertex ? glesMonochromeShaderVP : glesMonochromeShaderFP;
		default:
			return NULL;
	}
}

/*
====================
R_GLESD3_ProgramName

Doubles as the disk-override basename: r_glesD3ShaderPath looks for
<name>.vert and <name>.frag.
====================
*/
const char *R_GLESD3_ProgramName( glesD3ProgramId_t id ) {
	switch ( id ) {
		case GLESD3_PROGRAM_DEBUG:
			return "gles_d3_debug";
		case GLESD3_PROGRAM_MATERIAL:
			return "gles_d3_material";
		case GLESD3_PROGRAM_INTERACTION:
			return "gles_d3_interaction";
		case GLESD3_PROGRAM_STENCIL_SHADOW:
			return "gles_d3_stencilshadow";
		case GLESD3_PROGRAM_FOG:
			return "gles_d3_fog";
		case GLESD3_PROGRAM_BLEND_LIGHT:
			return "gles_d3_blendlight";
		case GLESD3_PROGRAM_CUBEMAP:
			return "gles_d3_cubemap";
		case GLESD3_PROGRAM_SKY_CLOUD:
			return "gles_d3_sky_cloud";
		case GLESD3_PROGRAM_ENVIRONMENT:
			return "gles_d3_environment";
		case GLESD3_PROGRAM_BUMPY_ENVIRONMENT:
			return "gles_d3_bumpyenvironment";
		case GLESD3_PROGRAM_HEATHAZE:
			return "gles_d3_heathaze";
		case GLESD3_PROGRAM_HEATHAZE_MASK:
			return "gles_d3_heathaze_mask";
		case GLESD3_PROGRAM_MONOCHROME:
			return "gles_d3_monochrome";
		default:
			return "unknown";
	}
}

#endif /* OPENQ4_RENDERER_GLES_MODULE */
