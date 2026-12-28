// Copyright (C) 2026 JKX
static void PresentAssassinShieldJK3( jkxNPC &owner, jkx::shieldShell_t &bubble ) {
	const int			  handle = owner.GetModelDefHandle( );
	const renderEntity_t *body	 = handle >= 0 ? gameRenderWorld->GetRenderEntity( handle ) : NULL;
	if ( !body || !body->joints || !body->hModel || owner.IsHidden( ) || owner.health <= 0 ||
		 !owner.spawnArgs.GetBool( "bubbleShield" ) ) {
		bubble.Free( );
		return;
	}
	idStr path = body->hModel->Name( );
	path.StripFileExtension( );
	path += "_shield.md5mesh";
	idRenderModel *model = renderModelManager->CheckModel( path );
	if ( !model || model->NumJoints( ) != body->numJoints ) {
		bubble.Free( );
		return;
	}
	// The separate surface shares the animated pose, never the collision hull.
	renderEntity_t shell		= *body;
	shell.hModel				= model;
	shell.customShader			= NULL;
	shell.customSkin			= NULL;
	shell.callback				= NULL;
	shell.callbackData			= NULL;
	shell.noShadow				= true;
	shell.noDynamicInteractions = true;
	shell.bounds.AddBounds( model->Bounds( ) );
	const float intensity = owner.spawnArgs.GetInt( "bubbleIntensity" ) / 255.0f;
	for ( int i = 0; i < 4; ++i ) {
		shell.shaderParms[ i ] = intensity;
	}
	if ( bubble.shieldHandle < 0 ) {
		bubble.shieldHandle = gameRenderWorld->AddEntityDef( &shell );
	} else {
		gameRenderWorld->UpdateEntityDef( bubble.shieldHandle, &shell );
	}
}
