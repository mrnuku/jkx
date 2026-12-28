// Copyright (C) 2026 JKX
#include "Preview.h"

static bool PrepareCustomPreview( const openq4::ui::ModelScene &scene, idUserInterface &gui, int time,
								  std::string &error ) {
	if ( !game || idStr::Icmp( cvarSystem->GetCVarString( "fs_game" ), "jkx" ) || !jkx::PreviewCommand( scene ) ) {
		error = "Model preview provider unavailable";
		return false;
	}
	gui.SetStateString( "hilt", scene.parts[ 0 ].model.c_str( ) );
	gui.SetStateInt( "blade", int( scene.previewIndex ) );
	gui.SetStateInt( "time", time );
	gui.SetStateBool( "rendered", false );
	return true;
}

static void DrawCustomPreview( const openq4::ui::ModelScene &scene, idUserInterface &gui ) {
	game->HandleMainMenuCommands( jkx::PreviewCommand( scene ), &gui );
}

static bool CustomPreviewReady( idUserInterface &gui ) {
	return gui.GetStateBool( "rendered" );
}
