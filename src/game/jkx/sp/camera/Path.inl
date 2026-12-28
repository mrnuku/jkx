// Copyright (C) 2026 JKX
// The camera's saved dictionary owns the sampled track and next cue.
// No script thread needs to stay alive while a path is playing.
void idCameraView::ClearPath( ) {
	const int count = spawnArgs.GetInt( "camera_roff_count" );
	for ( int i = 0; i < count && i < 512; ++i ) {
		spawnArgs.Delete( va( "camera_roff_xyz%d", i ) );
		spawnArgs.Delete( va( "camera_roff_rot%d", i ) );
		spawnArgs.Delete( va( "camera_roff_cut%d", i ) );
		spawnArgs.Delete( va( "camera_roff_lens%d", i ) );
		spawnArgs.Delete( va( "camera_roff_zoom%d", i ) );
	}
	spawnArgs.Delete( "camera_roff_count" );
	spawnArgs.Delete( "camera_roff_next" );
	spawnArgs.Delete( "camera_roff_time" );
	spawnArgs.Delete( "camera_roff_step" );
}

bool idCameraView::PathSample( const idVec3 &position, const idVec3 &rotation, int interval, bool cut,
							   const idVec3 &lens, int duration, bool accelerated ) {
	if ( duration < 0 || duration > 600000 || ( interval && ( interval < 50 || interval > 1000 ) ) ) {
		return false;
	}
	if ( interval ) {
		renderView_t view;
		GetViewParms( &view );
		ClearPath( );
		FollowDisable( );
		TrackDisable( );
		ClearPan( );
		spawnArgs.SetVector( "camera_roff_origin", view.vieworg );
		spawnArgs.SetAngles( "camera_roff_angles", view.viewaxis.ToAngles( ) );
		spawnArgs.SetInt( "camera_roff_time", gameLocal.time );
		spawnArgs.SetInt( "camera_roff_step", interval );
	}
	const int index = spawnArgs.GetInt( "camera_roff_count" );
	if ( index < 0 || index >= 512 || ( !index && !interval ) ) {
		return false;
	}
	const idAngles axis = spawnArgs.GetAngles( "camera_roff_angles" );
	spawnArgs.SetVector( va( "camera_roff_xyz%d", index ), spawnArgs.GetVector( "camera_roff_origin" ) + position );
	spawnArgs.SetVector( va( "camera_roff_rot%d", index ), idVec3( axis.pitch, axis.yaw, axis.roll ) + rotation );
	if ( cut ) {
		spawnArgs.SetBool( va( "camera_roff_cut%d", index ), true );
	}
	if ( lens.x > 0 && ( !accelerated || duration ) ) {
		spawnArgs.SetVector( va( "camera_roff_lens%d", index ), lens );
		spawnArgs.SetInt( va( "camera_roff_zoom%d", index ), accelerated ? -duration : duration );
	}
	spawnArgs.SetInt( "camera_roff_count", index + 1 );
	return true;
}

void idCameraView::AdvancePath( ) {
	const int count = spawnArgs.GetInt( "camera_roff_count" );
	const int step	= spawnArgs.GetInt( "camera_roff_step" );
	const int start = spawnArgs.GetInt( "camera_roff_time" );
	int		  next	= spawnArgs.GetInt( "camera_roff_next" );
	while ( next >= 0 && next < count && next < 512 && step >= 50 && step <= 1000 &&
			gameLocal.time - start >= next * step ) {
		const int	 time	  = start + next * step;
		const int	 duration = spawnArgs.GetBool( va( "camera_roff_cut%d", next ) ) ? 0 : step;
		const idVec3 from = spawnArgs.GetVector( next ? va( "camera_roff_xyz%d", next - 1 ) : "camera_roff_origin" );
		spawnArgs.SetVector( "camera_move_from", from );
		spawnArgs.SetVector( "camera_move_to", spawnArgs.GetVector( va( "camera_roff_xyz%d", next ) ) );
		spawnArgs.SetInt( "camera_move_start", time );
		spawnArgs.SetInt( "camera_move_duration", duration );
		if ( !spawnArgs.FindKey( "camera_follow_group" ) ) {
			const idVec3 angles =
				spawnArgs.GetVector( next ? va( "camera_roff_rot%d", next - 1 ) : "camera_roff_angles" );
			spawnArgs.SetVector( "camera_pan_from", angles );
			spawnArgs.SetVector( "camera_pan_delta", spawnArgs.GetVector( va( "camera_roff_rot%d", next ) ) - angles );
			spawnArgs.SetInt( "camera_pan_start", time );
			spawnArgs.SetInt( "camera_pan_duration", duration );
		}
		idVec3 lens;
		if ( spawnArgs.GetVector( va( "camera_roff_lens%d", next ), "0 0 0", lens ) ) {
			const int zoom = spawnArgs.GetInt( va( "camera_roff_zoom%d", next ) );
			if ( zoom < 0 ) {
				spawnArgs.SetVector( "camera_roff_accel", lens );
				spawnArgs.SetInt( "camera_roff_accel_time", time );
				spawnArgs.SetInt( "camera_roff_accel_length", -zoom );
			} else {
				spawnArgs.Delete( "camera_roff_accel" );
				fov.Init( time, zoom, zoom ? lens.x : lens.y, lens.y );
			}
		}
		++next;
		spawnArgs.SetInt( "camera_roff_next", next );
	}
	if ( count && next == count ) {
		ClearPath( );
	}
	idVec3 curve;
	if ( spawnArgs.GetVector( "camera_roff_accel", "0 0 0", curve ) ) {
		const int elapsed = gameLocal.time - spawnArgs.GetInt( "camera_roff_accel_time" );
		if ( elapsed > spawnArgs.GetInt( "camera_roff_accel_length" ) ) {
			spawnArgs.Delete( "camera_roff_accel" );
		} else {
			// CGCam_Roff lens velocity and acceleration are expressed per second.
			const float t	  = elapsed * 0.001f;
			const float angle = idMath::ClampFloat( 1, 179, curve.x + curve.y * t + 0.5f * curve.z * t * t );
			fov.Init( gameLocal.time, 0, angle, angle );
		}
	}
}
