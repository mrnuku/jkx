static const int shieldImpactDuration = 500;

void idPlayerView::AddShieldHit( const idVec3 &worldPoint, int joint ) {
	const renderEntity_t &body = *player->GetRenderEntity( );
	if ( body.numJoints <= 0 || body.joints == NULL ) {
		return;
	}
	const idVec3 local = ( worldPoint - body.origin ) * body.axis.Transpose( );
	if ( joint < 0 || joint >= body.numJoints ) {
		float nearest = idMath::INFINITY;
		for ( int i = 0; i < body.numJoints; ++i ) {
			const float distance = ( local - body.joints[ i ].ToVec3( ) ).LengthSqr( );
			if ( distance < nearest ) {
				nearest = distance;
				joint	= i;
			}
		}
	}
	shieldHit_t &hit = shieldHits[ shieldHits[ 0 ].time <= shieldHits[ 1 ].time ? 0 : 1 ];
	if ( g_debugDamage.GetBool( ) ) {
		gameLocal.Printf( "Shield impact on %s at %s (model %s, joint %s)\n", player->GetName( ),
						  worldPoint.ToString( ), local.ToString( ),
						  player->GetAnimator( )->GetJointName( static_cast<jointHandle_t>( joint ) ) );
	}
	hit.time   = gameLocal.time;
	hit.joint  = joint;
	hit.offset = ( local - body.joints[ joint ].ToVec3( ) ) * body.joints[ joint ].ToMat3( ).Transpose( );
}

void idPlayerView::ClearShieldHits( ) {
	shieldHits[ 0 ].time = -1;
	shieldHits[ 1 ].time = -1;
	FreeShieldShell( );
}

void idPlayerView::FreeShieldShell( ) {
	if ( shieldHandle >= 0 ) {
		gameRenderWorld->FreeEntityDef( shieldHandle );
		shieldHandle = -1;
	}
}

void idPlayerView::PresentShieldShell( ) {
	const int now = gameLocal.time;
	if ( ( shieldHits[ 0 ].time < 0 || now - shieldHits[ 0 ].time >= shieldImpactDuration ) &&
		 ( shieldHits[ 1 ].time < 0 || now - shieldHits[ 1 ].time >= shieldImpactDuration ) ) {
		FreeShieldShell( );
		return;
	}
	const int			  handle = player->GetModelDefHandle( );
	const renderEntity_t *body	 = handle >= 0 ? gameRenderWorld->GetRenderEntity( handle ) : NULL;
	if ( body == NULL || body->joints == NULL || player->IsHidden( ) ) {
		FreeShieldShell( );
		return;
	}
	renderEntity_t shell		= *body;
	shell.customShader			= declManager->FindMaterial( "jkx/shield_impact" );
	shell.callback				= NULL;
	shell.callbackData			= NULL;
	shell.noShadow				= true;
	shell.noDynamicInteractions = true;
	for ( int i = 0; i < 2; ++i ) {
		const shieldHit_t &hit	= shieldHits[ i ];
		float			  *parm = &shell.shaderParms[ i * 4 ];
		parm[ 3 ]				= -1.0f;
		if ( hit.time < 0 || now < hit.time || now - hit.time >= shieldImpactDuration || hit.joint < 0 ||
			 hit.joint >= body->numJoints ) {
			continue;
		}
		const idJointMat &joint	 = body->joints[ hit.joint ];
		const idVec3	  center = joint.ToVec3( ) + hit.offset * joint.ToMat3( );
		parm[ 0 ]				 = center.x;
		parm[ 1 ]				 = center.y;
		parm[ 2 ]				 = center.z;
		parm[ 3 ]				 = ( now - hit.time ) / float( shieldImpactDuration );
	}
	if ( shieldHandle < 0 ) {
		shieldHandle = gameRenderWorld->AddEntityDef( &shell );
	} else {
		gameRenderWorld->UpdateEntityDef( shieldHandle, &shell );
	}
}
