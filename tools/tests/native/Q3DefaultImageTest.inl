// Copyright (C) 2026 JKX
#include "src/tools/q3converter/Q3DefaultImage.h"

static void TestAcademyDefaultImage( ) {
	materialSettings_t settings;
	materialDiagnostic_t diagnostic;
	materialPlan_t plan;
	bspShader_t shader = { "textures/test/missing", 0, raven::CONTENTS_SOLID | raven::CONTENTS_OPAQUE };
	Check( PlanImplicitMaterial( shader.name, settings, plan, diagnostic ), "implicit BSP image plan" );
	Check( !PlanAcademyDefaultImage( false, &shader, shader.name, false, plan ) &&
			   !PlanAcademyDefaultImage( true, NULL, shader.name, false, plan ) &&
			   !PlanAcademyDefaultImage( true, &shader, NULL, false, plan ) &&
			   !PlanAcademyDefaultImage( true, &shader, shader.name, true, plan ) &&
			   plan.stages[ 0 ].diffuse && plan.nativeSpecular,
		   "renderer default replaced an explicit, present, standalone or Outcast material" );
	shader.surfaceFlags = raven::SURF_SKY;
	Check( !PlanAcademyDefaultImage( true, &shader, shader.name, false, plan ), "missing sky accepted" );
	shader.surfaceFlags = 0;
	Check( PlanAcademyDefaultImage( true, &shader, shader.name, false, plan ) &&
			   !strcmp( plan.stages[ 0 ].image, shader.name ) && !plan.nativeSpecular && !plan.stages[ 0 ].diffuse,
		   "missing Academy BSP shader lost identity or acquired lighting" );
	const char *images[] = { "textures/test/renderer_default.tga" };
	shaderView_t source;
	materialFile_t file;
	Check( WriteMaterial( source, plan, "textures/test/default", images, 1, file, settings, diagnostic ),
		   "Academy default material writer" );
	file.bytes.Append( 0 );
	const char *text = reinterpret_cast<const char *>( file.bytes.Ptr( ) );
	Check( strstr( text, "blend gl_one, gl_zero" ) && strstr( text, "forceOpaque" ) &&
			   strstr( text, "textures/test/renderer_default.tga" ) && !strstr( text, "blend diffusemap" ),
		   "Academy default must use one opaque unlit image" );
	academyDefaultPixels_t pixels;
	AcademyDefaultPixels( pixels );
	bool matched = sizeof( pixels ) == 16 * 16 * 4;
	for ( int i = 0; i < 256; ++i ) {
		const int value = i < 16 || i >= 240 || i % 16 == 0 || i % 16 == 15 ? 255 : 32;
		for ( int channel = 0; channel < 4; ++channel ) {
			matched = matched && pixels[ i * 4 + channel ] == value;
		}
	}
	Check( matched, "Academy default image border, center or alpha changed" );
}
