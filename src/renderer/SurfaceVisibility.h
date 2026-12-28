// Copyright (C) 2026 JKX
#pragma once

// suppressSurfaceInViewID normally matches a positive camera ID. A main
// third-person view and a mirror can both have ID zero, while -1 is already
// used for camera views. Keep this selector in the existing signed field.
constexpr int RE_SUPPRESS_NON_PORTAL = -2;

template<class View> constexpr bool R_SuppressSurfaceInView( int selector, const View &view ) {
	if ( selector == RE_SUPPRESS_NON_PORTAL ) {
		return !view.isSubview || view.isXraySubview || !( view.isMirror || view.renderView.remotePortal );
	}
	return selector != 0 && selector == view.renderView.viewID;
}
