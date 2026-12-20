// Particle, light and sound subset used by the stock fire, steam and
// falling-dust runners. A pair of vectors retains the authored component
// order, including reversed ranges such as the dust's downward gravity.
struct runnerStage_t {
	float count[ 2 ]		= { 1, 1 };
	float life[ 2 ]			= { 50, 50 };
	float delay[ 2 ]		= { };
	float origin[ 6 ]		= { };
	float velocity[ 6 ]		= { };
	float acceleration[ 6 ] = { };
	float gravity[ 2 ]		= { };
	float rotation[ 2 ]		= { };
	float size[ 2 ]			= { 1, 1 };
	float sizeEnd[ 2 ]		= { 1, 1 };
	float tint[ 6 ]			= { 1, 1, 1, 1, 1, 1 };
	float tintEnd[ 6 ]		= { 1, 1, 1, 1, 1, 1 };
	float fade[ 2 ]			= { 1, 1 };
	float fadeEnd[ 2 ]		= { 1, 1 };
	float cull				= 0;
	bool  alpha				= false;
	bool  light				= false;
	bool  sound				= false;
	idStr refs[ 3 ];
	int	  refCount = 0;
};

static bool RunnerRange( idLexer &lex, float *values, int components ) {
	idToken token;
	int		n = 0;
	while ( lex.ReadTokenOnLine( &token ) ) {
		const bool negative = token == "-";
		if ( n >= 2 * components || ( negative && !lex.ReadTokenOnLine( &token ) ) || token.type != TT_NUMBER ) {
			return false;
		}
		const float v = token.GetFloatValue( );
		if ( !( v >= 0.0f && v <= 1000000.0f ) ) {
			return false;
		}
		values[ n++ ] = negative ? -v : v;
	}
	if ( n == components ) {
		memcpy( values + components, values, components * sizeof( float ) );
	}
	return n == components || n == 2 * components;
}

static bool RunnerEnvelope( idLexer &lex, float *start, float *end, int components ) {
	if ( !lex.ExpectTokenString( "{" ) ) {
		return false;
	}
	bool	hasEnd = false;
	idToken key;
	while ( lex.ReadToken( &key ) ) {
		if ( key == "}" ) {
			if ( !hasEnd ) {
				memcpy( end, start, 2 * components * sizeof( float ) );
			}
			return true;
		}
		if ( !key.Icmp( "parm" ) || !key.Icmp( "flags" ) ) {
			lex.SkipRestOfLine( );
			continue;
		}
		const bool last = !key.Icmp( "end" );
		if ( ( !last && key.Icmp( "start" ) ) || !RunnerRange( lex, last ? end : start, components ) ) {
			return false;
		}
		hasEnd |= last;
	}
	return false;
}

static bool ReadRunnerStage( idLexer &lex, runnerStage_t &stage ) {
	if ( !lex.ExpectTokenString( "{" ) ) {
		return false;
	}
	idToken key;
	while ( lex.ReadToken( &key ) ) {
		if ( key == "}" ) {
			return ( stage.light || stage.refCount > 0 ) && stage.count[ 0 ] >= 0 && stage.count[ 1 ] >= 0 &&
				   stage.count[ 0 ] <= 1024 && stage.count[ 1 ] <= 1024 && stage.life[ 0 ] > 0 && stage.life[ 1 ] > 0;
		}
		if ( !key.Icmp( "name" ) || !key.Icmp( "spawnFlags" ) || !key.Icmp( "rotationDelta" ) ) {
			lex.SkipRestOfLine( );
		} else if ( !key.Icmp( "flags" ) ) {
			idToken flag;
			while ( lex.ReadTokenOnLine( &flag ) ) {
				stage.alpha |= !flag.Icmp( "useAlpha" );
			}
		} else if ( !key.Icmp( "shader" ) || !key.Icmp( "shaders" ) || !key.Icmp( "sounds" ) ) {
			if ( stage.light || stage.sound != ( !key.Icmp( "sounds" ) ) || !lex.ExpectTokenString( "[" ) ) {
				return false;
			}
			idToken path;
			while ( lex.ReadToken( &path ) && path != "]" ) {
				char checked[ 512 ];
				if ( stage.refCount >= 3 || !archiveView_t::Normalize( path, checked ) ) {
					return false;
				}
				stage.refs[ stage.refCount++ ] = path;
			}
			if ( path != "]" ) {
				return false;
			}
		} else if ( !key.Icmp( "rgb" ) ) {
			if ( !RunnerEnvelope( lex, stage.tint, stage.tintEnd, 3 ) ) {
				return false;
			}
		} else if ( !key.Icmp( "size" ) ) {
			if ( !RunnerEnvelope( lex, stage.size, stage.sizeEnd, 1 ) ) {
				return false;
			}
		} else if ( !key.Icmp( "alpha" ) ) {
			if ( !RunnerEnvelope( lex, stage.fade, stage.fadeEnd, 1 ) ) {
				return false;
			}
		} else {
			float cull[ 2 ] = { };

			struct range_t {
				const char *key;
				float	   *values;
				int			components;
			};

			const range_t ranges[] = { { "count", stage.count, 1 },
									   { "life", stage.life, 1 },
									   { "delay", stage.delay, 1 },
									   { "origin", stage.origin, 3 },
									   { "velocity", stage.velocity, 3 },
									   { "vel", stage.velocity, 3 },
									   { "acceleration", stage.acceleration, 3 },
									   { "gravity", stage.gravity, 1 },
									   { "rotation", stage.rotation, 1 },
									   { "cullrange", cull, 1 } };
			bool		  found	   = false;
			for ( const range_t &range : ranges ) {
				if ( !key.Icmp( range.key ) ) {
					if ( !RunnerRange( lex, range.values, range.components ) ) {
						return false;
					}
					if ( range.values == cull ) {
						stage.cull = cull[ 0 ];
					}
					found = true;
					break;
				}
			}
			if ( !found ) {
				return false;
			}
		}
	}
	return false;
}

static bool ReadRunnerGraph( assetSet_t &assets, const char *member, runnerStage_t *stages, int &num, uint64_t &work ) {
	num = 0;
	assetReference_t source;
	idList<byte>	 bytes;
	if ( !stages || !assets.Find( member, source ) || !assets.Read( source, bytes, 64u * 1024u ) ||
		 assets.Diagnostic( ).references + uint64_t( bytes.Num( ) ) > work ) {
		return false;
	}
	work -= assets.Diagnostic( ).references + uint64_t( bytes.Num( ) );
	bytes.Append( 0 );
	idLexer lex( LEXFL_ALLOWPATHNAMES | LEXFL_NOFATALERRORS );
	if ( !lex.LoadMemory( reinterpret_cast<const char *>( bytes.Ptr( ) ), bytes.Num( ) - 1, source.name ) ) {
		return false;
	}
	int		count = 0;
	idToken type;
	while ( lex.ReadToken( &type ) ) {
		if ( !type.Icmp( "repeatDelay" ) ) {
			lex.SkipRestOfLine( );
			continue;
		}
		if ( count >= 6 ) {
			return false;
		}
		runnerStage_t stage;
		stage.light = !type.Icmp( "light" );
		stage.sound = !type.Icmp( "sound" );
		if ( ( !stage.light && !stage.sound && type.Icmp( "particle" ) ) || !ReadRunnerStage( lex, stage ) ) {
			return false;
		}
		stages[ count++ ] = stage;
	}
	if ( lex.HadError( ) || !count ) {
		return false;
	}
	num = count;
	return true;
}
