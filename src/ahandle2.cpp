// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright 2026 ra2-decomp contributors
// Copyright 2025 Electronic Arts Inc.; 2026 OpenTS contributors
// Derived from Electronic Arts source code; EA's GPL Section 7 terms apply (COPYING.md).

#include "always.h"
#include "globals.h"
#include "geometry.h"
#include "ahandle.h"
#include <ctype.h>
#include <math.h>
#include "dsaudio.h"
#include "assert.h"
#include "goptions.h"

// SYNTHETIC: GAMEMD 0x00412660 SYMBOL
// _$E2
// SYNTHETIC: GAMEMD 0x00412690 SYMBOL
// _$E5
// SYNTHETIC: GAMEMD 0x004126B0 SYMBOL
// _$E8
// SYNTHETIC: GAMEMD 0x004126D0 SYMBOL
// _$E11
// SYNTHETIC: GAMEMD 0x004126F0 SYMBOL
// _$E14
// SYNTHETIC: GAMEMD 0x00412710 SYMBOL
// _$E17
// SYNTHETIC: GAMEMD 0x00412730 SYMBOL
// _$E20
// SYNTHETIC: GAMEMD 0x00412770 SYMBOL
// _$E23
// SYNTHETIC: GAMEMD 0x004127A0 SYMBOL
// _$E26
// SYNTHETIC: GAMEMD 0x004127D0 SYMBOL
// _$E29
// SYNTHETIC: GAMEMD 0x00412800 SYMBOL
// _$E32
// SYNTHETIC: GAMEMD 0x00412810 SYMBOL
// _$E35
// SYNTHETIC: GAMEMD 0x00412830 SYMBOL
// _$E38
// SYNTHETIC: GAMEMD 0x00412850 SYMBOL
// _$E41
#include "foot.h"

inline AircraftTrackerClass::~AircraftTrackerClass(void)
{
	Clear();
}

// SYNTHETIC: GAMEMD 0x00412870 SYMBOL
// _$E75
AircraftTrackerClass AircraftTracker;

// SYNTHETIC: GAMEMD 0x004128F0 SYMBOL
// _$E73
#include "swizzle.h"
#include "cell.h"
#include "targetcell.h"
#include "_map.h"

#include "dbgprint.h"

// FUNCTION: GAMEMD 0x004129B0
void __fastcall Tracker_Debug_String(char const * text)
{
	DebugString(text);
}

// FUNCTION: GAMEMD 0x004129C0
void AircraftTrackerClass::Append_Bin(int index)
{
	DynamicVectorClass<TechnoClass *> & vec = TrackerVectors[index];
	int count = vec.Count();
	for (int i = 0; i < count; i++) {
		CurrentVector.Add(vec.GetItem(i));
	}
}

// The map is split into this many bins each way to look up aircraft by position.
#define TRACKER_GRID_SIZE	20

// FUNCTION: GAMEMD 0x00412A40
int AircraftTrackerClass::Shift_Bin(int index, Point2D offset)
{
	int x = index % TRACKER_GRID_SIZE;
	int y = index / TRACKER_GRID_SIZE;
	x = MIN(TRACKER_GRID_SIZE - 1, MAX(0, x + offset.X));
	y = MIN(TRACKER_GRID_SIZE - 1, MAX(0, y + offset.Y));
	return x + y * TRACKER_GRID_SIZE;
}

// FUNCTION: GAMEMD 0x00412AC0
int AircraftTrackerClass::GetVectorIndex(Cell pos)
{
	int x = (pos.X < 0) ? 0 : pos.X;
	int y = (pos.Y < 0) ? 0 : pos.Y;
	int qx = x / (Map.MapRect.Width / TRACKER_GRID_SIZE);
	int cx = (qx > TRACKER_GRID_SIZE - 1) ? TRACKER_GRID_SIZE - 1 : qx;
	int qy = y / (Map.MapRect.Height / TRACKER_GRID_SIZE);
	int cy = (qy > TRACKER_GRID_SIZE - 1) ? TRACKER_GRID_SIZE - 1 : qy;
	return cx + cy * TRACKER_GRID_SIZE;
}

// FUNCTION: GAMEMD 0x00412B40
void AircraftTrackerClass::FillCurrentVector(CellClass *cell, int radius)
{
	radius = MAX(radius, 1);
	Cell center = Target_Cell(cell);
	int index = GetVectorIndex(center);
	Append_Bin(index);

	int up = 0;
	int down = 0;
	int right = 0;
	int left = 0;

	Cell edge = center;
	edge.X += radius;
	for (int right_bin = GetVectorIndex(edge);
	     right_bin != index;
	     right_bin = Shift_Bin(right_bin, Point2D(-1, 0))) {
		right++;
		Append_Bin(right_bin);
	}

	edge = center;
	edge.Y -= radius;
	for (int up_bin = GetVectorIndex(edge);
	     up_bin != index;
	     up_bin = Shift_Bin(up_bin, Point2D(0, 1))) {
		up++;
		Append_Bin(up_bin);
	}

	edge = center;
	edge.Y += radius;
	for (int down_bin = GetVectorIndex(edge);
	     down_bin != index;
	     down_bin = Shift_Bin(down_bin, Point2D(0, -1))) {
		down++;
		Append_Bin(down_bin);
	}

	edge = center;
	edge.X -= radius;
	for (int left_bin = GetVectorIndex(edge);
	     left_bin != index;
	     left_bin = Shift_Bin(left_bin, Point2D(1, 0))) {
		left++;
		Append_Bin(left_bin);
	}

	if (up && left) {
		for (int i = MIN(up, left), bin = index; i > 0; i--) {
			bin = Shift_Bin(bin, Point2D(-1, -1));
			Append_Bin(bin);
		}
		if (up >= 2 && left >= 2) {
			Append_Bin(Shift_Bin(index, Point2D(-2, -1)));
			Append_Bin(Shift_Bin(index, Point2D(-1, -2)));
		}
	}

	if (down && left) {
		for (int i = MIN(down, left), bin = index; i > 0; i--) {
			bin = Shift_Bin(bin, Point2D(-1, 1));
			Append_Bin(bin);
		}
		if (down >= 2 && left >= 2) {
			int side;
			side = Shift_Bin(index, Point2D(-2, 1));
			Append_Bin(side);
			side = Shift_Bin(index, Point2D(-1, 2));
			Append_Bin(side);
		}
	}

	if (up && right) {
		for (int i = MIN(up, right), bin = index; i > 0; i--) {
			bin = Shift_Bin(bin, Point2D(1, -1));
			Append_Bin(bin);
		}
		if (up >= 2 && right >= 2) {
			int side;
			side = Shift_Bin(index, Point2D(2, -1));
			Append_Bin(side);
			side = Shift_Bin(index, Point2D(1, -2));
			Append_Bin(side);
		}
	}

	if (down && right) {
		for (int i = MIN(down, right), bin = index; i > 0; i--) {
			bin = Shift_Bin(bin, Point2D(1, 1));
			Append_Bin(bin);
		}
		if (down >= 2 && right >= 2) {
			int side;
			side = Shift_Bin(index, Point2D(2, 1));
			Append_Bin(side);
			side = Shift_Bin(index, Point2D(1, 2));
			Append_Bin(side);
		}
	}
}

// FUNCTION: GAMEMD 0x00413490
void AircraftTrackerClass::Detach(AbstractClass *)
{
}

// FUNCTION: GAMEMD 0x004134A0
void AircraftTrackerClass::Add(TechnoClass * foot)
{
	Cell cell = foot->Get_Cell();
	foot->SetLastFlightMapCoords(cell);
	TrackerVectors[GetVectorIndex(cell)].Add(foot);
}

// FUNCTION: GAMEMD 0x00413590
int FUN_00413590(void)
{
	return 0x2EE;
}

// FUNCTION: GAMEMD 0x004135A0
bool AircraftTrackerClass::IsJumpjet(TechnoClass * foot)
{
	FootClass * occupier = foot->Get_Cell_Ptr()->Jumpjet;
	if (occupier != NULL) {
		if (occupier != foot) return true;
	}
	return false;
}

// FUNCTION: GAMEMD 0x004135D0
void AircraftTrackerClass::Remove(TechnoClass * foot)
{
	Cell cell = foot->GetLastFlightMapCoords();
	foot->SetLastFlightMapCoords(CELL_NONE);
	TrackerVectors[GetVectorIndex(cell)].Delete(foot);
}

// FUNCTION: GAMEMD 0x004136C0
HRESULT AircraftTrackerClass::Load(IStream * stream)
{
	int i;
	int j;
	int count;
	TechnoClass * techno;
	HRESULT hr;
	for (i = 0; i < ARRAY_SIZE(TrackerVectors); i++) {
		hr = stream->Read(&count, sizeof(count), NULL);
		if (FAILED(hr)) return(hr);
		for (j = 0; j < count; j++) {
			hr = stream->Read(&techno, sizeof(techno), NULL);
			if (FAILED(hr)) return(hr);
			TrackerVectors[i].Add(techno);
		}
		for (j = 0; j < count; j++) {
			Swizzler.Swizzle((void **)&TrackerVectors[i][j]);
		}
	}
	return(S_OK);
}

// FUNCTION: GAMEMD 0x004137A0
FootClass * AircraftTrackerClass::Get(void)
{
	if (CurrentVector.Count() == 0) return(NULL);
	TechnoClass * foot = CurrentVector[0];
	CurrentVector.Delete(foot);
	return((FootClass *)foot);
}

// FUNCTION: GAMEMD 0x00413800
void AircraftTrackerClass::Clear(void)
{
	for (int i = 0; i < ARRAY_SIZE(TrackerVectors); i++) {
		TrackerVectors[i].Delete_All();
	}
	CurrentVector.Delete_All();
}

// FUNCTION: GAMEMD 0x00413850
HRESULT AircraftTrackerClass::Save(IStream * stream)
{
	int i;
	int j;
	int count;
	HRESULT hr;
	for (i = 0; i < ARRAY_SIZE(TrackerVectors); i++) {
		count = TrackerVectors[i].Count();
		hr = stream->Write(&count, sizeof(count), NULL);
		if (FAILED(hr)) return(hr);
		for (j = 0; j < count; j++) {
			hr = stream->Write(&TrackerVectors[i][j], sizeof(TechnoClass *), NULL);
			if (FAILED(hr)) return(hr);
		}
	}
	return(S_OK);
}

// FUNCTION: GAMEMD 0x004138C0
void AircraftTrackerClass::Update(TechnoClass * foot, Cell oldcell, Cell newcell)
{
	foot->SetLastFlightMapCoords(newcell);
	int oldindex = GetVectorIndex(oldcell);
	int newindex = GetVectorIndex(newcell);
	if (oldindex != newindex) {
		TrackerVectors[oldindex].Delete(foot);
		TrackerVectors[newindex].Add(foot);
	}
}

// FUNCTION: GAMEMD 0x00413A30
// ?As_Cell@Coord@@QBE?AVCell@@XZ

// TEMPLATE: GAMEMD 0x00413A70
// ?Add@?$DynamicVectorClass@PAVTechnoClass@@@@QAE_NABQAVTechnoClass@@@Z
