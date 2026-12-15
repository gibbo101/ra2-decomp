// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright 2026 ra2-decomp contributors
// Copyright 2025 Electronic Arts Inc.; 2026 OpenTS contributors
// Derived from Electronic Arts source code; EA's GPL Section 7 terms apply (COPYING.md).

#include "always.h"
#include "geometry.h"
#include "revent.h"
#include "_map.h"
#include "_rules.h"
#include "coord.h"
#include "dsurface.h"
#include "globals.h"
#include "matrix3d.h"
#include "mouse.h"
#include "rules.h"
#include "vector.h"

// SYNTHETIC: GAMEMD 0x0065F7A0 SYMBOL
// _$E2
// SYNTHETIC: GAMEMD 0x0065F7D0 SYMBOL
// _$E5
// SYNTHETIC: GAMEMD 0x0065F7F0 SYMBOL
// _$E8
// SYNTHETIC: GAMEMD 0x0065F810 SYMBOL
// _$E11
// SYNTHETIC: GAMEMD 0x0065F830 SYMBOL
// _$E14
// SYNTHETIC: GAMEMD 0x0065F850 SYMBOL
// _$E17
// SYNTHETIC: GAMEMD 0x0065F870 SYMBOL
// _$E20
// SYNTHETIC: GAMEMD 0x0065F8B0 SYMBOL
// _$E23
// SYNTHETIC: GAMEMD 0x0065F8E0 SYMBOL
// _$E26
// SYNTHETIC: GAMEMD 0x0065F910 SYMBOL
// _$E29
// SYNTHETIC: GAMEMD 0x0065F940 SYMBOL
// _$E32
// SYNTHETIC: GAMEMD 0x0065F950 SYMBOL
// _$E35
// SYNTHETIC: GAMEMD 0x0065F970 SYMBOL
// _$E38
// SYNTHETIC: GAMEMD 0x0065F990 SYMBOL
// _$E42

const char * RadarEventNames[RADAREVENT_COUNT] = {
	"Combat Event",
	"Noncombat Event",
	"DropZone Event",
	"Base Attacked Event",
	"Harvester Attacked Event",
	"Enemy Sensed Event",
	"Unit Produced Event",
	"Unit Lost Event",
	"Unit Repaired Event",
	"Building Infiltrated Event",
	"Building Captured Event",
	"Beacon Placed Event",
	"Superweapon Detected Event",
	"Superweapon Activated Event",
	"Bridge Repaired Event",
	"Garrison Abandoned Event",
	"Ally Base Attacked Event",
};

extern int const RadarEventSuppressionDistance = 8;

const RadarEventInfo RadarEventTable[RADAREVENT_COUNT] = {
	{RadarEventSuppressionDistance, 200, 400, true},
	{RadarEventSuppressionDistance, 200, 400, false},
	{RadarEventSuppressionDistance, 200, 400, false},
	{RadarEventSuppressionDistance, 200, 600, true},
	{RadarEventSuppressionDistance, 200, 400, true},
	{6, 200, 400, true},
	{2, 0, 200, true},
	{RadarEventSuppressionDistance, 0, 200, true},
	{2, 0, 400, true},
	{5, 0, 400, false},
	{RadarEventSuppressionDistance, 0, 100, false},
	{RadarEventSuppressionDistance, 200, 200, true},
	{RadarEventSuppressionDistance, 200, 400, false},
	{RadarEventSuppressionDistance, 0, 5, false},
	{RadarEventSuppressionDistance, 0, 200, true},
	{RadarEventSuppressionDistance, 0, 400, true},
	{RadarEventSuppressionDistance, 200, 600, true},
};

int DAT_00B04D88;
int DAT_00B04DD8;
void Remember_Radar_Event_Cell(Cell const & cell);

// SYNTHETIC: GAMEMD 0x0065F9B0 SYMBOL
// _$E113
// SYNTHETIC: GAMEMD 0x0065F9F0 SYMBOL
// _$E110
DynamicVectorClass<RadarEventClass *> RadarEventClass::RadarEvents;

// SYNTHETIC: GAMEMD 0x0065FA50 SYMBOL
// _$E116
Cell LastRadarEventCell(0,0);

// SYNTHETIC: GAMEMD 0x0065FA60 SYMBOL
// _$E119
Cell DAT_00B04D48[8];

// FUNCTION: GAMEMD 0x0065FA70
bool RadarEventClass::Create(RadarEventType event, Cell cell)
{
	if (Can_Suppress_Radar_Event(event)) {
		for (int index = 0; index < RadarEvents.Count(); index++) {
			if (RadarEvents[index]->Type == event) {
				if (cell.Distance_To(RadarEvents[index]->Location) < RadarEvents[index]->Get_Suppression_Distance()) {
					return(false);
				}
			}
		}
	}
	new RadarEventClass(event, cell);
	return(true);
}

// FUNCTION: GAMEMD 0x0065FB60
void Plot_Radar_Event_Point(Point2D const & point)
{
	Map.Radar_Pixel(point);
}

// FUNCTION: GAMEMD 0x0065FB70
bool Can_Suppress_Radar_Event(RadarEventType event)
{
	return(RadarEventTable[event].CanSuppress);
}

// FUNCTION: GAMEMD 0x0065FB80
RadarEventClass::RadarEventClass(RadarEventType type, Cell cell):
	Type(type),
	RotationAngle((float)DEG_TO_RAD(45)),
	RotationSpeed(Rule->RadarEventRotationSpeed),
	ColorFactor(0),
	ColorSpeed(Rule->RadarEventColorSpeed),
	Location(cell),
	DurationTimer(0),
	VisibilityTimer(0),
	IsRotating(true),
	IsVisible(true)
{
	Offset = Map.Cell_To_Radar_Pixel(cell).TopLeft - Map.RadarRect.TopLeft;
	Radius = MAX(Offset.X, MAX(Offset.Y, MAX(Map.RadarRect.Width - Offset.X, Map.RadarRect.Height - Offset.Y)));
	Remember_Radar_Event_Cell(cell);
	RadarEvents.Add(this);
}

// FUNCTION: GAMEMD 0x0065FD00
RadarEventClass::~RadarEventClass(void)
{
	RadarEvents.Delete(this);
}

// FUNCTION: GAMEMD 0x0065FD50
void RadarEventClass::Clear(void)
{
	for (int i = RadarEvents.Count() - 1; i >= 0; i--) {
		delete RadarEvents[i];
	}
}

// FUNCTION: GAMEMD 0x0065FDD0
void Process_Radar_Events(void)
{
	for (int index = 0; index < RadarEventClass::RadarEvents.Count(); index++) {
		RadarEventClass::RadarEvents[index]->Process();
	}
}

// FUNCTION: GAMEMD 0x0065FE00
void RadarEventClass::Process(void)
{
	if (IsVisible) {
		if (!IsRotating && VisibilityTimer == 0) {
			IsVisible = false;
		}

		Plot();
		Radius = MAX(Radius - Rule->RadarEventSpeed, Rule->RadarEventMinRadius);
		float normalized_angle = RotationAngle + (M_PI / 4) - (int)((RotationAngle + (M_PI / 4)) * (2 / M_PI)) * M_PI / 2;
		if (IsRotating) {
			if (fabs(Radius - Rule->RadarEventMinRadius) < 0.01) {
				if (normalized_angle < RotationSpeed) {
					RotationAngle = normalized_angle + RotationAngle;
					IsRotating = false;
					RotationAngle = RotationAngle;
					VisibilityTimer = Get_Visibility_Duration();
					DurationTimer = Get_Duration();
				} else {
					RotationAngle += RotationSpeed;
					RotationSpeed = MAX(Rule->RadarEventRotationSpeed * (1.0f / 3.0f), RotationSpeed - Rule->RadarEventRotationSpeed * 0.02f);
				}
			} else {
				RotationAngle = RotationSpeed + RotationAngle;
			}
		}

		if (RotationAngle > DEG_TO_RAD(360)) {
			RotationAngle -= DEG_TO_RAD(360);
		}

		ColorFactor += ColorSpeed;
		if (ColorFactor < 0.0f && ColorSpeed < 0.0f) {
			ColorSpeed = -ColorSpeed;
			ColorFactor = 0.0f;
		} else if (ColorFactor > 1.0f && ColorSpeed > 0.0f) {
			ColorSpeed = -ColorSpeed;
			ColorFactor = 1.0f;
		}
	}
}

// FUNCTION: GAMEMD 0x00660000
void RadarEventClass::Draw_Events(void)
{
	for (int index = 0; index < RadarEvents.Count(); index++) {
		RadarEventClass * event = RadarEvents[index];
		if (event->VisibilityTimer > 0 || event->IsRotating) {
			event->Draw();
		}
	}
}

// FUNCTION: GAMEMD 0x00660050
void RadarEventClass::Draw(void)
{
	Point2D event_rect[4];
	int i;

	RGBClass color1 = Get_Max_Color();
	RGBClass color2 = Get_Min_Color();
	if (color1 == RGBClass(0, 0, 0)) return;

	Get_Event_Rect(event_rect);

	for (i = 0; i < ARRAY_SIZE(event_rect); i++) {
		event_rect[i] += Offset;
	}

	float color_factor = ColorFactor;

	int dy = abs(event_rect[0].Y - event_rect[1].Y);
	int dx = abs(event_rect[0].X - event_rect[1].X);
	int maxdist = MAX(dx, dy);

	float rate = (Radius * 2) * 0.7071067811865475 / (float)maxdist * ColorSpeed;


	for (i = 0; i < ARRAY_SIZE(event_rect); i++) {
		Map.RadarSurface->Draw_Ping_Pong_Gradient_Line(Map.RadarSurface->Get_Rect(), event_rect[i], event_rect[(i + 1) % 4], color1, color2, rate, color_factor);
	}

	for (i = 0; i < ARRAY_SIZE(event_rect); i++) {
		Clip_Line_To_Rect(event_rect[i], event_rect[(i + 1) % 4], Map.RadarSurface->Get_Rect());
	}

	if (Map.RadarMode == RadarClass::RMODE_TACTICAL && Map.RadarState == RadarClass::RSTATE_ACTIVE) {
		for (i = 0; i < ARRAY_SIZE(event_rect); i++) {
			Map.LastDrawRect = Intersect(Union(Map.LastDrawRect, Rect(event_rect[i].X, event_rect[i].Y, 1, 1) + Map.RadarRect.TopLeft), Map.RadarRect);
		}
	}
}

// FUNCTION: GAMEMD 0x006603B0
void RadarEventClass::Remove_Finished(void)
{
	for (int index = RadarEvents.Count() - 1; index >= 0; index--) {
		if (RadarEventClass::RadarEvents[index]->DurationTimer == 0 && !RadarEvents[index]->IsRotating) {
			delete RadarEventClass::RadarEvents[index];
		}
	}
}

// FUNCTION: GAMEMD 0x00660460
bool Try_Suppress_Radar_Event(RadarEventType event, int, Cell cell)
{
	if (Can_Suppress_Radar_Event(event)) {
		for (int index = 0; index < RadarEventClass::RadarEvents.Count(); index++) {
			if (RadarEventClass::RadarEvents[index]->Type == event) {
				if (cell.Distance_To(RadarEventClass::RadarEvents[index]->Location) < RadarEventClass::RadarEvents[index]->Get_Suppression_Distance()) {
					return(true);
				}
			}
		}
	}
	return(false);
}

// FUNCTION: GAMEMD 0x00660530
bool No_Radar_Events_Submitted(void)
{
	if (RadarEventClass::RadarEvents.Count() == 0) {
		return(true);
	}
	return(false);
}

// FUNCTION: GAMEMD 0x00660540
void RadarEventClass::Plot(void)
{
	Point2D event_rect[4];
	int i;

	Get_Event_Rect(event_rect);

	for (i = 0; i < ARRAY_SIZE(event_rect); i++) {
		event_rect[i] += Offset;
	}

	for (i = 0; i < ARRAY_SIZE(event_rect); i++) {
		Map.RadarSurface->Plot_Line(Map.RadarSurface->Get_Rect(), event_rect[i], event_rect[(i + 1) % 4], Plot_Radar_Event_Point);
	}

	for (i = 0; i < ARRAY_SIZE(event_rect); i++) {
		Clip_Line_To_Rect(event_rect[i], event_rect[(i + 1) % 4], Map.RadarSurface->Get_Rect());
	}

	if (Map.RadarMode == RadarClass::RMODE_TACTICAL && Map.RadarState == RadarClass::RSTATE_ACTIVE) {
		for (i = 0; i < ARRAY_SIZE(event_rect); i++) {
			Map.LastDrawRect = Intersect(Union(Map.LastDrawRect, Rect(event_rect[i].X, event_rect[i].Y, 1, 1) + Map.RadarRect.TopLeft), Map.RadarRect);
		}
	}
}

// FUNCTION: GAMEMD 0x00660730
void RadarEventClass::Get_Event_Rect(Point2D (& event_rect)[4]) const
{
	Matrix3D matrix;
	matrix.Make_Identity();
	matrix.Rotate_Z(RotationAngle);

	Vector3 vector(Radius, 0, 0);
	vector = matrix * vector;
	int x_radius = vector.X;
	int y_radius = vector.Y;

	event_rect[0] = Point2D(x_radius, y_radius);
	event_rect[1] = Point2D(-y_radius, x_radius);
	event_rect[2] = Point2D(-x_radius, -y_radius);
	event_rect[3] = Point2D(y_radius, -x_radius);
}

// FUNCTION: GAMEMD 0x006607D0
bool RadarEventClass::Save(IStream * stream)
{
	int count = RadarEvents.Count();

	if (FAILED(stream->Write(&count, sizeof(count), NULL))) {
		return(S_OK);
	}

	for (int index = 0; index < count; index++) {
		HRESULT hr = stream->Write(RadarEvents[index], sizeof(*RadarEvents[index]), NULL);
		if (FAILED(hr)) {
			return(S_OK);
		}
	}

	if (SUCCEEDED(stream->Write(&LastRadarEventCell, sizeof(LastRadarEventCell), NULL))) {
		return(true);
	}

	return(false);
}

// FUNCTION: GAMEMD 0x00660840
bool RadarEventClass::Load(IStream * stream)
{
	for (int i = RadarEvents.Count() - 1; i >= 0; i--) {
		delete RadarEvents[i];
		RadarEvents.Delete_Index(i);
	}

	int count;

	if (FAILED(stream->Read(&count, sizeof(count), NULL))) {
		return(false);
	}

	for (int index = 0; index < count; index++) {
		RadarEventClass * event = new RadarEventClass(RADAREVENT_NONE, Cell(0, 0));
		HRESULT hr = stream->Read(event, sizeof(*event), NULL);
		if (FAILED(hr)) {
			return(S_OK);
		}
	}

	if (SUCCEEDED(stream->Read(&LastRadarEventCell, sizeof(LastRadarEventCell), NULL))) {
		return(true);
	}

	return(false);
}

// FUNCTION: GAMEMD 0x00660950
RGBClass RadarEventClass::Get_Max_Color(void) const
{
	switch (Type) {
		case RADAREVENT_COMBAT:
		case RADAREVENT_BASE_ATTACKED:
		case RADAREVENT_HARVESTER_ATTACKED:
			return(RGBClass(255,0,255));

		case RADAREVENT_NONCOMBAT:
		case RADAREVENT_DROPZONE:
		case RADAREVENT_BEACON_PLACED:
		case RADAREVENT_SUPERWEAPON_DETECTED:
			return(RGBClass(255,255,0));

		case RADAREVENT_ENEMY_SENSED:
			return(RGBClass(0,255,255));

		default:
			return(RGBClass(0,0,0));
	}
}

// FUNCTION: GAMEMD 0x00660A10
RGBClass RadarEventClass::Get_Min_Color(void) const
{
	switch (Type) {
		case RADAREVENT_COMBAT:
		case RADAREVENT_BASE_ATTACKED:
		case RADAREVENT_HARVESTER_ATTACKED:
			return(RGBClass(128,0,128));

		case RADAREVENT_NONCOMBAT:
		case RADAREVENT_DROPZONE:
		case RADAREVENT_BEACON_PLACED:
		case RADAREVENT_SUPERWEAPON_DETECTED:
			return(RGBClass(128,128,0));

		case RADAREVENT_ENEMY_SENSED:
			return(RGBClass(0,128,128));

		default:
			return(RGBClass(0,0,0));
	}
}

// FUNCTION: GAMEMD 0x00660AD0
int RadarEventClass::Get_Visibility_Duration(void)
{
	return(RadarEventTable[Type].VisibilityDuration);
}

// FUNCTION: GAMEMD 0x00660AE0
int RadarEventClass::Get_Duration(void)
{
	return(RadarEventTable[Type].Duration);
}

// FUNCTION: GAMEMD 0x00660AF0
int RadarEventClass::Get_Suppression_Distance(void)
{
	return(RadarEventTable[Type].SuppressionDistance);
}

// FUNCTION: GAMEMD 0x00660B00
void Clear_Radar_Events(void)
{
	for (int i = RadarEventClass::RadarEvents.Count() - 1; i >= 0; i--) {
		delete RadarEventClass::RadarEvents[i];
	}
}

// FUNCTION: GAMEMD 0x00660B80
void Remember_Radar_Event_Cell(Cell const & cell)
{
	DAT_00B04D88 = (DAT_00B04D88 + 1) % 8;
	DAT_00B04D48[DAT_00B04D88] = cell;
	DAT_00B04DD8 = DAT_00B04D88;
}

// FUNCTION: GAMEMD 0x00660BB0
Cell Recall_Radar_Event_Cell(void)
{
	if (DAT_00B04D88 == -1) {
		return(CELL_NONE);
	}
	DAT_00B04DD8 = DAT_00B04D88;
	return(DAT_00B04D48[DAT_00B04D88]);
}

// TEMPLATE: GAMEMD 0x00660C80
// ?Clear@?$DynamicVectorClass@PAVRadarEventClass@@@@UAEXXZ

// TEMPLATE: GAMEMD 0x00660CB0
// ?ID@?$DynamicVectorClass@PAVRadarEventClass@@@@UAEHPBQAVRadarEventClass@@@Z

// TEMPLATE: GAMEMD 0x00660CD0
// ?GetItem@?$VectorClass@PAVRadarEventClass@@@@UBEPAVRadarEventClass@@H@Z

// TEMPLATE: GAMEMD 0x00660CE0
// ??8?$VectorClass@PAVRadarEventClass@@@@UBE_NABV0@@Z

// TEMPLATE: GAMEMD 0x00660D20
// ?Resize@?$VectorClass@PAVRadarEventClass@@@@UAE_NHPBQAVRadarEventClass@@@Z

// TEMPLATE: GAMEMD 0x00660DD0
// ?Clear@?$VectorClass@PAVRadarEventClass@@@@UAEXXZ

// TEMPLATE: GAMEMD 0x00660E00
// ?ID@?$VectorClass@PAVRadarEventClass@@@@UAEHABQAVRadarEventClass@@@Z

// TEMPLATE: GAMEMD 0x00660E40
// ?ID@?$VectorClass@PAVRadarEventClass@@@@UAEHPBQAVRadarEventClass@@@Z

// TEMPLATE: GAMEMD 0x00660E60
// ?Resize@?$DynamicVectorClass@PAVRadarEventClass@@@@UAE_NHPBQAVRadarEventClass@@@Z

// TEMPLATE: GAMEMD 0x00660F10
// ?Delete_Index@?$DynamicVectorClass@PAVRadarEventClass@@@@QAE_NH@Z

// TEMPLATE: GAMEMD 0x00660F50
// ?ID@?$DynamicVectorClass@PAVRadarEventClass@@@@UAEHABQAVRadarEventClass@@@Z

// SYNTHETIC: GAMEMD 0x00660F80
// ??_G?$VectorClass@PAVRadarEventClass@@@@UAEPAXI@Z

// SYNTHETIC: GAMEMD 0x00660FD0
// ??_G?$DynamicVectorClass@PAVRadarEventClass@@@@UAEPAXI@Z


// FUNCTION: GAMEMD 0x00660BE0
Cell Recall_Previous_Radar_Event_Cell(void)
{
	if (DAT_00B04D88 == -1) return CELL_NONE;
	int previous = DAT_00B04DD8 - 1;
	if (previous < 0) previous += 8;
	if (DAT_00B04D48[previous] == CELL_NONE) {
		Cell result = DAT_00B04D48[DAT_00B04D88];
		DAT_00B04DD8 = DAT_00B04D88;
		return result;
	}
	Cell result = DAT_00B04D48[previous];
	DAT_00B04DD8 = previous;
	return result;
}

// FUNCTION: GAMEMD 0x00660C50
void Reset_Radar_Event_Cells(void)
{
	DAT_00B04D88 = -1;
	DAT_00B04DD8 = -1;
	for (int i = 0; i < 8; i++) {
		DAT_00B04D48[i] = CELL_NONE;
	}
}
