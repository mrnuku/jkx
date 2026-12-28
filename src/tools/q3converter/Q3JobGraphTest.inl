// Copyright (C) 2026 JKX
static bool TestJobGraph( ) {
	idList<int> ordered;
	jobGraph_t	graph;
	if ( !graph.Resolve( ordered ) || ordered.Num( ) || graph.Add( "a.def", "", "model", 0 ) ||
		 graph.Add( "a.def", "a.glm", "model", 3 ) || graph.Require( "missing.def", "a.def" ) ||
		 !graph.Add( "a.def", "a.glm", "model", 2 ) || !graph.Add( "a.def", "a.glm", "model", 2 ) ||
		 graph.Add( "A.def", "a.glm", "model", 2 ) || graph.Add( "a.def", "b.glm", "model", 2 ) ||
		 graph.Add( "a.def", "a.glm", "texture", 2 ) || graph.Add( "a.def", "a.glm", "model", 1 ) || !*graph.Error( ) ||
		 graph.Count( ) != 1 ) {
		return false;
	}
	if ( !graph.Require( "a.def", "art/b.tga" ) || !graph.Require( "a.def", "ART\\B.TGA" ) ||
		 graph.Job( 0 ).dependencies.Num( ) != 1 || graph.Resolve( ordered ) || ordered.Num( ) || !*graph.Error( ) ||
		 !graph.Add( "art/b.tga", "b.jpg", "texture", 1 ) || !graph.Add( "c.def", "c.dat", "setup", 0 ) ||
		 !graph.Add( "d.def", "d.dat", "setup", 0 ) || !graph.Require( "c.def", "d.def" ) ||
		 !graph.Require( "art/b.tga", "d.def" ) || !graph.Resolve( ordered ) || *graph.Error( ) ||
		 ordered.Num( ) != 4 || ordered[ 0 ] != 3 || ordered[ 1 ] != 2 || ordered[ 2 ] != 1 || ordered[ 3 ] != 0 ) {
		return false;
	}
	if ( !graph.Require( "d.def", "art/b.tga" ) || graph.Resolve( ordered ) || ordered.Num( ) || !*graph.Error( ) ) {
		return false;
	}

	// A full-size chain must not depend on the platform's C++ stack size.
	// Insert dependents before producers and close a cycle only after the
	// successful resolution, checking that a failure clears the old order.
	jobGraph_t	  chain;
	constexpr int length = 50000;
	for ( int i = 0; i < length; ++i ) {
		const idStr output = va( "models/job%d.def", i );
		if ( !chain.Add( output, "source.dat", "model", 1 ) ||
			 ( i && !chain.Require( chain.Job( i - 1 ).output, output ) ) ) {
			return false;
		}
	}
	if ( !chain.Resolve( ordered ) || ordered.Num( ) != length ) {
		return false;
	}
	for ( int i = 0; i < length; ++i ) {
		if ( ordered[ i ] != length - i - 1 ) {
			return false;
		}
	}
	return chain.Require( chain.Job( length - 1 ).output, chain.Job( 0 ).output ) && !chain.Resolve( ordered ) &&
		   !ordered.Num( ) && *chain.Error( );
}
