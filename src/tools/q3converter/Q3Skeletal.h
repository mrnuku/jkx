// Copyright (C) 2026 JKX
#ifndef __Q3_CONVERTER_SKELETAL_H__
#define __Q3_CONVERTER_SKELETAL_H__

#include "Q3Bsp.h"

class idFile;

namespace q3converter {

// GLM/GLA layout and compressed pose references are recorded in the JKX
// skeletal conversion provenance. This view borrows the caller's bytes.
struct glaBone_t {
	char  name[ 64 ];
	int	  parent;
	float bind[ 3 ][ 4 ];
	float inverseBind[ 3 ][ 4 ];
};

struct glaPose_t {
	float rotation[ 4 ]; // W, X, Y, Z
	float translation[ 3 ];
};

class glaView_t {
public:
	static const int MAX_BONES = 256;
	bool Open( const unsigned char *data, int length, const bspSettings_t &limits = bspSettings_t( ),
			   float scale = 1.0f );

	// The mesh inherits the same units as bone translations and bolt offsets.
	float ImportScale( ) const {
		return importScale;
	}
	// Raven's built-in one-bone, one-frame identity skeleton.
	bool OpenDefault( const bspSettings_t &limits = bspSettings_t( ) );
	bool IsDefault( ) const;
	int BoneCount( ) const;
	int FrameCount( ) const;
	bool ReadBone( int bone, glaBone_t &out ) const;
	bool ReadLocalPose( int frame, int bone, glaPose_t &out ) const;

private:
	float importScale = 1.0f;
	bool ReadPose( int frame, int bone, glaPose_t &out ) const;
	bool				 defaultSkeleton = false;
	const unsigned char *bytes		 = NULL;
	int					 bones		 = 0;
	int					 frames		 = 0;
	uint32_t			 frameOffset = 0;
	uint32_t			 poolOffset	 = 0;
	uint32_t			 poolCount	 = 0;
	uint32_t			 boneOffsets[ MAX_BONES ];
};

struct glmSurface_t {
	char	 name[ 64 ];
	char	 shader[ 64 ];
	int		 parent;
	uint32_t flags;
	int		 vertices;
	int		 triangles;
};

struct glmVertex_t {
	float position[ 3 ];
	float normal[ 3 ];
	float uv[ 2 ];
	int	  weightCount;
	int	  bones[ 4 ];
	float weights[ 4 ];
};

class glmView_t {
public:
	static const int MAX_SURFACES = 1024;
	// Resolve the skeleton dependency before validating the mesh against it.
	static const char *SourceAnimation( const unsigned char *data, int length );
	bool Open( const unsigned char *data, int length, const glaView_t &skeleton,
			   const bspSettings_t &limits = bspSettings_t( ) );
	const char *AnimationPath( ) const;
	int SurfaceCount( ) const;
	int BoneCount( ) const;
	int LodCount( ) const;
	// Ghoul2 clamps requests above the last authored mesh level.
	bool SelectLod( int requested );
	bool ReadSurface( int surface, glmSurface_t &out ) const;
	bool ReadVertex( int surface, int vertex, glmVertex_t &out ) const;
	bool ReadTriangle( int surface, int triangle, uint32_t ( &out )[ 3 ] ) const;

private:
	float				 importScale = 1.0f;
	const unsigned char *bytes	  = NULL;
	int					 surfaces = 0;
	int					 lods	  = 0;
	uint32_t			 hierarchyOffsets[ MAX_SURFACES ];
	uint32_t			 surfaceOffsets[ MAX_SURFACES ];
};

// A bolt origin defaults to vertex 2. Callers needing its axes can also skin vertices 0 and 1.
struct ravenTagInfluence_t {
	char   joint[ 64 ];
	idVec3 offset;
	float  weight;
};

int ReadRavenTagOrigin( const glmView_t &mesh, const glaView_t &skeleton, int surfaceIndex,
						ravenTagInfluence_t ( &influences )[ 4 ], int vertexIndex = 2 );

struct ravenRigidTag_t {
	int	   bone			  = -1; // Source GLA bone index.
	double origin[ 3 ]	  = { };
	double axis[ 3 ][ 3 ] = { }; // Each row is one tag axis in native joint space.
};

// Read one Raven tag surface without including it in the exported render mesh.
bool ReadRavenRigidTag( const glmView_t &mesh, const glaView_t &skeleton, int surfaceIndex, ravenRigidTag_t &out );
bool ReadRavenRigidSurfaceBolt( const glmView_t &mesh, const glaView_t &skeleton, int surfaceIndex,
								ravenRigidTag_t &out );

struct ravenSkinEntry_t {
	char surface[ 64 ];
	char shader[ 256 ];
};

bool ReadRavenSkin( const unsigned char *data, int length, idList<ravenSkinEntry_t> &out );
const char *RavenSurfaceShader( const glmSurface_t &surface, const idList<ravenSkinEntry_t> &skin, bool *hidden = NULL,
								const char *unlisted = NULL );

// Writes an unbound experimental AF for the retail JK2 humanoid.
bool WriteRavenHumanoidAF( idFile &file, const glaView_t &skeleton, const char *name );

// Source-bone indices with anatomical parents, before inserting the native synthetic root.
bool RavenHumanoidParents( const glaView_t &skeleton, int ( &parents )[ glaView_t::MAX_BONES ] );

bool WriteMd5Mesh( idFile &file, const glmView_t &mesh, const glaView_t &skeleton,
				   const bspSettings_t &limits = bspSettings_t( ), const char *const *materials = NULL,
				   bool anatomicalHumanoid = false, const float *modelScale = NULL );

struct ravenClip_t {
	int first;
	int count;
	int loopFrames;
	int frameRate; // Negative source rates play the range in reverse.
};

bool ReadRavenClip( const unsigned char *data, int length, const char *name, int totalFrames, ravenClip_t &out );

struct ravenNamedClip_t {
	idStr		name;
	ravenClip_t clip;
};

bool ReadRavenAnimationTable( const unsigned char *data, int length, int totalFrames, idList<ravenNamedClip_t> &out,
							  idStr &invalidClip );
int Md5AnimationRadiusClass( const glmView_t &mesh, const glaView_t &skeleton );

bool WriteMd5Anim( idFile &file, const glmView_t &mesh, const glaView_t &skeleton, int first, int count, int frameRate,
				   const bspSettings_t &limits = bspSettings_t( ), float rootSpeed = 0.0f,
				   bool anatomicalHumanoid = false, int sharedRadius = 0, bool closeCycle = false );

struct md3TagPose_t;
struct surfaceMesh_t;

// Optional rigid pieces bind to independent hand-space tracks, one per trailing mesh.
struct md3WeaponPart_t {
	const char		   *joint;
	const md3TagPose_t *poses;
};

// Rigid weapon with fixed origin, animated tag_weapon and a local tag_flash.
bool WriteMd5TaggedWeaponMesh( idFile &file, const surfaceMesh_t *meshes, int meshCount, const char *const *materials,
							   const md3TagPose_t &weapon, const md3TagPose_t &flash, const bspSettings_t &limits,
							   const md3WeaponPart_t *parts = NULL, int partCount = 0 );
bool WriteMd5TaggedWeaponAnim( idFile &file, const surfaceMesh_t *meshes, int meshCount, const md3TagPose_t *weapon,
							   int count, const md3TagPose_t &flash, int frameRate, const bspSettings_t &limits,
							   const md3WeaponPart_t *parts = NULL, int partCount = 0 );

} // namespace q3converter

#endif
