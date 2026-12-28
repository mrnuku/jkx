#pragma once

// The two back ends and the front end share the level's diagnostic counts.
void R_LogShadowFallback( int lightIndex );
void R_ReportShadowFallbacks( );
void R_LogMissingJoints( const char *modelType, const char *name );
