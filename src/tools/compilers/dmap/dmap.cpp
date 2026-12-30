/*
===========================================================================

Doom 3 GPL Source Code
Copyright (C) 1999-2011 id Software LLC, a ZeniMax Media company. 

This file is part of the Doom 3 GPL Source Code (?Doom 3 Source Code?).  

Doom 3 Source Code is free software: you can redistribute it and/or modify
it under the terms of the GNU General Public License as published by
the Free Software Foundation, either version 3 of the License, or
(at your option) any later version.

Doom 3 Source Code is distributed in the hope that it will be useful,
but WITHOUT ANY WARRANTY; without even the implied warranty of
MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
GNU General Public License for more details.

You should have received a copy of the GNU General Public License
along with Doom 3 Source Code.  If not, see <http://www.gnu.org/licenses/>.

In addition, the Doom 3 Source Code is also subject to certain additional terms. You should have received a copy of these additional terms immediately following the terms and conditions of the GNU General Public License which accompanied the Doom 3 Source Code.  If not, please request a copy in writing from id Software at the address below.

If you have questions concerning this license or the applicable additional terms, you may contact in writing id Software LLC, c/o ZeniMax Media Inc., Suite 120, Rockville, Maryland 20850 USA.

===========================================================================
*/




#include "dmap.h"
#include "../../q3converter/Q3SubmapFiles.h"
#include <cmath>

dmapGlobals_t	dmapGlobals;

static idCVar
	dmap_tracePoints( "dmap_tracePoints", "", CVAR_TOOL,
					  "Report leaf ownership and surface coverage for semicolon-separated x y z world points" );

static bool TraceTriangle( const optimizeGroup_t *group, const idVec3 &point, const char *phase, const idVec3 &a,
						   const idVec3 &b, const idVec3 &c, bool filled ) {
	const idVec3		 vertices[] = { a, b, c };
	const idFixedWinding face( vertices, 3 );
	if ( !face.PointInside( dmapGlobals.mapPlanes[ group->planeNum ].Normal( ), point, ON_EPSILON ) ) {
		return false;
	}
	common->Printf( "  dmap triangle %s (%s) plane=%d material=%s area=%.4f filled=%d vertices=(%s) (%s) (%s)\n", phase,
					point.ToString( 4 ), group->planeNum, group->material ? group->material->GetName( ) : "-",
					face.GetArea( ), filled, a.ToString( 5 ), b.ToString( 5 ), c.ToString( 5 ) );
	return true;
}

// Track geometry by position. Groups merge different brushes, and after
// optimization there is no one-to-one relationship with the input triangles.
static void TraceSurfacePoint( const uEntity_t *world, const idVec3 &point, const char *phase ) {
	common->Printf( "dmap probe %s (%s)\n", phase, point.ToString( 4 ) );
	if ( !world->areas ) {
		for ( const primitive_t *prim = world->primitives; prim; prim = prim->next ) {
			const uBrush_t *brush = prim->brush;
			if ( !brush || !brush->bounds.Expand( ON_EPSILON ).ContainsPoint( point ) ) {
				continue;
			}
			for ( int i = 0; i < brush->numsides; ++i ) {
				const side_t  &side	 = brush->sides[ i ];
				const idPlane &plane = dmapGlobals.mapPlanes[ side.planenum ];
				if ( !side.winding || idMath::Fabs( plane.Distance( point ) ) > ON_EPSILON ||
					 !side.winding->PointInside( plane.Normal( ), point, ON_EPSILON ) ) {
					continue;
				}
				const idWinding *hull = side.visibleHull;
				common->Printf( "  brush %d side=%d plane=%d material=%s winding=%.4f hull=%.4f covered=%d\n",
								brush->brushnum, i, side.planenum, side.material ? side.material->GetName( ) : "-",
								side.winding->GetArea( ), hull ? hull->GetArea( ) : 0.0f,
								hull && hull->PointInside( plane.Normal( ), point, ON_EPSILON ) );
			}
		}
		return;
	}
	int hits = 0;
	for ( int area = 0; area < world->numAreas; ++area ) {
		for ( const optimizeGroup_t *group = world->areas[ area ].groups; group; group = group->nextGroup ) {
			const idPlane &plane = dmapGlobals.mapPlanes[ group->planeNum ];
			if ( idMath::Fabs( plane.Distance( point ) ) > ON_EPSILON ) {
				continue;
			}
			for ( const mapTri_t *tri = group->triList; tri; tri = tri->next ) {
				if ( TraceTriangle( group, point, phase, tri->v[ 0 ].xyz, tri->v[ 1 ].xyz, tri->v[ 2 ].xyz, true ) ) {
					common->Printf( "  area=%d\n", area );
					++hits;
				}
			}
		}
	}
	common->Printf( "  covering triangles=%d\n", hits );
}

static bool NextTracePoint( const char *&cursor, idVec3 &point ) {
	if ( !cursor || !*cursor ) {
		return false;
	}
	if ( sscanf( cursor, "%f %f %f", &point.x, &point.y, &point.z ) != 3 || !std::isfinite( point.x ) ||
		 !std::isfinite( point.y ) || !std::isfinite( point.z ) ) {
		common->Warning( "dmap_tracePoints: expected x y z" );
		return false;
	}
	cursor = strchr( cursor, ';' );
	if ( cursor ) {
		++cursor;
	}
	return true;
}

bool DmapTraceSide( const side_t *side ) {
	if ( dmapGlobals.entityNum != 0 ) {
		return false;
	}
	const char *cursor = dmap_tracePoints.GetString( );
	idVec3		point;
	while ( NextTracePoint( cursor, point ) ) {
		const idPlane &plane = dmapGlobals.mapPlanes[ side->planenum ];
		if ( idMath::Fabs( plane.Distance( point ) ) <= ON_EPSILON &&
			 side->winding->PointInside( plane.Normal( ), point, ON_EPSILON ) ) {
			return true;
		}
	}
	return false;
}

// Probe the intermediate triangulations too. A missing triangle and a
// triangle classified as empty have different causes during edge removal.
void DmapTraceGroup( const optimizeGroup_t *group, const char *phase, const optIsland_t *island ) {
	if ( dmapGlobals.entityNum != 0 ) {
		return;
	}
	const char *cursor = dmap_tracePoints.GetString( );
	idVec3		point;
	while ( NextTracePoint( cursor, point ) ) {
		if ( idMath::Fabs( dmapGlobals.mapPlanes[ group->planeNum ].Distance( point ) ) > ON_EPSILON ) {
			continue;
		}
		if ( island ) {
			for ( const optTri_t *tri = island->tris; tri; tri = tri->next ) {
				TraceTriangle( group, point, phase, tri->v[ 0 ]->v.xyz, tri->v[ 1 ]->v.xyz, tri->v[ 2 ]->v.xyz,
							   tri->filled );
			}
		} else {
			for ( const mapTri_t *tri = group->triList; tri; tri = tri->next ) {
				TraceTriangle( group, point, phase, tri->v[ 0 ].xyz, tri->v[ 1 ].xyz, tri->v[ 2 ].xyz, true );
			}
		}
	}
}

static void TraceWorldSurfaces( const uEntity_t *entity, const char *phase ) {
	if ( dmapGlobals.entityNum != 0 ) {
		return;
	}
	const char *cursor = dmap_tracePoints.GetString( );
	idVec3		point;
	while ( NextTracePoint( cursor, point ) ) {
		TraceSurfacePoint( entity, point, phase );
	}
}

// Inspect the raw leaf before pruning merges solid children. Distinguish a
// brush fragment that marked the leaf opaque from an unreachable air pocket.
static void TraceWorldPoints( node_t *root, const char *phase ) {
	const char *cursor = dmap_tracePoints.GetString( );
	idVec3		point;
	while ( NextTracePoint( cursor, point ) ) {
		node_t *leaf  = root;
		int		depth = 0;
		while ( leaf->planenum != PLANENUM_LEAF ) {
			const float distance = dmapGlobals.mapPlanes[ leaf->planenum ].Distance( point );
			leaf				 = leaf->children[ distance > 0 ? 0 : 1 ];
			++depth;
		}
		common->Printf( "dmap probe %s (%s) depth=%d opaque=%d occupied=%d\n", phase, point.ToString( 4 ), depth,
						leaf->opaque, leaf->occupied );
		for ( uPortal_t *p = leaf->portals; p; ) {
			const int	  side	= p->nodes[ 1 ] == leaf;
			const node_t *other = p->nodes[ side ^ 1 ];
			if ( !other->opaque && p->onnode ) {
				common->Printf( "  open portal plane %d normal %s distance %.5f area %.4f\n", p->onnode->planenum,
								p->plane.Normal( ).ToString( 5 ), p->plane.Distance( point ), p->winding->GetArea( ) );
			}
			p = p->next[ side ];
		}
		for ( uBrush_t *part = leaf->brushlist; part; part = part->next ) {
			const uBrush_t *source = part->original;
			if ( !source || !part->opaque ) {
				continue;
			}
			float outside = 0;
			for ( int i = 0; i < source->numsides; ++i ) {
				const idPlane &plane = dmapGlobals.mapPlanes[ source->sides[ i ].planenum ];
				outside				 = Max( outside, plane.Distance( point ) );
				if ( idMath::Fabs( plane.Distance( point ) ) < 1 ) {
					const side_t &side = source->sides[ i ];
					common->Printf( "  boundary %d plane %d normal %s distance %.5f drawn %d\n", source->brushnum,
									side.planenum, plane.Normal( ).ToString( 5 ), plane.Distance( point ),
									side.material && side.material->IsDrawn( ) );
				}
			}
			common->Printf( "  opaque brush %d maximum outside distance %.6f\n", source->brushnum, outside );
		}
	}
}

// Engine-only collision compiler entry point.
void CM_CompileMapToSavePath( const idMapFile *mapFile );

static thread_local bool dmapWritesToSavePath = false;

const char *DmapCompilerWriteRoot( const char *defaultRoot ) {
	return dmapWritesToSavePath ? "fs_savepath" : defaultRoot;
}

class dmapWriteScope_t {
public:
	explicit dmapWriteScope_t( bool savePath ) : previous( dmapWritesToSavePath ) {
		dmapWritesToSavePath = savePath;
	}

	~dmapWriteScope_t( ) {
		dmapWritesToSavePath = previous;
	}

private:
	bool previous;
};

/*
============
ProcessModel
============
*/
bool ProcessModel( uEntity_t *e, bool floodFill ) {
	bspface_t	*faces;

	// build a bsp tree using all of the sides
	// of all of the structural brushes
	faces = MakeStructuralBspFaceList ( e->primitives );
	e->tree = FaceBSP( faces );

	// create portals at every leaf intersection
	// to allow flood filling
	MakeTreePortals( e->tree );

	// classify the leafs as opaque or areaportal
	FilterBrushesIntoTree( e );

	// see if the bsp is completely enclosed
	if ( floodFill && !dmapGlobals.noFlood ) {
		TraceWorldPoints( e->tree->headnode, "filtered" );
		if ( FloodEntities( e->tree ) ) {
			// set the outside leafs to opaque
			FillOutside( e );
			TraceWorldPoints( e->tree->headnode, "filled" );
		} else {
			common->Printf ( "**********************\n" );
			common->Warning( "******* leaked *******" );
			common->Printf ( "**********************\n" );
			LeakFile( e->tree );
			// bail out here.  If someone really wants to
			// process a map that leaks, they should use
			// -noFlood
			return false;
		}
	}

	// get minimum convex hulls for each visible side
	// this must be done before creating area portals,
	// because the visible hull is used as the portal
	ClipSidesByTree( e );
	TraceWorldSurfaces( e, "clipped" );

	// determine areas before clipping tris into the
	// tree, so tris will never cross area boundaries
	FloodAreas( e );

	// we now have a BSP tree with solid and non-solid leafs marked with areas
	// all primitives will now be clipped into this, throwing away
	// fragments in the solid areas
	PutPrimitivesInAreas( e );
	TraceWorldSurfaces( e, "areas" );

	// now build shadow volumes for the lights and split
	// the optimize lists by the light beam trees
	// so there won't be unneeded overdraw in the static
	// case
	Prelight( e );
	TraceWorldSurfaces( e, "prelight" );

	// optimizing is a superset of fixing tjunctions
	if ( !dmapGlobals.noOptimize ) {
		OptimizeEntity( e );
	} else  if ( !dmapGlobals.noTJunc ) {
		FixEntityTjunctions( e );
	}

	// now fix t junctions across areas
	TraceWorldSurfaces( e, "optimized" );
	FixGlobalTjunctions( e );
	TraceWorldSurfaces( e, "final" );

	return true;
}

/*
============
ProcessModels
============
*/
bool ProcessModels( void ) {
	bool	oldVerbose;
	uEntity_t	*entity;

	oldVerbose = dmapGlobals.verbose;

	for ( dmapGlobals.entityNum = 0 ; dmapGlobals.entityNum < dmapGlobals.num_entities ; dmapGlobals.entityNum++ ) {

		entity = &dmapGlobals.uEntities[dmapGlobals.entityNum];
		if ( !entity->primitives ) {
			continue;
		}

		common->Printf( "############### entity %i ###############\n", dmapGlobals.entityNum );

		// if we leaked, stop without any more processing
		if ( !ProcessModel( entity, (bool)(dmapGlobals.entityNum == 0 ) ) ) {
			return false;
		}

		// we usually don't want to see output for submodels unless
		// something strange is going on
		if ( !dmapGlobals.verboseentities ) {
			dmapGlobals.verbose = false;
		}
	}

	dmapGlobals.verbose = oldVerbose;

	return true;
}

/*
============
DmapHelp
============
*/
void DmapHelp( void ) {
	common->Printf(

		"Usage: dmap [options] mapfile\n"
		"Options:\n"
		"noCurves          = don't process curves\n"
		"noCM              = don't create collision map\n"
		"noAAS             = don't create AAS files\n"
		"savePath          = write text compiler output only under fs_savepath (full maps only)\n"
		"validationNodes   = include single-area nodes for surface audits (requires savePath)\n"

	);
}

/*
============
ResetDmapGlobals
============
*/
void ResetDmapGlobals( void ) {
	dmapGlobals.mapFileBase[0] = '\0';
	dmapGlobals.dmapFile = NULL;
	dmapGlobals.mapPlanes.Clear();
	dmapGlobals.num_entities = 0;
	dmapGlobals.uEntities = NULL;
	dmapGlobals.entityNum = 0;
	dmapGlobals.mapLights.Clear();
	dmapGlobals.verbose = false;
	dmapGlobals.glview = false;
	dmapGlobals.noOptimize = false;
	dmapGlobals.verboseentities = false;
	dmapGlobals.noCurves = false;
	dmapGlobals.fullCarve = false;
	dmapGlobals.noModelBrushes = false;
	dmapGlobals.noTJunc = false;
	dmapGlobals.nomerge = false;
	dmapGlobals.noFlood = false;
	dmapGlobals.validationNodes = false;
	dmapGlobals.noClipSides = false;
	dmapGlobals.noLightCarve = false;
	dmapGlobals.noShadow = false;
	dmapGlobals.shadowOptLevel = SO_NONE;
	dmapGlobals.drawBounds.Clear();
	dmapGlobals.drawflag = false;
	dmapGlobals.totalShadowTriangles = 0;
	dmapGlobals.totalShadowVerts = 0;
}

/*
============
Dmap
============
*/
void Dmap( const idCmdArgs &args ) {
	int			i;
	int			start, end;
	idStr		passedName;
	bool		leaked = false;
	bool		noCM = false;
	bool		noAAS = false;
	bool		savePath = false;

	ResetDmapGlobals();

	if ( args.Argc() < 2 ) {
		DmapHelp();
		return;
	}

	common->Printf("---- dmap ----\n");

	dmapGlobals.fullCarve = true;
	dmapGlobals.shadowOptLevel = SO_MERGE_SURFACES;		// create shadows by merging all surfaces, but no super optimization
//	dmapGlobals.shadowOptLevel = SO_CLIP_OCCLUDERS;		// remove occluders that are completely covered
//	dmapGlobals.shadowOptLevel = SO_SIL_OPTIMIZE;
//	dmapGlobals.shadowOptLevel = SO_CULL_OCCLUDED;

	dmapGlobals.noLightCarve = true;

	for ( i = 1 ; i < args.Argc() ; i++ ) {
		const char *s;

		s = args.Argv(i);
		if ( s[0] == '-' ) {
			s++;
			if ( s[0] == '\0' ) {
				continue;
			}
		}

		if ( !idStr::Icmp( s,"glview" ) ) {
			dmapGlobals.glview = true;
		} else if ( !idStr::Icmp( s, "v" ) ) {
			common->Printf( "verbose = true\n" );
			dmapGlobals.verbose = true;
		} else if ( !idStr::Icmp( s, "draw" ) ) {
			common->Printf( "drawflag = true\n" );
			dmapGlobals.drawflag = true;
		} else if ( !idStr::Icmp( s, "noFlood" ) ) {
			common->Printf( "noFlood = true\n" );
			dmapGlobals.noFlood = true;
		} else if ( !idStr::Icmp( s, "noLightCarve" ) ) {
			common->Printf( "noLightCarve = true\n" );
			dmapGlobals.noLightCarve = true;
		} else if ( !idStr::Icmp( s, "lightCarve" ) ) {
			common->Printf( "noLightCarve = false\n" );
			dmapGlobals.noLightCarve = false;
		} else if ( !idStr::Icmp( s, "noOpt" ) ) {
			common->Printf( "noOptimize = true\n" );
			dmapGlobals.noOptimize = true;
		} else if ( !idStr::Icmp( s, "verboseentities" ) ) {
			common->Printf( "verboseentities = true\n");
			dmapGlobals.verboseentities = true;
		} else if ( !idStr::Icmp( s, "noCurves" ) ) {
			common->Printf( "noCurves = true\n");
			dmapGlobals.noCurves = true;
		} else if ( !idStr::Icmp( s, "noModels" ) ) {
			common->Printf( "noModels = true\n" );
			dmapGlobals.noModelBrushes = true;
		} else if ( !idStr::Icmp( s, "noClipSides" ) ) {
			common->Printf( "noClipSides = true\n" );
			dmapGlobals.noClipSides = true;
		} else if ( !idStr::Icmp( s, "noCarve" ) ) {
			common->Printf( "noCarve = true\n" );
			dmapGlobals.fullCarve = false;
		} else if ( !idStr::Icmp( s, "shadowOpt" ) ) {
			dmapGlobals.shadowOptLevel = (shadowOptLevel_t)atoi( args.Argv( i+1 ) );
			common->Printf( "shadowOpt = %i\n",dmapGlobals.shadowOptLevel );
			i += 1;
		} else if ( !idStr::Icmp( s, "noTjunc" ) ) {
			// triangle optimization won't work properly without tjunction fixing
			common->Printf ("noTJunc = true\n" );
			dmapGlobals.noTJunc = true;
			dmapGlobals.noOptimize = true;
			common->Printf ("forcing noOptimize = true\n" );
		} else if ( !idStr::Icmp( s, "noCM" ) ) {
			noCM = true;
			common->Printf( "noCM = true\n" );
		} else if ( !idStr::Icmp( s, "savePath" ) ) {
			savePath = true;
		} else if ( !idStr::Icmp( s, "validationNodes" ) ) {
			dmapGlobals.validationNodes = true;
		} else if ( !idStr::Icmp( s, "noAAS" ) ) {
			noAAS = true;
			common->Printf( "noAAS = true\n" );
		} else if ( !idStr::Icmp( s, "editorOutput" ) ) {
#ifdef _WIN32
			com_outputMsg = true;
#endif
		} else {
			break;
		}
	}

	if ( i >= args.Argc() ) {
		common->Error( "usage: dmap [options] mapfile" );
	}

	if ( savePath && ( i != args.Argc( ) - 1 || cvarSystem->GetCVarBool( "com_BinaryWrite" ) ) ) {
		common->Warning( "dmap savePath requires one map and text compiler output (com_BinaryWrite 0)" );
		return;
	}
	if ( dmapGlobals.validationNodes && !savePath ) {
		common->Warning( "dmap validationNodes requires savePath" );
		return;
	}
	const dmapWriteScope_t outputScope( savePath );

	passedName = args.Argv(i);		// may have an extension
	passedName.BackSlashesToSlashes();
	if ( passedName.Icmpn( "maps/", 4 ) != 0 ) {
		passedName = "maps/" + passedName;
	}
	if ( savePath && passedName.Right( 4 ).Icmp( ".reg" ) == 0 ) {
		common->Warning( "dmap savePath requires a full map" );
		return;
	}
	if ( savePath ) {
		common->Printf( "dmap output root: fs_savepath\n" );
	}

	idStr stripped = passedName;
	stripped.StripFileExtension();
	idStr::Copynz( dmapGlobals.mapFileBase, stripped, sizeof(dmapGlobals.mapFileBase) );

	bool region = false;
	// if this isn't a regioned map, delete the last saved region map
	if ( passedName.Right( 4 ) != ".reg" ) {
		idStr regionPath = dmapGlobals.mapFileBase;
		regionPath += ".reg";
		if ( savePath ) {
			if ( !fileSystem->RemoveFileChecked( regionPath, "fs_savepath" ) ) {
				common->Warning( "dmap savePath could not remove '%s' from the output profile", regionPath.c_str( ) );
				return;
			}
		} else {
			fileSystem->RemoveFile( regionPath );
		}
	} else {
		region = true;
	}


	passedName = stripped;

	// delete any old line leak files
	idStr leakPath = dmapGlobals.mapFileBase;
	leakPath += ".lin";
	if ( savePath ) {
		if ( !fileSystem->RemoveFileChecked( leakPath, "fs_savepath" ) ) {
			common->Warning( "dmap savePath could not remove '%s' from the output profile", leakPath.c_str( ) );
			return;
		}
	} else {
		fileSystem->RemoveFile( leakPath );
	}


	//
	// start from scratch
	//
	start = Sys_Milliseconds();

	if ( !LoadDMapFile( passedName ) ) {
		return;
	}

	if ( ProcessModels() ) {
		WriteOutputFile();
	} else {
		leaked = true;
	}

	FreeDMapFile();

	common->Printf( "%i total shadow triangles\n", dmapGlobals.totalShadowTriangles );
	common->Printf( "%i total shadow verts\n", dmapGlobals.totalShadowVerts );

	end = Sys_Milliseconds();
	common->Printf( "-----------------------\n" );
	common->Printf( "%5.0f seconds for dmap\n", ( end - start ) * 0.001f );

	if ( !leaked ) {

		if ( !noCM ) {

			// make sure the collision model manager is not used by the game
			cmdSystem->BufferCommandText( CMD_EXEC_NOW, "disconnect" );

			// create the collision map
			start = Sys_Milliseconds();

			// A dmap compile must refresh collision data even when this map's
			// previous .cm has already been cached by the running engine.
			if ( savePath ) {
				CM_CompileMapToSavePath( dmapGlobals.dmapFile );
			} else {
				collisionModelManager->LoadMap( dmapGlobals.dmapFile, true );
			}
			collisionModelManager->FreeMap(NULL);

			end = Sys_Milliseconds();
			common->Printf( "-------------------------------------\n" );
			common->Printf( "%5.0f seconds to create collision map\n", ( end - start ) * 0.001f );
		}

		if ( !noAAS && !region ) {
			// rebuild the navigation meshes so AI matches the geometry that was
			// just compiled into .proc/.cm
			start = Sys_Milliseconds();

			if ( !RunAASForMap( passedName, &args ) ) {
				common->Warning( "AAS navigation for '%s' was not fully rebuilt; AI may not match the new geometry.",
					passedName.c_str() );
			}

			end = Sys_Milliseconds();
			common->Printf( "-------------------------------------\n" );
			common->Printf( "%5.0f seconds to create AAS\n", ( end - start ) * 0.001f );
		}
	}

	// free the common .map representation
	delete dmapGlobals.dmapFile;

	// clear the map plane list
	dmapGlobals.mapPlanes.Clear();

#ifdef _WIN32
	if ( com_outputMsg && com_hwndMsg != NULL ) {
		unsigned int msg = ::RegisterWindowMessage( DMAP_DONE );
		::PostMessage( com_hwndMsg, msg, 0, 0 );
	}
#endif
}

/*
============
Dmap_f
============
*/
void Dmap_f( const idCmdArgs &args ) {

	// bind the offline shadow optimizer into the shared render-geometry
	// library; only the SG_OFFLINE path (dmap shadow optimization) uses it
	RenderGeo_SetShadowOptimizer( SuperOptimizeOccluders, CleanupOptimizedShadowTris );

	common->ClearWarnings( "running dmap" );

	// refresh the screen each time we print so it doesn't look
	// like it is hung
	common->SetRefreshOnPrint( true );
	Dmap( args );
	if ( args.Argc( ) > 1 ) {
		idStr base = args.Argv( args.Argc( ) - 1 );
		base.BackSlashesToSlashes( );
		if ( !base.Icmpn( "jk3/", 4 ) ) {
			base = idStr( "maps/" ) + base;
		}
		if ( !base.CheckExtension( ".reg" ) ) {
			base.StripFileExtension( );
			const int variants = q3converter::submap::CompiledVariants( base );
			for ( int i = 1; i < q3converter::submap::COUNT; ++i ) {
				if ( !( variants & ( 1 << i ) ) ) {
					continue;
				}
				idCmdArgs sibling;
				for ( int arg = 0; arg < args.Argc( ) - 1; ++arg ) {
					sibling.AppendArg( args.Argv( arg ) );
				}
				sibling.AppendArg( base + q3converter::submap::Suffix( q3converter::submap::variant_t( i ) ) );
				Dmap( sibling );
			}
		}
	}
	common->SetRefreshOnPrint( false );

	common->PrintWarnings();
}
