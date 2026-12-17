// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright 2026 ra2-decomp contributors
// Copyright 2025 Electronic Arts Inc.; 2026 OpenTS contributors
// Derived from Electronic Arts source code; EA's GPL Section 7 terms apply (COPYING.md).

#include "always.h"
#include "geometry.h"
#include "rect.h"
#include "_voxel.h"
#include "globals.h"
#include "inline.h"
#include "matrix3d.h"
#include "objtype.h"
#include "quat.h"
#include "ramp.hh"

// SYNTHETIC: GAMEMD 0x00754910 SYMBOL
// _$E2
// SYNTHETIC: GAMEMD 0x00754940 SYMBOL
// _$E5
// SYNTHETIC: GAMEMD 0x00754960 SYMBOL
// _$E8
// SYNTHETIC: GAMEMD 0x00754980 SYMBOL
// _$E11
// SYNTHETIC: GAMEMD 0x007549A0 SYMBOL
// _$E14
// SYNTHETIC: GAMEMD 0x007549C0 SYMBOL
// _$E17
// SYNTHETIC: GAMEMD 0x007549E0 SYMBOL
// _$E20
// SYNTHETIC: GAMEMD 0x00754A20 SYMBOL
// _$E23
// SYNTHETIC: GAMEMD 0x00754A50 SYMBOL
// _$E26
// SYNTHETIC: GAMEMD 0x00754A80 SYMBOL
// _$E29
// SYNTHETIC: GAMEMD 0x00754AB0 SYMBOL
// _$E32
// SYNTHETIC: GAMEMD 0x00754AC0 SYMBOL
// _$E35
// SYNTHETIC: GAMEMD 0x00754AE0 SYMBOL
// _$E38
// SYNTHETIC: GAMEMD 0x00754B00 SYMBOL
// _$E41

float ExtraLightTiltAngles[6] = { 0.0, 0.08726389, 0.17452778, 0.26179168, 0.17452778, 0.08726389 };

int SomeNumbers[17] = { 0, 1, 2, 3, 4, 5, 6, 7, 8, 5, 6, 7, 8, 9, 10, 11, 12 };

#pragma warning(disable : 4305)

Matrix3D VoxelScreenSlopeTransforms[RAMP_COUNT];

Matrix3D VoxelSlopeTransforms[RAMP_COUNT];

Quaternion ScreenRampQuaternionTable[RAMP_COUNT];

Quaternion VoxelSlopeQuats[RAMP_COUNT];

Matrix3D BounceMatrix[4];

Matrix3D IsometricViewMatrix;

Vector3 VoxelLightingDirections[256];

Vector3 LightElevationAxes[256];

// SYNTHETIC: GAMEMD 0x00754B20 SYMBOL
// _$E52
// SYNTHETIC: GAMEMD 0x00754B30 SYMBOL
// _$E55
// SYNTHETIC: GAMEMD 0x00754B40 SYMBOL
// _$E58
// SYNTHETIC: GAMEMD 0x00754B70 SYMBOL
// _$E61
// SYNTHETIC: GAMEMD 0x00754BA0 SYMBOL
// _$E64
// SYNTHETIC: GAMEMD 0x00754BB0 SYMBOL
// _$E67
// SYNTHETIC: GAMEMD 0x00754BC0 SYMBOL
// _$E70
// SYNTHETIC: GAMEMD 0x00754BD0 SYMBOL
// _$E73

// FUNCTION: GAMEMD 0x00754BE0
Matrix3D Get_Isometric_View_Matrix(void)
{
	return(IsometricViewMatrix);
}

// FUNCTION: GAMEMD 0x00754C00
void Set_Voxel_Light_Angle(float angle)
{
	Matrix3D mtx(true);
	VoxelLightRot = angle;
	mtx.Rotate_Y(angle);
	VoxelLightingVector = mtx * Vector3(-0.707106f, -0.707106f, 0);
	VoxelShadowLightVector = Vector3(-6 * VoxelLightingVector.X, 0, 0);
}

// FUNCTION: GAMEMD 0x00754CB0
void Init_Voxel_Matrices(void)
{
	float slope_angle = AXIS_RAMP_RAD;
	float slope_diag_angle = TILE_DIAGONAL_RAMP_RAD;

	const double pi = 3.1415;

	Vector3 north_east = Matrix3D(Vector3(0, 0, 1), pi / 4) * Vector3(1, 0, 0);
	Vector3 north_west = Matrix3D(Vector3(0, 0, 1), 3 * pi / 4) * Vector3(1, 0, 0);
	Vector3 south_west = Matrix3D(Vector3(0, 0, 1), 5 * pi / 4) * Vector3(1, 0, 0);
	Vector3 south_east = Matrix3D(Vector3(0, 0, 1), 7 * pi / 4) * Vector3(1, 0, 0);

	Vector3 east(1, 0, 0);
	Vector3 north(0, 1, 0);
	Vector3 west(-1, 0, 0);
	Vector3 south(0, -1, 0);

	VoxelScreenSlopeTransforms[0].Make_Identity();

	VoxelScreenSlopeTransforms[1] = Matrix3D(5 * pi / 4, slope_diag_angle);
	VoxelScreenSlopeTransforms[2] = Matrix3D(3 * pi / 4, slope_diag_angle);
	VoxelScreenSlopeTransforms[3] = Matrix3D(pi / 4, slope_diag_angle);
	VoxelScreenSlopeTransforms[4] = Matrix3D(7 * pi / 4, slope_diag_angle);

	ScreenRampQuaternionTable[1] = Axis_To_Quat(south_west, slope_diag_angle);
	ScreenRampQuaternionTable[2] = Axis_To_Quat(north_west, slope_diag_angle);
	ScreenRampQuaternionTable[3] = Axis_To_Quat(north_east, slope_diag_angle);
	ScreenRampQuaternionTable[4] = Axis_To_Quat(south_east, slope_diag_angle);

	VoxelScreenSlopeTransforms[5] = Matrix3D(pi, slope_angle);
	VoxelScreenSlopeTransforms[6] = Matrix3D(pi / 2, slope_angle);
	VoxelScreenSlopeTransforms[7] = Matrix3D(0.0, slope_angle);
	VoxelScreenSlopeTransforms[8] = Matrix3D(3 * pi / 2, slope_angle);

	ScreenRampQuaternionTable[5] = Axis_To_Quat(west, slope_angle);
	ScreenRampQuaternionTable[6] = Axis_To_Quat(north, slope_angle);
	ScreenRampQuaternionTable[7] = Axis_To_Quat(east, slope_angle);
	ScreenRampQuaternionTable[8] = Axis_To_Quat(south, slope_angle);

	VoxelScreenSlopeTransforms[9] = Matrix3D(pi, slope_angle);
	VoxelScreenSlopeTransforms[10] = Matrix3D(pi / 2, slope_angle);
	VoxelScreenSlopeTransforms[11] = Matrix3D(0.0, slope_angle);
	VoxelScreenSlopeTransforms[12] = Matrix3D(3 * pi / 2, slope_angle);

	ScreenRampQuaternionTable[9] = Axis_To_Quat(west, slope_angle);
	ScreenRampQuaternionTable[10] = Axis_To_Quat(north, slope_angle);
	ScreenRampQuaternionTable[11] = Axis_To_Quat(east, slope_angle);
	ScreenRampQuaternionTable[12] = Axis_To_Quat(south, slope_angle);

	VoxelScreenSlopeTransforms[13] = Matrix3D(pi, slope_diag_angle);
	VoxelScreenSlopeTransforms[14] = Matrix3D(pi / 2, slope_diag_angle);
	VoxelScreenSlopeTransforms[15] = Matrix3D(0.0, slope_diag_angle);
	VoxelScreenSlopeTransforms[16] = Matrix3D(3 * pi / 2, slope_diag_angle);

	ScreenRampQuaternionTable[13] = Axis_To_Quat(west, slope_diag_angle);
	ScreenRampQuaternionTable[14] = Axis_To_Quat(north, slope_diag_angle);
	ScreenRampQuaternionTable[15] = Axis_To_Quat(east, slope_diag_angle);
	ScreenRampQuaternionTable[16] = Axis_To_Quat(south, slope_diag_angle);

	VoxelScreenSlopeTransforms[17].Make_Identity();
	VoxelScreenSlopeTransforms[18].Make_Identity();
	VoxelScreenSlopeTransforms[19].Make_Identity();
	VoxelScreenSlopeTransforms[20].Make_Identity();

	ScreenRampQuaternionTable[17].Make_Identity();
	ScreenRampQuaternionTable[18].Make_Identity();
	ScreenRampQuaternionTable[19].Make_Identity();
	ScreenRampQuaternionTable[20].Make_Identity();

	for (int i = 0; i < ARRAY_SIZE(VoxelLightingDirections); i++) {
		Matrix3D direction_matrix;
		direction_matrix.Make_Identity();
		float theta = i * (float)(2 * pi / 256);
		direction_matrix.Rotate_Z(theta);

		Vector3 & direction_vec = VoxelLightingDirections[i];
		Vector3 & tilt_vec = LightElevationAxes[i];

		direction_vec = direction_matrix * Vector3(1, 0, 0);

		tilt_vec = Vector3::Cross_Product(VoxelLightingDirections[i], Vector3(0, 0, 1));

		Matrix3D tilt_matrix(tilt_vec, VoxelLightRot);
		direction_vec = tilt_matrix * direction_vec;
	}

	VoxelSlopeTransforms[0].Make_Identity();

	VoxelSlopeTransforms[1] = Matrix3D(3 * pi / 2, slope_diag_angle);
	VoxelSlopeTransforms[2] = Matrix3D(pi, slope_diag_angle);
	VoxelSlopeTransforms[3] = Matrix3D(pi / 2, slope_diag_angle);
	VoxelSlopeTransforms[4] = Matrix3D(0.0, slope_diag_angle);

	VoxelSlopeTransforms[5] = Matrix3D(5 * pi / 4, slope_angle);
	VoxelSlopeTransforms[6] = Matrix3D(3 * pi / 4, slope_angle);
	VoxelSlopeTransforms[7] = Matrix3D(pi / 4, slope_angle);
	VoxelSlopeTransforms[8] = Matrix3D(7 * pi / 4, slope_angle);

	VoxelSlopeTransforms[9] = Matrix3D(5 * pi / 4, slope_angle);
	VoxelSlopeTransforms[10] = Matrix3D(3 * pi / 4, slope_angle);
	VoxelSlopeTransforms[11] = Matrix3D(pi / 4, slope_angle);
	VoxelSlopeTransforms[12] = Matrix3D(7 * pi / 4, slope_angle);

	VoxelSlopeTransforms[13] = Matrix3D(5 * pi / 4, slope_diag_angle);
	VoxelSlopeTransforms[14] = Matrix3D(3 * pi / 4, slope_diag_angle);
	VoxelSlopeTransforms[15] = Matrix3D(pi / 4, slope_diag_angle);
	VoxelSlopeTransforms[16] = Matrix3D(7 * pi / 4, slope_diag_angle);

	VoxelSlopeQuats[0].Make_Identity();

	VoxelSlopeQuats[1] = Axis_To_Quat(south, slope_diag_angle);
	VoxelSlopeQuats[2] = Axis_To_Quat(west, slope_diag_angle);
	VoxelSlopeQuats[3] = Axis_To_Quat(north, slope_diag_angle);
	VoxelSlopeQuats[4] = Axis_To_Quat(east, slope_diag_angle);

	VoxelSlopeQuats[5] = Axis_To_Quat(south_west, slope_angle);
	VoxelSlopeQuats[6] = Axis_To_Quat(north_west, slope_angle);
	VoxelSlopeQuats[7] = Axis_To_Quat(north_east, slope_angle);
	VoxelSlopeQuats[8] = Axis_To_Quat(south_east, slope_angle);

	VoxelSlopeQuats[9] = Axis_To_Quat(south_west, slope_angle);
	VoxelSlopeQuats[10] = Axis_To_Quat(north_west, slope_angle);
	VoxelSlopeQuats[11] = Axis_To_Quat(north_east, slope_angle);
	VoxelSlopeQuats[12] = Axis_To_Quat(south_east, slope_angle);

	VoxelSlopeQuats[13] = Axis_To_Quat(south_west, slope_diag_angle);
	VoxelSlopeQuats[14] = Axis_To_Quat(north_west, slope_diag_angle);
	VoxelSlopeQuats[15] = Axis_To_Quat(north_east, slope_diag_angle);
	VoxelSlopeQuats[16] = Axis_To_Quat(south_east, slope_diag_angle);

	VoxelSlopeTransforms[17].Make_Identity();
	VoxelSlopeTransforms[18].Make_Identity();
	VoxelSlopeTransforms[19].Make_Identity();
	VoxelSlopeTransforms[20].Make_Identity();

	VoxelSlopeQuats[17].Make_Identity();
	VoxelSlopeQuats[18].Make_Identity();
	VoxelSlopeQuats[19].Make_Identity();
	VoxelSlopeQuats[20].Make_Identity();

	IsometricViewMatrix.Make_Identity();
	IsometricViewMatrix.Rotate_X(-RADIANS_60);
	IsometricViewMatrix.Rotate_Z(-ISO_ANGLE_Z);

	for (int j = 0; j < ARRAY_SIZE(BounceMatrix); j++) {
		BounceMatrix[j].Make_Identity();
	}

	BounceMatrix[0][1].Y = -1.0;

	BounceMatrix[1][0].X = 0.0;
	BounceMatrix[1][0].Y = 1.0;
	BounceMatrix[1][1].X = 1.0;
	BounceMatrix[1][1].Y = 0.0;

	BounceMatrix[2][0].X = -1.0;

	BounceMatrix[3][0].X = 0.0;
	BounceMatrix[3][0].Y = -1.0;
	BounceMatrix[3][1].X = -1.0;
	BounceMatrix[3][1].Y = 0.0;
}

// FUNCTION: GAMEMD 0x00755990
void Get_Screen_Slope_Matrix(int ramp, Matrix3D & matrix)
{
	matrix = VoxelScreenSlopeTransforms[ramp];
}

// FUNCTION: GAMEMD 0x007559B0
Matrix3D Get_Slope_Matrix(int ramp)
{
	return(VoxelSlopeTransforms[ramp]);
}

// FUNCTION: GAMEMD 0x007559D0
void Get_Screen_Slope_Transition_Matrix(int oldramp, int newramp, Matrix3D & matrix, double time)
{
	if (oldramp == newramp) {
		Get_Screen_Slope_Matrix(newramp, matrix);
	} else {
		matrix = Build_Matrix3D(Slerp(ScreenRampQuaternionTable[oldramp], ScreenRampQuaternionTable[newramp], time));
	}
}

// FUNCTION: GAMEMD 0x00755A40
Matrix3D Get_Slope_Transition_Matrix(int oldramp, int newramp, double time)
{
	if (oldramp != newramp) {
		return(Build_Matrix3D(Slerp(VoxelSlopeQuats[oldramp], VoxelSlopeQuats[newramp], time)));
	} else {
		return(VoxelSlopeTransforms[newramp]);
	}
}

// FUNCTION: GAMEMD 0x00755AC0
int Get_Some_Voxel_Number(int index)
{
	return(SomeNumbers[index]);
}

// FUNCTION: GAMEMD 0x00755AD0
unsigned char _Direction256(Coord const & coord1, Coord const & coord2)
{
	DirType dir = Direction(coord1, coord2);
	unsigned char facing = DIR_NE - dir.As_Dir256();
	return(facing);
}

// FUNCTION: GAMEMD 0x00755B30
void Apply_Light_Transform(Matrix3D & matrix, int axis, int angle)
{
	Matrix3D mtx(LightElevationAxes[axis], ExtraLightTiltAngles[angle]);
	matrix = matrix * mtx;
	matrix.Translate(-3 * VoxelLightingDirections[axis]);
	matrix.Translate(0, 0, 3);
}

// FUNCTION: GAMEMD 0x00755BF0
Vector3 Get_Light_Vector(Dir256 dir, int)
{
	Vector3& vec = VoxelLightingDirections[dir];
	return(Vector3(vec.X * 1.5f, vec.Y * 1.5f, vec.Z * 1.5f));
}

// FUNCTION: GAMEMD 0x00755C50
void __fastcall Game_DestroyVoxelCaches(void)
{
	ObjectTypeClass::Clear_Voxel_Indexes();
}

// FUNCTION: GAMEMD 0x00755C60
Matrix3D Get_Bounce_Matrix(FacingType facing)
{
	if (facing >= FACING_S) {
		facing = FacingType(facing - FACING_S);
	}
	return(BounceMatrix[facing]);
}
