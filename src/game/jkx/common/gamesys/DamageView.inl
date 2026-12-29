// Copyright (C) 2026 JKX
void idPlayerView::DamageFeedback( int amount, int health, int type, int yaw, int pitch, int hitTime ) {
	damageKickStart = gameLocal.time;
	damageBlobStart = hitTime;
	damageType		= type;
	damageValue		= jkx::DamageKick( health, amount );
	if ( yaw == 255 && pitch == 255 ) {
		damageX		= 0;
		damageY		= 0;
		damageRoll	= 0;
		damagePitch = -damageValue;
		return;
	}

	// CG_DamageFeedback projects back toward the attacker using the previous view.
	const idAngles		hit( jkx::DamageDegrees( pitch ), jkx::DamageDegrees( yaw ), 0 );
	const renderView_t *view = player->GetRenderView( );
	const idMat3		axis = view ? view->viewaxis : player->viewAngles.ToMat3( );
	idVec3				local;
	axis.ProjectVector( -hit.ToForward( ), local );
	damagePitch = -damageValue * local.x;
	damageRoll	= damageValue * local.y;
	damageX		= jkx::DamageCoordinate( -local.y, local.x );
	damageY		= jkx::DamageCoordinate( local.z, idMath::Sqrt( local.x * local.x + local.y * local.y ) );
}

void idPlayerView::DrawDamageBlob( const renderView_t &view ) const {
	if ( damageBlobStart < 0 || player->spectating || view.fov_x <= 0 || view.fov_y <= 0 ) {
		return;
	}
	const float fade = jkx::DamageBlobFade( gameLocal.time - damageBlobStart );
	if ( fade <= 0 ) {
		return;
	}
	const char		 *leaf	 = damageType == 0	 ? "borgeyeflare"
							   : damageType == 1 ? "dmgshader_shields"
												 : "dmgshader_shieldsandhealth";
	const char		 *title	 = player->GetGameTitle( ) == jkx::GAME_JK3 ? "jk3" : "jk2";
	const idMaterial *shader = declManager->FindMaterial( va( "%s/classic/%s", title, leaf ), false );
	if ( !shader ) {
		return;
	}

	// CG_DamageBlendBlob places a camera-facing sprite eight units out.
	// Project it directly so the near clip plane cannot cut through it.
	const float xScale = view.width * 0.5f / idMath::Tan( DEG2RAD( view.fov_x * 0.5f ) );
	const float yScale = view.height * 0.5f / idMath::Tan( DEG2RAD( view.fov_y * 0.5f ) );
	const float x	   = view.x + view.width * 0.5f + damageX * xScale;
	const float y	   = view.y + view.height * 0.5f - damageY * yScale;
	const float radius = damageValue * 3 * fade / 8;
	idVec3		color;
	for ( int i = 0; i < 3; ++i ) {
		color[ i ] = int( jkx::DamageBlobChannel( damageType, i ) * fade ) / 255.0f;
	}
	if ( cvarSystem->GetCVarBool( "ui_reducedFlashing" ) ) {
		color *= 0.4f;
	}
	idUserInterface *gui = jkx::StatusDocument( jkx::STATUS_BLOB );
	if ( !gui )
		return;
	gui->SetStateString( "blob", va( "q4-decl/%s", shader->GetName( ) ) );
	gui->SetStateFloat( "x", x );
	gui->SetStateFloat( "y", y );
	gui->SetStateFloat( "radiusX", radius * xScale );
	gui->SetStateFloat( "radiusY", radius * yScale );
	gui->SetStateFloat( "red", color.x );
	gui->SetStateFloat( "green", color.y );
	gui->SetStateFloat( "blue", color.z );
	gui->StateChanged( gameLocal.time );
	const bool viewport = renderSystem->GetUseUIViewportFor2D( );
	renderSystem->SetUseUIViewportFor2D( false );
	gui->Redraw( gameLocal.time );
	renderSystem->SetUseUIViewportFor2D( viewport );
}
