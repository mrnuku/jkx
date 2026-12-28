// Copyright (C) 2026 JKX
// Operate on the exact Version 3 stream. Round-tripping through idMapFile
// would lose provenance comments and reformat untouched texture projections.
namespace brushRules {
static const int lexerFlags = LEXFL_NOSTRINGESCAPECHARS | LEXFL_NOSTRINGCONCAT | LEXFL_NOFATALERRORS;

struct face_t {
	idPlane plane;
	idStr	material;
	int		start;
	int		planeEnd;
	int		materialStart;
	int		materialEnd;
	int		end;
	bool	removed = false;
};

struct primitive_t {
	int start;
	int end;
	int annotation;
	int source = -1;

	// Skipped collision proxies also leave a source comment. Only the
	// annotation immediately preceding this primitive can identify it.
	void Identify( const char *map, int whiteStart ) {
		int last = start;
		while ( last > whiteStart && map[ last - 1 ] <= ' ' ) {
			--last;
		}
		annotation = last;
		while ( annotation > whiteStart && map[ annotation - 1 ] != '\n' ) {
			--annotation;
		}
		static const char prefix[] = "// source brush ";
		if ( last - annotation < static_cast<int>( sizeof( prefix ) ) ||
			 idStr::Cmpn( map + annotation, prefix, sizeof( prefix ) - 1 ) ) {
			return;
		}
		int index = 0;
		for ( int i = annotation + sizeof( prefix ) - 1; i < last; ++i ) {
			if ( !idStr::CharIsNumeric( map[ i ] ) || index > ( idMath::INT_MAX - ( map[ i ] - '0' ) ) / 10 ) {
				return;
			}
			index = index * 10 + map[ i ] - '0';
		}
		source = index;
	}
};

static bool Numbers( const idStr &text, float *values, int count ) {
	// Plane replacements retain their authored decimal spelling. Reject
	// comments and other lexer syntax that would escape into the map.
	for ( int i = 0; i < text.Length( ); ++i ) {
		if ( !idStr::CharIsNumeric( text[ i ] ) && !strchr( " \t.-+eE", text[ i ] ) ) {
			return false;
		}
	}
	idLexer parser( lexerFlags );
	if ( !parser.LoadMemory( text, text.Length( ), "brush parameter" ) ) {
		return false;
	}
	for ( int i = 0; i < count; ++i ) {
		bool error;
		values[ i ] = parser.ParseFloat( &error );
		if ( error || FLOAT_IS_NAN( values[ i ] ) ) {
			return false;
		}
	}
	idToken extra;
	return !parser.ReadToken( &extra ) && !parser.HadError( );
}

static bool Bounds( const idList<face_t> &sides, idBounds &bounds ) {
	bounds.Clear( );
	int polygons = 0;
	for ( int i = 0; i < sides.Num( ); ++i ) {
		if ( sides[ i ].removed ) {
			continue;
		}
		idWinding winding( sides[ i ].plane );
		for ( int j = 0; j < sides.Num( ); ++j ) {
			if ( j != i && !sides[ j ].removed && !winding.ClipInPlace( -sides[ j ].plane, 0.0f ) ) {
				break;
			}
		}
		if ( winding.GetNumPoints( ) < 3 ) {
			continue;
		}
		if ( winding.IsHuge( ) ) {
			return false;
		}
		idBounds polygon;
		winding.GetBounds( polygon );
		bounds.AddBounds( polygon );
		++polygons;
	}
	return polygons >= 4 && bounds.GetVolume( ) > 0;
}

struct selector_t {
	idStr	 owner;
	idStr	 classname;
	idStr	 material;
	int		 source	   = -1;
	int		 index	   = -1;
	int		 count	   = -1;
	bool	 hasBounds = false;
	bool	 hasPlane  = false;
	idBounds bounds;
	idPlane	 plane;
	float	 tolerance = 0;

	bool Parse( const mapRule_t &rule, const idDict &dict ) {
		for ( int i = 0; i < dict.GetNumKeyVals( ); ++i ) {
			const idKeyValue *entry = dict.GetKeyVal( i );
			const idStr		 &key	= entry->GetKey( );
			const idStr		 &value = entry->GetValue( );
			if ( value.IsEmpty( ) ) {
				return rule.Error( va( "empty %s", key.c_str( ) ) );
			}
			if ( !key.Icmp( "owner" ) ) {
				owner = value;
			} else if ( !key.Icmp( "classname" ) ) {
				classname = value;
			} else if ( !key.Icmp( "material" ) ) {
				material = value;
			} else if ( !key.Icmp( "bounds" ) ) {
				float v[ 6 ];
				if ( !Numbers( value, v, 6 ) ) {
					return rule.Error( "bounds require six finite numbers" );
				}
				bounds = idBounds( idVec3( v[ 0 ], v[ 1 ], v[ 2 ] ), idVec3( v[ 3 ], v[ 4 ], v[ 5 ] ) );
				if ( bounds.GetVolume( ) <= 0 ) {
					return rule.Error( "empty bounds" );
				}
				hasBounds = true;
			} else if ( !key.Icmp( "plane" ) ) {
				if ( !Numbers( value, plane.ToFloatPtr( ), 4 ) ) {
					return rule.Error( "plane requires four finite numbers" );
				}
				hasPlane = true;
			} else if ( !key.Icmp( "tolerance" ) ) {
				if ( !Numbers( value, &tolerance, 1 ) || tolerance < 0 ) {
					return rule.Error( "invalid tolerance" );
				}
			} else {
				const int number = dict.GetInt( key );
				if ( number < 0 || value != va( "%d", number ) ) {
					return rule.Error( va( "expected nonnegative integer for %s", key.c_str( ) ) );
				}
				if ( !key.Icmp( "sourceBrush" ) ) {
					source = number;
				} else if ( !key.Icmp( "faces" ) ) {
					count = number;
				} else if ( !key.Icmp( "index" ) && rule.kind == "face" ) {
					index = number;
				} else {
					return rule.Error( va( "unknown selector %s", key.c_str( ) ) );
				}
			}
		}
		return !dict.FindKey( "tolerance" ) || hasPlane || hasBounds || rule.Error( "tolerance needs plane or bounds" );
	}

	bool OwnerMatches( const idStr &name, const idStr &type, int brush ) const {
		return ( owner.IsEmpty( ) || owner == name ) && ( classname.IsEmpty( ) || classname == type ) &&
			   ( source < 0 || source == brush );
	}

	bool FaceMatches( int side, const face_t &face ) const {
		return ( index < 0 || index == side ) && ( material.IsEmpty( ) || material == face.material ) &&
			   ( !hasPlane || plane.Compare( face.plane, tolerance ) );
	}

	bool Matches( const idList<face_t> &sides, const idBounds &actual, int side ) const {
		if ( ( count >= 0 && count != sides.Num( ) ) || ( hasBounds && !bounds.Compare( actual, tolerance ) ) ) {
			return false;
		}
		if ( side >= 0 ) {
			return FaceMatches( side, sides[ side ] );
		}
		for ( int i = 0; i < sides.Num( ); ++i ) {
			if ( FaceMatches( i, sides[ i ] ) ) {
				return true;
			}
		}
		return false;
	}
};

static bool ReadSides( const idStr &map, const primitive_t &brush, idList<face_t> &sides ) {
	idLexer	  parser( lexerFlags );
	const int start = brush.start;
	if ( !parser.LoadMemory( map.c_str( ) + start, brush.end - start, "brushDef3" ) ||
		 !parser.ExpectTokenString( "{" ) || !parser.ExpectTokenString( "brushDef3" ) ||
		 !parser.ExpectTokenString( "{" ) ) {
		return false;
	}
	idToken token;
	while ( parser.ReadToken( &token ) ) {
		if ( token == "}" ) {
			return parser.ExpectTokenString( "}" ) && !parser.HadError( ) && sides.Num( ) >= 4;
		}
		if ( token.type == TT_STRING ) {
			if ( !parser.ExpectTokenType( TT_STRING, 0, &token ) ) {
				return false;
			}
			continue;
		}
		if ( token != "(" || sides.Num( ) >= 512 ) {
			return false;
		}
		face_t &face = sides.Alloc( );
		face.start	 = start + parser.GetLastWhiteSpaceEnd( );
		parser.UnreadToken( &token );
		if ( !parser.Parse1DMatrix( 4, face.plane.ToFloatPtr( ) ) ) {
			return false;
		}
		face.planeEnd = start + parser.GetFileOffset( );
		float projection[ 6 ];
		if ( !parser.Parse2DMatrix( 2, 3, projection ) || !parser.ExpectTokenType( TT_STRING, 0, &token ) ) {
			return false;
		}
		face.material	   = token;
		face.materialStart = start + parser.GetLastWhiteSpaceEnd( );
		face.materialEnd   = start + parser.GetFileOffset( );
		face.end		   = face.materialEnd;
		// NetRadiant can append the three legacy surface flags.
		for ( int i = 0; i < 3 && parser.ReadTokenOnLine( &token ); ++i ) {
			if ( token.type != TT_NUMBER ) {
				parser.UnreadToken( &token );
				break;
			}
			face.end = start + parser.GetFileOffset( );
		}
	}
	return false;
}

struct operation_t {
	const mapRule_t &rule;
	const idStr		&map;
	selector_t		 match;
	selector_t		 guard;
	idStr			 material;
	idStr			 equation;
	idPlane			 plane;
	idStr			 output;
	int				 next	 = 0;
	int				 matches = 0;

	operation_t( const mapRule_t &input, const idStr &source ) : rule( input ), map( source ) {
	}

	bool Prepare( ) {
		if ( !match.Parse( rule, rule.match ) || !guard.Parse( rule, rule.require ) ) {
			return false;
		}
		if ( !rule.set.GetNumKeyVals( ) ) {
			return true;
		}
		if ( rule.remove ) {
			return rule.Error( "remove cannot also set brush properties" );
		}
		material = rule.set.GetString( "material" );
		equation = rule.set.GetString( "plane" );
		if ( rule.set.GetNumKeyVals( ) != int( !material.IsEmpty( ) ) + int( !equation.IsEmpty( ) ) ) {
			return rule.Error( "expected nonempty material or plane" );
		}
		if ( !equation.IsEmpty( ) && ( rule.kind != "face" || !Numbers( equation, plane.ToFloatPtr( ), 4 ) ||
									   idMath::Fabs( plane.Normal( ).LengthSqr( ) - 1.0f ) > 0.0001f ||
									   idMath::Fabs( plane[ 3 ] ) > MAX_WORLD_SIZE ) ) {
			return rule.Error( "a replacement plane requires a face and a finite unit normal" );
		}
		if ( material[ 0 ] == '/' || material.Find( ".." ) >= 0 ) {
			return rule.Error( "unsafe material name" );
		}
		for ( int i = 0; i < material.Length( ); ++i ) {
			if ( material[ i ] <= ' ' || material[ i ] == '"' || material[ i ] == '\\' || material[ i ] == ':' ) {
				return rule.Error( "invalid material name" );
			}
		}
		return true;
	}

	void Replace( int first, int last, const char *text ) {
		output.Append( map.c_str( ) + next, first - next );
		output += text;
		next = last;
	}

	bool Process( const idStr &owner, const idStr &classname, const primitive_t &brush, int ordinal ) {
		if ( !match.OwnerMatches( owner, classname, brush.source ) ) {
			return true;
		}
		const idStr	   identity = va( "brush/%s/%s%d", owner.c_str( ), brush.source >= 0 ? "source" : "primitive",
									  brush.source >= 0 ? brush.source : ordinal );
		idList<face_t> sides;
		if ( !ReadSides( map, brush, sides ) ) {
			return rule.Error( va( "invalid brushDef3 at %s", identity.c_str( ) ) );
		}
		idBounds bounds;
		if ( ( match.hasBounds || guard.hasBounds ) && !Bounds( sides, bounds ) ) {
			return rule.Error( va( "invalid hull at %s", identity.c_str( ) ) );
		}
		const bool whole	   = rule.kind == "brush";
		bool	   changedHull = false;
		for ( int side = whole ? -1 : 0; side < ( whole ? 0 : sides.Num( ) ); ++side ) {
			if ( !match.Matches( sides, bounds, side ) ) {
				continue;
			}
			if ( !guard.OwnerMatches( owner, classname, brush.source ) || !guard.Matches( sides, bounds, side ) ) {
				idStr details =
					va( "guard failed at %s (%s, %d faces)", identity.c_str( ), classname.c_str( ), sides.Num( ) );
				if ( side >= 0 ) {
					details += va( " face %d %s plane (%s)", side, sides[ side ].material.c_str( ),
								   sides[ side ].plane.ToString( 7 ) );
				}
				if ( guard.hasBounds ) {
					details += va( " bounds (%s %s)", bounds[ 0 ].ToString( 7 ), bounds[ 1 ].ToString( 7 ) );
				}
				details += ", expected";
				for ( int i = 0; i < rule.require.GetNumKeyVals( ); ++i ) {
					const idKeyValue *entry = rule.require.GetKeyVal( i );
					details += " " + entry->GetKey( ) + "=" + entry->GetValue( );
				}
				return rule.Error( details );
			}
			++matches;
			if ( whole && rule.remove ) {
				if ( !rule.Claim( identity ) ) {
					return false;
				}
				Replace( brush.source >= 0 ? brush.annotation : brush.start, brush.end, "" );
				return true;
			}
			const int first = whole ? 0 : side;
			const int last	= whole ? sides.Num( ) : side + 1;
			for ( int i = first; i < last; ++i ) {
				face_t &face = sides[ i ];
				if ( rule.remove ) {
					if ( !rule.Claim( va( "%s/%d", identity.c_str( ), i ) ) ) {
						return false;
					}
					face.removed = true;
					changedHull	 = true;
					Replace( face.start, face.end, "" );
					continue;
				}
				if ( !equation.IsEmpty( ) ) {
					if ( !rule.Claim( va( "%s/%d/plane", identity.c_str( ), i ) ) ) {
						return false;
					}
					face.plane	= plane;
					changedHull = true;
					Replace( face.start, face.planeEnd, va( "( %s )", equation.c_str( ) ) );
				}
				if ( !material.IsEmpty( ) ) {
					if ( !rule.Claim( va( "%s/%d/material", identity.c_str( ), i ) ) ) {
						return false;
					}
					Replace( face.materialStart, face.materialEnd, va( "\"%s\"", material.c_str( ) ) );
				}
			}
		}
		return !changedHull || Bounds( sides, bounds ) ||
			   rule.Error( va( "edit opens or collapses %s", identity.c_str( ) ) );
	}

	bool Entity( idLexer &parser ) {
		idStr				owner;
		idStr				classname;
		idList<primitive_t> brushes;
		idToken				token;
		while ( parser.ReadToken( &token ) ) {
			if ( token.type == TT_PUNCTUATION && token == "}" ) {
				if ( owner.IsEmpty( ) ) {
					owner = classname;
				}
				for ( int i = 0; i < brushes.Num( ); ++i ) {
					if ( !Process( owner, classname, brushes[ i ], i ) ) {
						return false;
					}
				}
				return true;
			}
			if ( token.type == TT_PUNCTUATION && token == "{" ) {
				primitive_t part;
				part.start = parser.GetLastWhiteSpaceEnd( );
				part.Identify( map.c_str( ), parser.GetLastWhiteSpaceStart( ) );
				const bool brush = parser.CheckTokenString( "brushDef3" );
				if ( !parser.SkipBracedSection( false ) ) {
					return rule.Error( "unterminated primitive" );
				}
				if ( brush ) {
					part.end = parser.GetFileOffset( );
					brushes.Append( part );
				}
				continue;
			}
			idToken value;
			if ( token.type != TT_STRING || !parser.ExpectTokenType( TT_STRING, 0, &value ) ) {
				return rule.Error( "invalid entity field" );
			}
			if ( !token.Icmp( "name" ) ) {
				owner = value;
			} else if ( !token.Icmp( "classname" ) ) {
				classname = value;
			}
		}
		return rule.Error( "unterminated entity" );
	}
};
} // namespace brushRules

static bool ApplyBrushRule( const mapRule_t &rule, idStr &map ) {
	brushRules::operation_t op( rule, map );
	if ( !op.Prepare( ) ) {
		return false;
	}
	idLexer parser( brushRules::lexerFlags );
	if ( !parser.LoadMemory( map, map.Length( ), rule.file ) || !parser.ExpectTokenString( "Version" ) ||
		 !parser.ExpectTokenString( "3" ) ) {
		return rule.Error( "expected Version 3 map" );
	}
	idToken token;
	while ( parser.ReadToken( &token ) ) {
		if ( token.type != TT_PUNCTUATION || token != "{" ) {
			return rule.Error( "expected entity" );
		}
		if ( !op.Entity( parser ) ) {
			return false;
		}
	}
	if ( parser.HadError( ) ) {
		return rule.Error( "failed to read map" );
	}
	if ( op.matches != rule.expect && !( rule.optional && !op.matches ) ) {
		return rule.Error( va( "expected %d %s matches, found %d", rule.expect, rule.kind.c_str( ), op.matches ) );
	}
	if ( op.next > 0 ) {
		op.output.Append( map.c_str( ) + op.next, map.Length( ) - op.next );
		map = op.output;
	}
	return true;
}

static bool TestBrushRules( ) {
	const idStr source = "Version 3\n{\n\"classname\" \"worldspawn\"\n// source brush 8\n"
						 "// source brush 42\r\n{\nbrushDef3\n{\n"
						 "( 1 0 0 -8 ) ( ( 1 0 0 ) ( 0 1 0 ) ) \"stone\" 0 0 0\n"
						 "( -1 0 0 -8 ) ( ( 1 0 0 ) ( 0 1 0 ) ) \"stone\"\n"
						 "( 0 1 0 -8 ) ( ( 1 0 0 ) ( 0 1 0 ) ) \"stone\"\n"
						 "( 0 -1 0 -8 ) ( ( 1 0 0 ) ( 0 1 0 ) ) \"stone\"\n"
						 "( 0 0 1 -8 ) ( ( 1 0 0 ) ( 0 1 0 ) ) \"stone\"\n"
						 "( 0 0 -1 -8 ) ( ( 1 0 0 ) ( 0 1 0 ) ) \"stone\"\n"
						 "}\n}\n// untouched\n}\n";
	mapRule_t	rule;
	rule.file = "brush fixture";
	rule.kind = "face";
	rule.match.Set( "owner", "worldspawn" );
	rule.match.Set( "sourceBrush", "42" );
	rule.match.Set( "index", "0" );
	rule.require.Set( "material", "stone" );
	rule.require.Set( "plane", "1 0 0 -8.001" );
	rule.require.Set( "bounds", "-8 -8 -8 8 8 8" );
	rule.require.Set( "tolerance", "0.002" );
	rule.set.Set( "material", "metal" );
	rule.set.Set( "plane", "1 0 0 -9" );
	idStr result   = source;
	idStr expected = source;
	expected.Replace( "( 1 0 0 -8 )", "( 1 0 0 -9 )" );
	expected.Replace( "\"stone\" 0 0 0", "\"metal\" 0 0 0" );
	if ( !ApplyBrushRule( rule, result ) || result != expected ) {
		return false;
	}
	rule.optional = true;
	if ( ApplyBrushRule( rule, result ) || result != expected ) {
		return false;
	}
	result = source;
	rule.match.Set( "sourceBrush", "8" );
	if ( !ApplyBrushRule( rule, result ) || result != source ) {
		return false;
	}
	rule.optional = false;
	rule.match.Set( "sourceBrush", "42" );
	rule.set.Clear( );
	rule.remove = true;
	if ( ApplyBrushRule( rule, result ) || result != source ) {
		return false;
	}
	rule.kind = "brush";
	rule.match.Delete( "index" );
	return ApplyBrushRule( rule, result ) &&
		   result == "Version 3\n{\n\"classname\" \"worldspawn\"\n// source brush 8\n\n// untouched\n}\n";
}
