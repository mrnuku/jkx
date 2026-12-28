// Copyright (C) 2026 JKX
static void TestIcarusSecurityKey( ) {
	unsigned char	  bytes[ 256 ] = { 'I', 'B', 'I', 0, 0xc3, 0xf5, 0xc8, 0x3f };
	int				  offset	   = 8;
	const char *const names[]	   = { "CargoPad", "none" };
	for ( const char *name : names ) {
		offset = AddIcarusLoopFixtureBlock( bytes, offset, 26, 2 );
		offset = AddCameraFixtureText( bytes, offset, "SET_SECURITY_KEY" );
		offset = AddCameraFixtureText( bytes, offset, name );
	}
	icarusView_t		view;
	icarusTranslation_t result;
	testFile_t			file;
	Check( view.Open( bytes, offset, bspSettings_t( ), true ) && WriteIcarusScript( view, "keys", &file, result ),
		   "Academy SET_SECURITY_KEY failed" );
	file.bytes.Append( 0 );
	const char *commands = reinterpret_cast<const char *>( file.bytes.Ptr( ) );
	const char *give	 = strstr( commands, "owner.jkxSecurityKey( \"CargoPad\" );" );
	Check( give && strstr( give, "owner.jkxSecurityKey( \"none\" );" ), "key grant and removal order" );
	Check( view.Open( bytes, offset ) && !WriteIcarusScript( view, "keys", NULL, result ),
		   "Outcast accepted Academy SET_SECURITY_KEY" );
}
