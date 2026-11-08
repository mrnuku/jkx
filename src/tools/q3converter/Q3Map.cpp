#include "Q3Map.h"
#include "RavenFlags.h"
#include "../../framework/GameDirPolicy.h"

namespace q3converter {
namespace {
static bool SafePath( const char *text ) {
	if ( text == NULL || text[ 0 ] == '\0' ) {
		return false;
	}
	char segment[ 256 ];
	int	 count = 0;
	for ( int i = 0;; ++i ) {
		const char c = text[ i ];
		if ( c == '/' || c == '\0' ) {
			segment[ count ] = '\0';
			if ( !idGameDirPolicy::IsPortableSegment( segment ) ) {
				return false;
			}
			if ( c == '\0' ) {
				return true;
			}
			count = 0;
		} else {
			if ( count == 255 ) {
				return false;
			}
			segment[ count++ ] = c;
		}
		if ( i >= 1023 ) {
			return false;
		}
	}
}

class mapWriter_t {
public:
	mapWriter_t( idFile &destination, const mapSettings_t &options, mapReport_t &result )
		: file( destination ), settings( options ), report( result ) {
	}

	bool Text( const char *text ) {
		if ( report.error != MAP_OK ) {
			return false;
		}
		const size_t length = strlen( text );
		if ( uint64_t( length ) > settings.outputLimit - report.bytesWritten ) {
			report.error = MAP_OUTPUT_LIMIT;
			return false;
		}
		const int written = file.Write( text, int( length ) );
		if ( written > 0 && size_t( written ) <= length ) {
			report.bytesWritten += uint64_t( written );
		}
		if ( written != int( length ) ) {
			report.error = MAP_WRITE_ERROR;
			return false;
		}
		return true;
	}

	bool Integer( int value ) {
		char text[ 32 ];
		idStr::snPrintf( text, sizeof( text ), "%d", value );
		return Text( text );
	}

	bool Scalar( float value ) {
		char text[ 64 ];
		idStr::snPrintf( text, sizeof( text ), "%.9g", double( value ) );
		// Decimal punctuation is part of the map grammar, independent of locale.
		for ( int i = 0; text[ i ] != '\0'; ++i ) {
			if ( text[ i ] == ',' ) {
				text[ i ] = '.';
			}
		}
		return Text( text );
	}

private:
	idFile				&file;
	const mapSettings_t &settings;
	mapReport_t			&report;
};

static bool Poll( const mapSettings_t &settings, mapReport_t &report ) {
	if ( settings.geometry.limits.cancelled != NULL &&
		 settings.geometry.limits.cancelled( settings.geometry.limits.context ) ) {
		report.error		  = MAP_GEOMETRY_ERROR;
		report.geometry.error = GEOMETRY_CANCELLED;
		return false;
	}
	return true;
}

static int FilterMask( const collisionPolicy_t &policy ) {
	return ( policy.blocksPlayers ? 1 : 0 ) | ( policy.blocksActors ? 2 : 0 ) | ( policy.blocksShots ? 4 : 0 ) |
		   ( policy.restrictsBots ? 8 : 0 );
}

static void Material( mapWriter_t &out, const mapSettings_t &settings, int kind ) {
	out.Text( settings.materialPrefix );
	if ( kind == -2 ) {
		out.Text( "/opaque" );
	} else if ( kind == -1 ) {
		out.Text( "/solid_translucent" );
	} else {
		out.Text( "/filtered_" );
		out.Integer( kind );
	}
}
} // namespace

bool WriteCollisionMap( const bspView_t &bsp, int modelIndex, idFile &file, const mapSettings_t &settings,
						mapReport_t &report ) {
	report = mapReport_t( );
	bspModel_t model;
	if ( !bsp.ReadModel( modelIndex, model ) || !SafePath( settings.materialPrefix ) ||
		 ( settings.renderModel != NULL && !SafePath( settings.renderModel ) ) ) {
		report.error = MAP_BAD_INPUT;
		return false;
	}
	if ( !Poll( settings, report ) ) {
		return false;
	}
	const size_t overhead = 4096;
	if ( settings.geometry.limits.memoryLimit < overhead + uint64_t( bsp.FileBytes( ) ) ) {
		report.error		  = MAP_GEOMETRY_ERROR;
		report.geometry.error = GEOMETRY_MEMORY_LIMIT;
		return false;
	}
	mapWriter_t out( file, settings, report );
	out.Text( "Version 3\n{\n\"classname\" \"worldspawn\"\n\"q3_source_model\" \"" );
	out.Integer( modelIndex );
	out.Text( "\"\n" );
	collisionHull_t hull;
	for ( int i = 0; i < model.brushCount; ++i ) {
		geometrySettings_t geometry = settings.geometry;
		geometry.limits.memoryLimit -= overhead;
		geometry.limits.maximumReferences -= report.references;
		if ( !DecodeBrush( bsp, model.firstBrush + i, geometry, hull, report.geometry ) ) {
			report.error = MAP_GEOMETRY_ERROR;
			return false;
		}
		report.references += report.geometry.referencesProcessed;
		if ( report.geometry.requiredBytes + overhead > report.peakMemoryBytes ) {
			report.peakMemoryBytes = report.geometry.requiredBytes + overhead;
		}
		out.Text( "// source brush " );
		out.Integer( hull.sourceBrush );
		out.Text( "\n" );
		if ( hull.areaPortal ) {
			++report.sourceAreaPortals;
			out.Text( "// source area portal: native portal reconstruction pending\n" );
			continue;
		}
		const int mask = FilterMask( hull.policy );
		if ( mask == 0 ) {
			++report.nonCollisionBrushes;
			out.Text( "// non-collision source brush: no blocking proxy\n" );
			continue;
		}
		if ( hull.sides.Num( ) < 4 ) {
			report.error = MAP_BAD_INPUT;
			return false;
		}
		const bool solid = ( hull.shader.contents & raven::CONTENTS_SOLID ) != 0;
		const int  kind	 = hull.policy.occludes ? -2 : solid ? -1 : mask;
		out.Text( "{\nbrushDef3\n{\n" );
		for ( int sideIndex = 0; sideIndex < hull.sides.Num( ); ++sideIndex ) {
			if ( !Poll( settings, report ) ) {
				return false;
			}
			const bspPlane_t &plane = hull.sides[ sideIndex ].plane;
			out.Text( "( " );
			for ( int axis = 0; axis < 3; ++axis ) {
				out.Scalar( plane.normal[ axis ] );
				out.Text( " " );
			}
			out.Scalar( -plane.distance );
			out.Text( " ) ( ( 0.015625 0 0 ) ( 0 0.015625 0 ) ) \"" );
			Material( out, settings, kind );
			out.Text( "\"\n" );
			if ( report.error != MAP_OK ) {
				return false;
			}
		}
		out.Text( "}\n}\n" );
		++report.brushes;
		if ( kind == -2 ) {
			++report.opaqueBrushes;
		} else if ( kind == -1 ) {
			++report.nonOpaqueBrushes;
		} else {
			++report.filteredBrushes;
		}
	}
	out.Text( "}\n" );
	if ( settings.renderModel != NULL ) {
		out.Text(
			"{\n\"classname\" \"func_static\"\n\"name\" \"q3_source_world\"\n\"origin\" \"0 0 0\"\n\"model\" \"" );
		out.Text( settings.renderModel );
		out.Text( "\"\n}\n" );
	}
	return report.error == MAP_OK;
}

bool WriteCollisionMaterials( idFile &file, const mapSettings_t &settings, mapReport_t &report ) {
	report = mapReport_t( );
	if ( !SafePath( settings.materialPrefix ) ) {
		report.error = MAP_BAD_INPUT;
		return false;
	}
	if ( settings.geometry.limits.memoryLimit < 4096 ) {
		report.error		  = MAP_GEOMETRY_ERROR;
		report.geometry.error = GEOMETRY_MEMORY_LIMIT;
		return false;
	}
	report.peakMemoryBytes = 4096;
	mapWriter_t out( file, settings, report );
	for ( int kind = -2; kind < 16; ++kind ) {
		if ( !Poll( settings, report ) ) {
			return false;
		}
		Material( out, settings, kind );
		out.Text( "\n{\nnoShadows\n" );
		if ( kind == -2 ) {
			out.Text( "forceOpaque\n" );
		} else {
			out.Text( "translucent\n" );
			if ( kind >= 0 ) {
				out.Text( "nonsolid\n" );
				if ( kind & 1 ) {
					out.Text( "playerclip\n" );
				}
				if ( kind & 2 ) {
					out.Text( "monsterclip\n" );
				}
				if ( kind & 4 ) {
					out.Text( "projectileclip\nshotclip\n" );
				}
				if ( kind & 8 ) {
					out.Text( "aassolid\n" );
				}
			}
		}
		out.Text( "}\n" );
	}
	return report.error == MAP_OK;
}
} // namespace q3converter
