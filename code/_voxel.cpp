/*******************************************************************************
 *                                O P E N  T S
 *******************************************************************************
 * SPDX-License-Identifier: GPL-3.0-or-later
 * Copyright 2026 OpenTS contributors
 *
 * See LICENSE.md for applicable additional terms and warranty disclaimers.
 ******************************************************************************/

#include "always.h"

#include "_voxel.h"

#include "matrix3d.h"
#include "stbuffer.h"
#include "voxel.h"

bool UseVoxelCache;
Vector3 VoxelShadowLightVector;
float VoxelLightAzimuth;
float VoxelLightAngle;
float VoxelShadowOffset;
Vector3 VoxelLightSource;
float VoxelCameraAngle;
Matrix3D VoxelCameraMatrix;
StaticBufferClass VoxelStaticBuffer(2000000);

/// Both use the truncated pi the voxel code carries, not M_PI.
const float DefaultLightAngle = Voxel_Degrees_To_Radians(45.0f);
const float DefaultCameraAngle = (float)(55 * (3.1415 / 180.0));


/// <summary>
/// Sets the voxel light direction and shadow offset.
/// The angles are in radians. Cached voxel renderings are discarded only when one of the
/// three values differs from the value already in effect.
/// </summary>
void Set_Voxel_Light_Angle(float azimuth, float elevation, float shadow_offset)
{
	if (VoxelLightAzimuth == azimuth
		&& VoxelLightAngle == elevation
		&& VoxelShadowOffset == shadow_offset) {
		return;
	}

	Matrix3D mtx(true);
	VoxelLightAzimuth = azimuth;
	VoxelLightAngle = elevation;
	VoxelShadowOffset = shadow_offset;
	mtx.Rotate_Z(azimuth);
	mtx.Rotate_Y(elevation);
	VoxelLightSource = mtx * Vector3(-1, 0, 0);
	VoxelShadowLightVector = Vector3(-shadow_offset * VoxelLightSource.X, -shadow_offset * VoxelLightSource.Y, 0);
	Init_Voxel_Light_Directions();
	Clear_Voxel_Indexes();
}
