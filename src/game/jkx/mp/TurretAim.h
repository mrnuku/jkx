// Copyright (C) 2026 JKX
#pragma once

namespace jkx {

// Both arena clients compare integer distances, but step and snap using
// float angles. Keep Raven's 361 wrap and positive turn on a tie.
constexpr float CreepToPositionMP( float ideal, float current ) {
	const int difference = int( ideal ) - int( current );
	const int negative	 = difference <= 0 ? -difference : 360 - difference;
	const int positive	 = difference <= 0 ? 360 + difference : difference;
	if ( negative < positive ) {
		current -= 90;
		if ( current < ideal && current + 180 >= ideal ) {
			current = ideal;
		}
		return current < 0 ? current + 361 : current;
	}
	current += 90;
	if ( current > ideal && current - 180 <= ideal ) {
		current = ideal;
	}
	return current > 360 ? current - 361 : current;
}

// TurretClientRun folds a fractional overshoot only on entering the
// idle branch. Doing this during tracking changes the next arc choice.
constexpr float TurretIdleYawMP( float yaw ) {
	return yaw > 360 ? yaw - 361 : yaw;
}

constexpr float TurretIdleTurnMP( int now, int last ) {
	return !last ? 0.0f : now - last >= 12000 ? 360.0f : float( ( now - last ) * 0.03 );
}

}
