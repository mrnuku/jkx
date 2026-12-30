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


#define	 TEXTURE_OFFSET_EQUAL_EPSILON	0.005
#define	 TEXTURE_VECTOR_EQUAL_EPSILON	0.001
#define	 TEXTURE_ST_EQUAL_EPSILON		0.005

/*
===============
Texture vector sources

A brush side's triangles take their coordinates from the side's projection, so
two sides with matching projections can share a group. Curve and model
triangles keep their own coordinates, and the optimizer welds a group's
coincident vertices to whichever coordinates it meets first; such a triangle
may only join a group of fitted triangles whose mapping reproduces its
coordinates.
===============
*/
typedef enum {
	TEXVEC_SIDE,		// a brush side's projection
	TEXVEC_FITTED,		// fitted to a triangle that keeps its own coordinates
	TEXVEC_NONE			// no fit (zero-area triangle); never shares a group
} texVecSource_t;

/*
===============
Area group index

Curved surfaces put each triangle on its own plane, and every plane gets its own
optimize group, so a heavily subdivided patch makes thousands of groups in one
area. Scanning the area's group list for each new triangle, then walking the
matching group's triangle list to append, made PutPrimitivesInAreas quadratic
in those triangles (issue #209). While an entity's primitives are placed, its
groups are looked up by key and appended at a remembered tail. The groups, their
order and the order of their triangles are unchanged.
===============
*/
typedef struct {
	optimizeGroup_t *	group;
	int					areaNum;
	mapTri_t *			tail;		// last triangle of group->triList
} areaGroupRef_t;

static uEntity_t *				areaGroupEntity;
static idHashIndex				areaGroupHash;
static idList<areaGroupRef_t>	areaGroupRefs;

static int AreaGroupKey( int areaNum, int planeNum, const idMaterial *material, const void *mergeGroup ) {
	const uintptr_t m = reinterpret_cast<uintptr_t>( material );
	const uintptr_t g = reinterpret_cast<uintptr_t>( mergeGroup );
	const unsigned int key = static_cast<unsigned int>( areaNum ) * 92821u ^ static_cast<unsigned int>( planeNum ) * 31u
		^ static_cast<unsigned int>( m >> 4 ) ^ static_cast<unsigned int>( m >> 20 )
		^ static_cast<unsigned int>( g >> 4 ) ^ static_cast<unsigned int>( g >> 20 );
	return static_cast<int>( key & 0x7fffffffu );
}

static void BeginAreaGroupIndex( uEntity_t *e ) {
	areaGroupEntity = e;
	areaGroupHash.Clear( 1 << 16, 1 << 12 );
	areaGroupRefs.Clear();
	areaGroupRefs.SetGranularity( 1 << 12 );
}

static void EndAreaGroupIndex( void ) {
	areaGroupEntity = NULL;
	areaGroupHash.Free();
	areaGroupRefs.Clear();
}

static mapTri_t *LastTri( mapTri_t *list ) {
	while ( list && list->next ) {
		list = list->next;
	}
	return list;
}

static bool TexVecsMatch( const textureVectors_t *a, const textureVectors_t *b ) {
	for ( int i = 0 ; i < 2 ; i++ ) {
		for ( int j = 0 ; j < 3 ; j++ ) {
			if ( idMath::Fabs( a->v[i][j] - b->v[i][j] ) > TEXTURE_VECTOR_EQUAL_EPSILON ) {
				return false;
			}
		}
		if ( idMath::Fabs( a->v[i][3] - b->v[i][3] ) > TEXTURE_OFFSET_EQUAL_EPSILON ) {
			return false;
		}
	}
	return true;
}

/*
===============
GroupAcceptsTris

Brush sides keep the id rule. Curves and models never share a group with brush
sides, as before, when their normalized vectors could not match a projection.
Between fitted triangles, the projections must point the same way and the
group's mapping must reproduce every incoming vertex, so welding cannot move
it. The id rule let coplanar patches whose coordinates differ by a whole repeat
(a road laid as consecutive patches, each running 0 to 1) share a group, and
their seam vertices were welded to one value, stretching the texture across the
triangles between them (issue #209).
===============
*/
static bool GroupAcceptsTris( const optimizeGroup_t *group, const mapTri_t *triList, const textureVectors_t *texVec, int source ) {
	if ( source != group->texVecSource || source == TEXVEC_NONE ) {
		return false;
	}
	if ( source == TEXVEC_SIDE ) {
		return TexVecsMatch( texVec, &group->texVec );
	}
	for ( int i = 0 ; i < 2 ; i++ ) {
		for ( int j = 0 ; j < 3 ; j++ ) {
			if ( idMath::Fabs( texVec->v[i][j] - group->texVec.v[i][j] ) > TEXTURE_VECTOR_EQUAL_EPSILON ) {
				return false;
			}
		}
	}
	for ( const mapTri_t *tri = triList ; tri ; tri = tri->next ) {
		for ( int k = 0 ; k < 3 ; k++ ) {
			const idVec3 &xyz = tri->v[k].xyz;
			for ( int i = 0 ; i < 2 ; i++ ) {
				const idVec4 &v = group->texVec.v[i];
				const double st = double( xyz[0] ) * v[0] + double( xyz[1] ) * v[1] + double( xyz[2] ) * v[2] + v[3];
				if ( fabs( st - tri->v[k].st[i] ) > TEXTURE_ST_EQUAL_EPSILON ) {
					return false;
				}
			}
		}
	}
	return true;
}

/*
===============
AddTriListToArea

The triList is appended to the apropriate optimzeGroup_t,
creating a new one if needed.
The entire list is assumed to come from the same planar primitive
===============
*/
static void AddTriListToArea( uEntity_t *e, mapTri_t *triList, int planeNum, int areaNum, textureVectors_t *texVec, int texVecSource ) {
	uArea_t		*area;
	optimizeGroup_t	*group;

	if ( !triList ) {
		return;
	}

	area = &e->areas[areaNum];

	if ( e == areaGroupEntity ) {
		// the index chains groups newest first, the order of the area's list,
		// so the first match is the one the list scan below would find
		const int key = AreaGroupKey( areaNum, planeNum, triList->material, triList->mergeGroup );
		for ( int i = areaGroupHash.First( key ) ; i != -1 ; i = areaGroupHash.Next( i ) ) {
			areaGroupRef_t &ref = areaGroupRefs[i];
			group = ref.group;
			if ( group->material == triList->material && group->planeNum == planeNum
				&& group->mergeGroup == triList->mergeGroup && ref.areaNum == areaNum
				&& GroupAcceptsTris( group, triList, texVec, texVecSource ) ) {
				ref.tail->next = triList;
				ref.tail = LastTri( triList );
				return;
			}
		}
	} else {
		for ( group = area->groups ; group ; group = group->nextGroup ) {
			if ( group->material == triList->material
				&& group->planeNum == planeNum
				&& group->mergeGroup == triList->mergeGroup
				&& GroupAcceptsTris( group, triList, texVec, texVecSource ) ) {
				group->triList = MergeTriLists( group->triList, triList );
				return;
			}
		}
	}

	group = (optimizeGroup_t *)Mem_Alloc( sizeof( *group ) );
	memset( group, 0, sizeof( *group ) );
	group->planeNum = planeNum;
	group->mergeGroup = triList->mergeGroup;
	group->material = triList->material;
	group->nextGroup = area->groups;
	group->texVec = *texVec;
	group->texVecSource = texVecSource;
	group->triList = triList;
	area->groups = group;

	if ( e == areaGroupEntity ) {
		areaGroupRef_t ref;
		ref.group = group;
		ref.areaNum = areaNum;
		ref.tail = LastTri( triList );
		const int index = areaGroupRefs.Append( ref );
		areaGroupHash.Add( AreaGroupKey( areaNum, planeNum, triList->material, triList->mergeGroup ), index );
	}
}

/*
===================
TexVecForTri

Fits the triangle's texture mapping in the form brush sides use,
st = xyz * v + v[3], with each v lying in the triangle's plane. The id version
normalized the directions and took the t offset along the s direction, so it
said nothing about where a repeat starts. Any texture coordinates fit,
including ones that do not vary; only a zero-area triangle has no fit.
===================
*/
static int TexVecForTri( textureVectors_t *texVec, const mapTri_t *tri ) {
	const idDrawVert &a = tri->v[0];
	const idDrawVert &b = tri->v[1];
	const idDrawVert &c = tri->v[2];
	double e1[3], e2[3], n[3], p[3], q[3];

	memset( texVec, 0, sizeof( *texVec ) );
	for ( int i = 0 ; i < 3 ; i++ ) {
		e1[i] = double( b.xyz[i] ) - a.xyz[i];
		e2[i] = double( c.xyz[i] ) - a.xyz[i];
	}
	n[0] = e1[1] * e2[2] - e1[2] * e2[1];
	n[1] = e1[2] * e2[0] - e1[0] * e2[2];
	n[2] = e1[0] * e2[1] - e1[1] * e2[0];
	const double nn = n[0] * n[0] + n[1] * n[1] + n[2] * n[2];
	if ( nn <= 1e-12 ) {
		return TEXVEC_NONE;
	}
	// in the plane, p * e1 = q * e2 = nn and p * e2 = q * e1 = 0
	p[0] = e2[1] * n[2] - e2[2] * n[1];
	p[1] = e2[2] * n[0] - e2[0] * n[2];
	p[2] = e2[0] * n[1] - e2[1] * n[0];
	q[0] = n[1] * e1[2] - n[2] * e1[1];
	q[1] = n[2] * e1[0] - n[0] * e1[2];
	q[2] = n[0] * e1[1] - n[1] * e1[0];
	for ( int i = 0 ; i < 2 ; i++ ) {
		const double d1 = double( b.st[i] ) - a.st[i];
		const double d2 = double( c.st[i] ) - a.st[i];
		double g[3];
		for ( int j = 0 ; j < 3 ; j++ ) {
			g[j] = ( d1 * p[j] + d2 * q[j] ) / nn;
			texVec->v[i][j] = float( g[j] );
		}
		texVec->v[i][3] = float( a.st[i] - ( g[0] * a.xyz[0] + g[1] * a.xyz[1] + g[2] * a.xyz[2] ) );
	}
	return TEXVEC_FITTED;
}


/*
=================
TriListForSide
=================
*/
//#define	SNAP_FLOAT_TO_INT	8
#define	SNAP_FLOAT_TO_INT	256
#define	SNAP_INT_TO_FLOAT	(1.0/SNAP_FLOAT_TO_INT)

mapTri_t *TriListForSide( const side_t *s, const idWinding *w ) {
	int				i, j;
	idDrawVert		*dv;
	mapTri_t		*tri, *triList;
	const idVec3		*vec;
	const idMaterial	*si;

	si = s->material;

	// skip any generated faces
	if ( !si ) {
		return NULL;
	}

	// don't create faces for non-visible sides
	if ( !si->SurfaceCastsShadow() && !si->IsDrawn() ) {
		return NULL;
	}

	if ( 1 ) {
		// triangle fan using only the outer verts
		// this gives the minimum triangle count,
		// but may have some very distended triangles
		triList = NULL;
		for ( i = 2 ; i < w->GetNumPoints() ; i++ ) {
			tri = AllocTri();
			tri->material = si;	
			tri->next = triList;
			triList = tri;

			for ( j = 0 ; j < 3 ; j++ ) {
				if ( j == 0 ) {
					vec = &((*w)[0]).ToVec3();
				} else if ( j == 1 ) {
					vec = &((*w)[i-1]).ToVec3();
				} else {
					vec = &((*w)[i]).ToVec3();
				}

				dv = tri->v + j;
#if 0
				// round the xyz to a given precision
				for ( k = 0 ; k < 3 ; k++ ) {
					dv->xyz[k] = SNAP_INT_TO_FLOAT * floor( vec[k] * SNAP_FLOAT_TO_INT + 0.5 );
				}
#else
				VectorCopy( *vec, dv->xyz );
#endif
				
				// calculate texture s/t from brush primitive texture matrix
				dv->st[0] = DotProduct( dv->xyz, s->texVec.v[0] ) + s->texVec.v[0][3];
				dv->st[1] = DotProduct( dv->xyz, s->texVec.v[1] ) + s->texVec.v[1][3];

				// copy normal
				dv->normal = dmapGlobals.mapPlanes[s->planenum].Normal();
				if ( dv->normal.Length() < 0.9 || dv->normal.Length() > 1.1 ) {
					common->Error( "Bad normal in TriListForSide" );
				}
			}
		}
	} else {
		// triangle fan from central point, more verts and tris, but less distended
		// I use this when debugging some tjunction problems
		triList = NULL;
		for ( i = 0 ; i < w->GetNumPoints() ; i++ ) {
			idVec3	midPoint;

			tri = AllocTri();
			tri->material = si;	
			tri->next = triList;
			triList = tri;

			for ( j = 0 ; j < 3 ; j++ ) {
				if ( j == 0 ) {
					vec = &midPoint;
					midPoint = w->GetCenter();
				} else if ( j == 1 ) {
					vec = &((*w)[i]).ToVec3();
				} else {
					vec = &((*w)[(i+1)%w->GetNumPoints()]).ToVec3();
				}

				dv = tri->v + j;

				VectorCopy( *vec, dv->xyz );
				
				// calculate texture s/t from brush primitive texture matrix
				dv->st[0] = DotProduct( dv->xyz, s->texVec.v[0] ) + s->texVec.v[0][3];
				dv->st[1] = DotProduct( dv->xyz, s->texVec.v[1] ) + s->texVec.v[1][3];

				// copy normal
				dv->normal = dmapGlobals.mapPlanes[s->planenum].Normal();
				if ( dv->normal.Length() < 0.9f || dv->normal.Length() > 1.1f ) {
					common->Error( "Bad normal in TriListForSide" );
				}
			}
		}
	}

	// Evaluate after clipping, so portal splits and added edge vertices
	// use the same local-space weight as the original brush face.
	if ( s->hasBlendPlane ) {
		for ( tri = triList; tri; tri = tri->next ) {
			for ( idDrawVert &vertex : tri->v ) {
				const float weight = s->blendPlane.ToVec3( ) * vertex.xyz + s->blendPlane.w;
				const byte	value  = idMath::Ftob( idMath::ClampFloat( 0.0f, 255.0f, weight ) + 0.5f );
				vertex.color[ 0 ]  = value;
				vertex.color[ 1 ]  = value;
				vertex.color[ 2 ]  = value;
				vertex.color[ 3 ]  = 255;
			}
		}
	}

	// set merge groups if needed, to prevent multiple sides from being
	// merged into a single surface in the case of gui shaders, mirrors, and autosprites
	if ( s->material->IsDiscrete() ) {
		for ( tri = triList ; tri ; tri = tri->next ) {
			tri->mergeGroup = (void *)s;
		}
	}

	return triList;
}

//=================================================================================

static void TraceClipWinding( const side_t *side, const idWinding *w, const char *phase ) {
	common->Printf( "dmap winding %s plane=%d area=%.4f", phase, side->planenum, w->GetArea( ) );
	for ( int i = 0; i < w->GetNumPoints( ); ++i ) {
		common->Printf( " (%s)", ( *w )[ i ].ToVec3( ).ToString( 5 ) );
	}
	common->Printf( "\n" );
}

// A plane intersection can emit the same corner twice. A zero-length
// edge has no outward normal, so AddToConvexHull can insert a later leaf
// on the wrong side of the loop. Keep distinct corners even on thin faces.
static bool PrepareVisibleFragment( idWinding &fragment ) {
	int count = 0;
	for ( int i = 0; i < fragment.GetNumPoints( ); ++i ) {
		if ( count && fragment[ count - 1 ].ToVec3( ) == fragment[ i ].ToVec3( ) ) {
			continue;
		}
		if ( count != i ) {
			fragment[ count ] = fragment[ i ];
		}
		++count;
	}
	if ( count > 1 && fragment[ count - 1 ].ToVec3( ) == fragment[ 0 ].ToVec3( ) ) {
		--count;
	}
	if ( count != fragment.GetNumPoints( ) ) {
		fragment.SetNumPoints( count );
	}
	return count >= 3;
}

// A narrow gap can put every corner within ON_EPSILON of an opposing
// plane. Split would then use the winding normal and put the face in the
// solid behind that plane. Preserve a clear separation on distinct planes.
static void SplitSideWinding( const idWinding *w, const side_t *side, const node_t *node, idWinding **front,
							  idWinding **back ) {
	const idPlane &split	 = dmapGlobals.mapPlanes[ node->planenum ];
	const float	   alignment = dmapGlobals.mapPlanes[ side->planenum ].Normal( ) * split.Normal( );
	const node_t  *gap		 = node->children[ alignment > 0 ];
	// A partition through a solid can also run close to its outside face.
	// Only the adjacent open leaf proves that the separation is a gap.
	if ( gap->planenum == PLANENUM_LEAF && !gap->opaque && idMath::Fabs( alignment ) > 0.999f ) {
		const float sign = alignment < 0 ? 1.0f : -1.0f;
		int			i	 = 0;
		for ( ; i < w->GetNumPoints( ); ++i ) {
			if ( sign * split.Distance( ( *w )[ i ].ToVec3( ) ) <= 0.01f )
				break;
		}
		if ( i == w->GetNumPoints( ) ) {
			*front = alignment < 0 ? w->Copy( ) : NULL;
			*back  = alignment < 0 ? NULL : w->Copy( );
			return;
		}
	}
	w->Split( split, ON_EPSILON, front, back );
}

// In a reconstructed brush world a caulk hull can cross a surviving
// terrain draw without having partitioned that draw in the source BSP.
// Keep the fragment on the authored plane if it meets the invisible cap
// of this leaf and projects through it directly into a single open area.
// Do not change the solid classification, flood, or collision hull.
static const node_t *ExposedThroughCaulk( const node_t *leaf, const side_t *side, const idWinding *w ) {
	if ( !leaf->brushlist || !side->material || !side->material->IsDrawn( ) || dmapGlobals.entityNum != 0 ||
		 !dmapGlobals.uEntities[ 0 ].mapEntity->epairs.GetBool( "q3_brush_world" ) )
		return NULL;
	const idVec3 &normal  = dmapGlobals.mapPlanes[ side->planenum ].Normal( );
	const node_t *exposed = NULL;
	for ( const uPortal_t *portal = leaf->portals; portal; ) {
		const uPortal_t *p	= portal;
		const int		 in = p->nodes[ 1 ] == leaf;
		portal				= p->next[ in ];
		const node_t *other = p->nodes[ in ^ 1 ];
		if ( !p->onnode || other->opaque || !p->winding )
			continue;
		const int	   planeNum = p->onnode->planenum ^ ( in ^ 1 );
		const idPlane &cap		= dmapGlobals.mapPlanes[ planeNum ];
		if ( normal * cap.Normal( ) < 0.99f || ( planeNum >> 1 ) == ( side->planenum >> 1 ) )
			continue;
		int i = 0;
		for ( ; i < w->GetNumPoints( ); ++i )
			if ( idMath::Fabs( cap.Distance( ( *w )[ i ].ToVec3( ) ) ) <= ON_EPSILON )
				break;
		if ( i == w->GetNumPoints( ) )
			continue;
		float distance;
		// A split portal may expose just the edge of a wide terrain face.
		// Test the reverse projection as well when its center is covered.
		if ( ( !p->winding->RayIntersection( cap, w->GetCenter( ), normal, distance ) || distance <= 0 ) &&
			 ( !w->RayIntersection( dmapGlobals.mapPlanes[ side->planenum ], p->winding->GetCenter( ), -normal,
									distance ) ||
			   distance <= 0 ) )
			continue;
		bool hidden = false;
		for ( const uBrush_t *part = leaf->brushlist; part; part = part->next ) {
			const uBrush_t *brush = part->original;
			if ( !part->opaque || !brush )
				continue;
			for ( int j = 0; j < brush->numsides; ++j ) {
				const side_t &boundary = brush->sides[ j ];
				if ( boundary.planenum != planeNum || !boundary.material )
					continue;
				if ( boundary.material->IsDrawn( ) )
					return NULL;
				hidden = true;
			}
		}
		if ( hidden ) {
			if ( exposed && exposed->area != other->area )
				return NULL;
			exposed = other;
		}
	}
	return exposed;
}

/*
====================
ClipSideByTree_r

Adds non-opaque leaf fragments to the convex hull
====================
*/
static void ClipSideByTree_r( idWinding *w, side_t *side, node_t *node, bool trace ) {
	idWinding		*front, *back;

	if ( !w ) {
		return;
	}

	if ( node->planenum != PLANENUM_LEAF ) {
		if ( side->planenum == node->planenum ) {
			ClipSideByTree_r( w, side, node->children[ 0 ], trace );
			return;
		}
		if ( side->planenum == ( node->planenum ^ 1) ) {
			ClipSideByTree_r( w, side, node->children[ 1 ], trace );
			return;
		}

		SplitSideWinding( w, side, node, &front, &back );
		delete w;

		ClipSideByTree_r( front, side, node->children[ 0 ], trace );
		ClipSideByTree_r( back, side, node->children[ 1 ], trace );

		return;
	}

	// if opaque leaf, don't add
	if ( trace ) {
		TraceClipWinding( side, w, node->opaque ? "opaque" : "open" );
	}
	if ( ( !node->opaque || ExposedThroughCaulk( node, side, w ) ) && PrepareVisibleFragment( *w ) ) {
		if ( !side->visibleHull ) {
			side->visibleHull = w->Copy();
		}
		else {
			const idVec3 &normal = dmapGlobals.mapPlanes[ side->planenum ].Normal( );
			side->visibleHull->AddToConvexHull( w, normal );
			// A corner beyond the end of two nearly parallel edges can
			// initially be within ON_EPSILON of both lines. Once the other
			// end of the fragment extends the hull, test the corners against
			// the new closing edge as well.
			side->visibleHull->AddToConvexHull( w, normal );
		}
		if ( trace ) {
			TraceClipWinding( side, side->visibleHull, "hull" );
		}
	}

	delete w;
	return;
}


/*
=====================
ClipSidesByTree

Creates side->visibleHull for all visible sides

The visible hull for a side will consist of the convex hull of
all points in non-opaque clusters, which allows overlaps
to be trimmed off automatically.
=====================
*/
void ClipSidesByTree( uEntity_t *e ) {
	uBrush_t		*b;
	int				i;
	idWinding		*w;
	side_t			*side;
	primitive_t		*prim;

	common->Printf( "----- ClipSidesByTree -----\n");

	for ( prim = e->primitives ; prim ; prim = prim->next ) {
		b = prim->brush;
		if ( !b ) {
			// FIXME: other primitives!
			continue;
		}
		for ( i = 0 ; i < b->numsides ; i++ ) {
			side = &b->sides[i];
			if ( !side->winding) {
				continue;
			}
			w = side->winding->Copy();
			side->visibleHull = NULL;
			const bool trace  = DmapTraceSide( side );
			if ( trace ) {
				TraceClipWinding( side, w, "source" );
			}
			ClipSideByTree_r( w, side, e->tree->headnode, trace );
			// for debugging, we can choose to use the entire original side
			// but we skip this if the side was completely clipped away
			if ( side->visibleHull && dmapGlobals.noClipSides ) {
				delete side->visibleHull;
				side->visibleHull = side->winding->Copy();
			}
		}
	}
}



//=================================================================================

static int CheckWindingInAreas_r( const idWinding *w, node_t *node );

// Inline meshes can have welded corners displaced from their supporting
// plane. Only classify the face as coplanar if an original vertex anchors
// it, the normals agree and the entire triangle fits the weld band.
// Use the original triangle even after earlier splits produced slivers.
static int InlineFaceChild( const mapTri_t *tri, const idPlane &split ) {
	bool anchored = false;
	for ( int i = 0; i < 3; ++i ) {
		const float distance = idMath::Fabs( split.Distance( tri->v[ i ].xyz ) );
		if ( distance > 0.25f ) {
			return -1;
		}
		anchored |= distance <= ON_EPSILON;
	}
	if ( !anchored ) {
		return -1;
	}
	idPlane face;
	PlaneForTri( tri, face );
	const float facing = face.Normal( ) * split.Normal( );
	return idMath::Fabs( facing ) >= 0.999f ? int( facing < 0.0f ) : -1;
}

/*
====================
ClipTriIntoTree_r

This is used for adding curve triangles
The winding will be freed before it returns
====================
*/
static void ClipTriIntoTree_r( idWinding *w, mapTri_t *originalTri, uEntity_t *e, node_t *node, bool inlineModel ) {
	idWinding		*front, *back;

	if ( !w ) {
		return;
	}

	if ( node->planenum != PLANENUM_LEAF ) {
		const idPlane &split = dmapGlobals.mapPlanes[ node->planenum ];
		const int	   child = inlineModel ? InlineFaceChild( originalTri, split ) : -1;
		// In a narrow gap the opposite wall can also fit the weld band.
		// Never push a visible fragment entirely into that solid.
		if ( child >= 0 &&
			 ( CheckWindingInAreas_r( w, node->children[ child ] ) != -1 || CheckWindingInAreas_r( w, node ) == -1 ) ) {
			ClipTriIntoTree_r( w, originalTri, e, node->children[ child ], true );
			return;
		}
		w->Split( split, ON_EPSILON, &front, &back );
		delete w;

		ClipTriIntoTree_r( front, originalTri, e, node->children[ 0 ], inlineModel );
		ClipTriIntoTree_r( back, originalTri, e, node->children[ 1 ], inlineModel );

		return;
	}

	// if opaque leaf, don't add
	if ( !node->opaque && node->area >= 0 ) {
		mapTri_t	*list;
		int			planeNum;
		idPlane		plane;
		textureVectors_t	texVec;

		list = WindingToTriList( w, originalTri );

		PlaneForTri( originalTri, plane );
		planeNum = FindFloatPlane( plane );

		const int texVecSource = TexVecForTri( &texVec, originalTri );

		AddTriListToArea( e, list, planeNum, node->area, &texVec, texVecSource );
	}

	delete w;
	return;
}


//=============================================================

/*
====================
CheckWindingInAreas_r

Returns the area number that the winding is in, or
-2 if it crosses multiple areas.

====================
*/
static int CheckWindingInAreas_r( const idWinding *w, node_t *node ) {
	idWinding		*front, *back;

	if ( !w ) {
		return -1;
	}

	if ( node->planenum != PLANENUM_LEAF ) {
		int		a1, a2;
#if 0
		if ( side->planenum == node->planenum ) {
			return CheckWindingInAreas_r( w, node->children[0] );
		}
		if ( side->planenum == ( node->planenum ^ 1) ) {
			return CheckWindingInAreas_r( w, node->children[1] );
		}
#endif
		w->Split( dmapGlobals.mapPlanes[ node->planenum ], ON_EPSILON, &front, &back );

		a1 = CheckWindingInAreas_r( front, node->children[0] );
		delete front;
		a2 = CheckWindingInAreas_r( back, node->children[1] );
		delete back;

		if ( a1 == -2 || a2 == -2 ) {
			return -2;	// different
		}
		if ( a1 == -1 ) {
			return a2;	// one solid
		}
		if ( a2 == -1 ) {
			return a1;	// one solid
		}

		if ( a1 != a2 ) {
			return -2;	// cross areas
		}
		return a1;
	}

	return node->area;
}



/*
====================
MarkSkyArea

Quake 4 marks every area that holds a visible fragment of a "sky" side
(textures/common/skycaulk) as a sky area in the .proc. The renderer draws the
map's portal sky only through such areas, and those sides make no triangles,
so without the mark the sky and everything seen through it stayed black (#255).
====================
*/
static void MarkSkyArea( uEntity_t *e, const side_t *side, int area ) {
	if ( area >= 0 && area < e->numAreas && side->material != NULL && side->material->TestMaterialFlag( MF_SKY ) ) {
		e->areas[area].sky = true;
	}
}

/*
====================
PutWindingIntoAreas_r

Clips a winding down into the bsp tree, then converts
the fragments to triangles and adds them to the area lists
====================
*/
static void PutWindingIntoAreas_r( uEntity_t *e, const idWinding *w, side_t *side, node_t *node ) {
	idWinding		*front, *back;
	int				area;

	if ( !w ) {
		return;
	}

	if ( node->planenum != PLANENUM_LEAF ) {
		if ( side->planenum == node->planenum ) {
			PutWindingIntoAreas_r( e, w, side, node->children[0] );
			return;
		}
		if ( side->planenum == ( node->planenum ^ 1) ) {
			PutWindingIntoAreas_r( e, w, side, node->children[1] );
			return;
		}

		// see if we need to split it
		// adding the "noFragment" flag to big surfaces like sky boxes
		// will avoid potentially dicing them up into tons of triangles
		// that take forever to optimize back together
		if ( !dmapGlobals.fullCarve || side->material->NoFragment() ) {
			area = CheckWindingInAreas_r( w, node );
			if ( area >= 0 ) {
				mapTri_t	*tri;

				// put in single area
				MarkSkyArea( e, side, area );
				tri = TriListForSide( side, w );
				AddTriListToArea( e, tri, side->planenum, area, &side->texVec, TEXVEC_SIDE );
				return;
			}
		}

		SplitSideWinding( w, side, node, &front, &back );

		PutWindingIntoAreas_r( e, front, side, node->children[0] );
		if ( front ) {
			delete front;
		}

		PutWindingIntoAreas_r( e, back, side, node->children[1] );
		if ( back ) {
			delete back;
		}

		return;
	}

	// if opaque leaf, don't add
	const node_t *visible = node->opaque ? ExposedThroughCaulk( node, side, w ) : node;
	if ( visible && visible->area >= 0 ) {
		mapTri_t	*tri;

		MarkSkyArea( e, side, visible->area );
		tri = TriListForSide( side, w );
		AddTriListToArea( e, tri, side->planenum, visible->area, &side->texVec, TEXVEC_SIDE );
	}
}

/*
==================
AddMapTriToAreas

Used for curves and inlined models
==================
*/
static void AddMapTriToAreas( mapTri_t *tri, uEntity_t *e, bool inlineModel = false ) {
	int				area;
	idWinding		*w;

	// skip degenerate triangles from pinched curves
	if ( MapTriArea( tri ) <= 0 ) {
		return;
	}

	if ( dmapGlobals.fullCarve ) {
		// always fragment into areas
		w = WindingForTri( tri );
		ClipTriIntoTree_r( w, tri, e, e->tree->headnode, inlineModel );
		return;
	}

	w = WindingForTri( tri );
	area = CheckWindingInAreas_r( w, e->tree->headnode );
	delete w;
	if ( area == -1 ) {
		return;
	}
	if ( area >= 0 ) {
		mapTri_t	*newTri;
		idPlane		plane;
		int			planeNum;
		textureVectors_t	texVec;

		// put in single area
		newTri = CopyMapTri( tri );
		newTri->next = NULL;

		PlaneForTri( tri, plane );
		planeNum = FindFloatPlane( plane );

		const int texVecSource = TexVecForTri( &texVec, newTri );

		AddTriListToArea( e, newTri, planeNum, area, &texVec, texVecSource );
	} else {
		// fragment into areas
		w = WindingForTri( tri );
		ClipTriIntoTree_r( w, tri, e, e->tree->headnode, inlineModel );
	}
}

/*
=====================
PutPrimitivesInAreas

=====================
*/
void PutPrimitivesInAreas( uEntity_t *e ) {
	uBrush_t		*b;
	int				i;
	side_t			*side;
	primitive_t		*prim;
	mapTri_t		*tri;

	common->Printf( "----- PutPrimitivesInAreas -----\n");

	// allocate space for surface chains for each area
	e->areas = (uArea_t *)Mem_Alloc( e->numAreas * sizeof( e->areas[0] ) );
	memset( e->areas, 0, e->numAreas * sizeof( e->areas[0] ) );
	BeginAreaGroupIndex( e );

	// for each primitive, clip it to the non-solid leafs
	// and divide it into different areas
	for ( prim = e->primitives ; prim ; prim = prim->next ) {
		b = prim->brush;

		if ( !b ) {
			// add curve triangles
			for ( tri = prim->tris ; tri ; tri = tri->next ) {
				AddMapTriToAreas( tri, e );
			}
			continue;
		}

		// clip in brush sides
		for ( i = 0 ; i < b->numsides ; i++ ) {
			side = &b->sides[i];
			if ( !side->visibleHull ) {
				continue;
			}
			PutWindingIntoAreas_r( e, side->visibleHull, side, e->tree->headnode );
		}
	}


	// optionally inline some of the func_static models
	if ( dmapGlobals.entityNum == 0 ) {
		bool inlineAll = dmapGlobals.uEntities[0].mapEntity->epairs.GetBool( "inlineAllStatics" );

		for ( int eNum = 1 ; eNum < dmapGlobals.num_entities ; eNum++ ) {
			uEntity_t *entity = &dmapGlobals.uEntities[eNum];
			const char *className = entity->mapEntity->epairs.GetString( "classname" );
			if ( idStr::Icmp( className, "func_static" ) ) {
				continue;
			}
			if ( !entity->mapEntity->epairs.GetBool( "inline" ) && !inlineAll ) {
				continue;
			}
			const char *modelName = entity->mapEntity->epairs.GetString( "model" );
			if ( !modelName ) {
				continue;
			}
			idRenderModel	*model = renderModelManager->FindModel( modelName );

			common->Printf( "inlining %s.\n", entity->mapEntity->epairs.GetString( "name" ) );

			idMat3	axis;
			// get the rotation matrix in either full form, or single angle form
			if ( !entity->mapEntity->epairs.GetMatrix( "rotation", "1 0 0 0 1 0 0 0 1", axis ) ) {
				float angle = entity->mapEntity->epairs.GetFloat( "angle" );
				if ( angle != 0.0f ) {
					axis = idAngles( 0.0f, angle, 0.0f ).ToMat3();
				} else {
					axis.Identity();
				}
			}		

			idVec3	origin = entity->mapEntity->epairs.GetVector( "origin" );

			for ( i = 0 ; i < model->NumSurfaces() ; i++ ) {
				const modelSurface_t *surface = model->Surface( i );
				if ( surface == NULL || surface->shader == NULL || surface->shader->IsDedicatedCollisionSurface() ) {
					continue;
				}
				const srfTriangles_t *tri = surface->geometry;
				if ( tri == NULL ) {
					continue;
				}

				mapTri_t	mapTri;
				memset( &mapTri, 0, sizeof( mapTri ) );
				mapTri.material = surface->shader;
				// don't let discretes (autosprites, etc) merge together
				if ( mapTri.material->IsDiscrete() ) {
					mapTri.mergeGroup = (void *)surface;
				}
				for ( int j = 0 ; j < tri->numIndexes ; j += 3 ) {
					for ( int k = 0 ; k < 3 ; k++ ) {
						idVec3 v = tri->verts[tri->indexes[j+k]].xyz;
						mapTri.v[ k ] = tri->verts[ tri->indexes[ j + k ] ];

						mapTri.v[k].xyz = v * axis + origin;

						mapTri.v[k].normal = tri->verts[tri->indexes[j+k]].normal * axis;
						mapTri.v[k].st = tri->verts[tri->indexes[j+k]].st;
					}
					AddMapTriToAreas( &mapTri, e, true );
				}
			}
		}
	}

	EndAreaGroupIndex();
}

//============================================================================

/*
=================
ClipTriByLight

Carves a triangle by the frustom planes of a light, producing
a (possibly empty) list of triangles on the inside and outside.

The original triangle is not modified.

If no clipping is required, the result will be a copy of the original.

If clipping was required, the outside fragments will be planar clips, which
will benefit from re-optimization.
=================
*/
static void ClipTriByLight( const mapLight_t *light, const mapTri_t *tri, 
						   mapTri_t **in, mapTri_t **out ) {
	idWinding	*inside, *oldInside;
	idWinding	*outside[6];
	bool	hasOutside;
	int			i;

	*in = NULL;
	*out = NULL;

	// clip this winding to the light
	inside = WindingForTri( tri );
	hasOutside = false;
	for ( i = 0 ; i < 6 ; i++ ) {
		oldInside = inside;
		if ( oldInside ) {
			oldInside->Split( light->def.frustum[i], 0, &outside[i], &inside );
			delete oldInside;
		}
		else {
			outside[i] = NULL;
		}
		if ( outside[i] ) {
			hasOutside = true;
		}
	}

	if ( !inside ) {
		// the entire winding is outside this light

		// free the clipped fragments
		for ( i = 0 ; i < 6 ; i++ ) {
			if ( outside[i] ) {
				delete outside[i];
			}
		}

		*out = CopyMapTri( tri );
		(*out)->next = NULL;

		return;
	}

	if ( !hasOutside ) {
		// the entire winding is inside this light

		// free the inside copy
		delete inside;

		*in = CopyMapTri( tri );
		(*in)->next = NULL;

		return;
	}

	// the winding is split
	*in = WindingToTriList( inside, tri );
	delete inside;

	// combine all the outside fragments
	for ( i = 0 ; i < 6 ; i++ ) {
		if ( outside[i] ) {
			mapTri_t	*list;

			list = WindingToTriList( outside[i], tri );
			delete outside[i];
			*out = MergeTriLists( *out, list );
		}
	}
}

/*
=================
BoundOptimizeGroup
=================
*/
static void BoundOptimizeGroup( optimizeGroup_t *group ) {
	group->bounds.Clear();
	for ( mapTri_t *tri = group->triList ; tri ; tri = tri->next ) {
		group->bounds.AddPoint( tri->v[0].xyz );
		group->bounds.AddPoint( tri->v[1].xyz );
		group->bounds.AddPoint( tri->v[2].xyz );
	}
}

/*
====================
BuildLightShadows

Build the beam tree and shadow volume surface for a light
====================
*/
static void BuildLightShadows( uEntity_t *e, mapLight_t *light ) {
	int			i;
	optimizeGroup_t	*group;
	mapTri_t	*tri;
	mapTri_t	*shadowers;
	optimizeGroup_t		*shadowerGroups;
	idVec3		lightOrigin;
	bool		hasPerforatedSurface = false;

	//
	// build a group list of all the triangles that will contribute to
	// the optimized shadow volume, leaving the original triangles alone
	//


	// shadowers will contain all the triangles that will contribute to the
	// shadow volume
	shadowerGroups = NULL;
	lightOrigin = light->def.globalLightOrigin;

	// There is one shadower group per plane. Finding it by plane, and appending
	// at remembered tails, keeps a light over thousands of curved-surface
	// planes linear instead of rescanning the groups and their lists for every
	// fragment (issue #209). Groups and triangle order are unchanged.
	idHashIndex					shadowerByPlane;
	idList<optimizeGroup_t *>	shadowerList;
	idList<mapTri_t *>			shadowerTails;
	shadowerByPlane.Clear( 4096, 4096 );

	// if the light is no-shadows, don't add any surfaces
	// to the beam tree at all
	if ( !light->def.parms.noShadows
		&& light->def.lightShader->LightCastsShadows() ) {
		for ( i = 0 ; i < e->numAreas ; i++ ) {
			for ( group = e->areas[i].groups ; group ; group = group->nextGroup ) {
				// if the surface doesn't cast shadows, skip it
				if ( !group->material->SurfaceCastsShadow() ) {
					continue;
				}

				// if the group doesn't face away from the light, it
				// won't contribute to the shadow volume
				if ( dmapGlobals.mapPlanes[ group->planeNum ].Distance( lightOrigin ) > 0 ) {
					continue;
				}

				// if the group bounds doesn't intersect the light bounds,
				// skip it
				if ( !group->bounds.IntersectsBounds( light->def.frustumTris->bounds ) ) {
					continue;
				}

				// build up a list of the triangle fragments inside the
				// light frustum
				shadowers = NULL;
				mapTri_t *shadowersLast = NULL;
				for ( tri = group->triList ; tri ; tri = tri->next ) {
					mapTri_t	*in, *out;

					// clip it to the light frustum
					ClipTriByLight( light, tri, &in, &out );
					FreeTriList( out );
					if ( in ) {
						if ( shadowersLast ) {
							shadowersLast->next = in;
						} else {
							shadowers = in;
						}
						shadowersLast = LastTri( in );
					}
				}

				// if we didn't get any out of this group, we don't
				// need to create a new group in the shadower list
				if ( !shadowers ) {
					continue;
				}

				// find a group in shadowerGroups to add these to
				// we will ignore everything but planenum, and we
				// can merge across areas
				optimizeGroup_t	*check = NULL;
				int				checkIndex;

				for ( checkIndex = shadowerByPlane.First( group->planeNum ) ; checkIndex != -1 ; checkIndex = shadowerByPlane.Next( checkIndex ) ) {
					if ( shadowerList[checkIndex]->planeNum == group->planeNum ) {
						check = shadowerList[checkIndex];
						break;
					}
				}
				if ( !check ) {
					check = (optimizeGroup_t *)Mem_Alloc( sizeof( *check ) );
					*check = *group;
					check->triList = NULL;
					check->nextGroup = shadowerGroups;
					shadowerGroups = check;
					checkIndex = shadowerList.Append( check );
					shadowerTails.Append( NULL );
					shadowerByPlane.Add( group->planeNum, checkIndex );
				}

				// if any surface is a shadow-casting perforated or translucent surface, we
				// can't use the face removal optimizations because we can see through
				// some of the faces
				if ( group->material->Coverage() != MC_OPAQUE ) {
					hasPerforatedSurface = true;
				}

				if ( shadowerTails[checkIndex] ) {
					shadowerTails[checkIndex]->next = shadowers;
				} else {
					check->triList = shadowers;
				}
				shadowerTails[checkIndex] = shadowersLast;
			}
		}
	}

	// take the shadower group list and create a beam tree and shadow volume
	light->shadowTris = CreateLightShadow( shadowerGroups, light );

	if ( light->shadowTris && hasPerforatedSurface ) {
		// can't ever remove front faces, because we can see through some of them
		light->shadowTris->numShadowIndexesNoCaps = light->shadowTris->numShadowIndexesNoFrontCaps = 
			light->shadowTris->numIndexes;
	}

	// we don't need the original shadower triangles for anything else
	FreeOptimizeGroupList( shadowerGroups );
}


/*
====================
CarveGroupsByLight

Divide each group into an inside group and an outside group, based
on which fragments are illuminated by the light's beam tree
====================
*/
static void CarveGroupsByLight( uEntity_t *e, mapLight_t *light ) {
	int			i;
	optimizeGroup_t	*group, *newGroup, *carvedGroups, *nextGroup;
	mapTri_t	*tri, *inside, *outside;
	uArea_t		*area;

	for ( i = 0 ; i < e->numAreas ; i++ ) {
		area = &e->areas[i];
		carvedGroups = NULL;

		// we will be either freeing or reassigning the groups as we go
		for ( group = area->groups ; group ; group = nextGroup ) {
			nextGroup = group->nextGroup;
			// if the surface doesn't get lit, don't carve it up
			if ( ( light->def.lightShader->IsFogLight() && !group->material->ReceivesFog() )
				|| ( !light->def.lightShader->IsFogLight() && !group->material->ReceivesLighting() ) 
				|| !group->bounds.IntersectsBounds( light->def.frustumTris->bounds ) ) {

				group->nextGroup = carvedGroups;
				carvedGroups = group;
				continue;
			}

			if ( group->numGroupLights == MAX_GROUP_LIGHTS ) {
				common->Error( "MAX_GROUP_LIGHTS around %f %f %f",
					 group->triList->v[0].xyz[0], group->triList->v[0].xyz[1], group->triList->v[0].xyz[2] );
			}

			// if the group doesn't face the light,
			// it won't get carved at all
			if ( !light->def.lightShader->LightEffectsBackSides() &&
				!group->material->ReceivesLightingOnBackSides() &&
				dmapGlobals.mapPlanes[ group->planeNum ].Distance( light->def.parms.origin ) <= 0  ) {

				group->nextGroup = carvedGroups;
				carvedGroups = group;
				continue;
			}

			// split into lists for hit-by-light, and not-hit-by-light
			inside = NULL;
			outside = NULL;
			mapTri_t *insideTail = NULL, *outsideTail = NULL;

			for ( tri = group->triList ; tri ; tri = tri->next ) {
				mapTri_t	*in, *out;

				ClipTriByLight( light, tri, &in, &out );
				AppendTriList( &inside, &insideTail, in );
				AppendTriList( &outside, &outsideTail, out );
			}

			if ( inside ) {
				newGroup = (optimizeGroup_t *)Mem_Alloc( sizeof( *newGroup ) );
				*newGroup = *group;
				newGroup->groupLights[newGroup->numGroupLights] = light;
				newGroup->numGroupLights++;
				newGroup->triList = inside;
				newGroup->nextGroup = carvedGroups;
				carvedGroups = newGroup;
			}

			if ( outside ) {
				newGroup = (optimizeGroup_t *)Mem_Alloc( sizeof( *newGroup ) );
				*newGroup = *group;
				newGroup->triList = outside;
				newGroup->nextGroup = carvedGroups;
				carvedGroups = newGroup;
			}

			// free the original
			group->nextGroup = NULL;
			FreeOptimizeGroupList( group );
		}

		// replace this area's group list with the new one
		area->groups = carvedGroups;
	}
}

/*
=====================
Prelight

Break optimize groups up into additional groups at light boundaries, so
optimization won't cross light bounds
=====================
*/
void Prelight( uEntity_t *e ) {
	int			i;
	int			start, end;
	mapLight_t	*light;

	// don't prelight anything but the world entity
	if ( dmapGlobals.entityNum != 0 ) {
		return;
	}
	
	if ( dmapGlobals.shadowOptLevel > 0 || !dmapGlobals.noLightCarve ) {
		// calc bounds for all the groups to speed things up
		for ( i = 0 ; i < e->numAreas ; i++ ) {
			uArea_t *area = &e->areas[i];

			for ( optimizeGroup_t *group = area->groups ; group ; group = group->nextGroup ) {
				BoundOptimizeGroup( group );
			}
		}
	}

	if ( dmapGlobals.shadowOptLevel > 0 ) {
		common->Printf( "----- BuildLightShadows -----\n" );
		start = Sys_Milliseconds();

		for ( i = 0 ; i < dmapGlobals.mapLights.Num() ; i++ ) {
			light = dmapGlobals.mapLights[i];
			BuildLightShadows( e, light );
		}

		end = Sys_Milliseconds();
		common->Printf( "%5.1f seconds for BuildLightShadows\n", ( end - start ) / 1000.0 );
	}


	if ( !dmapGlobals.noLightCarve ) {
		common->Printf( "----- CarveGroupsByLight -----\n" );
		start = Sys_Milliseconds();
		// now subdivide the optimize groups into additional groups for
		// each light that illuminates them
		for ( i = 0 ; i < dmapGlobals.mapLights.Num() ; i++ ) {
			light = dmapGlobals.mapLights[i];
			CarveGroupsByLight( e, light );
		}

		end = Sys_Milliseconds();
		common->Printf( "%5.1f seconds for CarveGroupsByLight\n", ( end - start ) / 1000.0 );
	}

}



