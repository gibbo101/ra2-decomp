// best natural 37.8% (752/795 bytes), no overlay; the old 70.2 bank (build/batch/cell/0x00481180.cpp, TibSun Spot_Index) still scores higher.
// Needs Spot_Index (0x004810A0) as below (still MATCH, as do Is_Spot_Free 0x00481130 and Get_Gate 0x004814A0); insert before Get_Gate.
// Zero-code inline sites found: `Coord center;` then `center = Center_Coord();` (+1), Coord(Point2D(x - mask, y - mask), z) in each branch (+1 each): +3 over the hand-mask bank.
// Diagnostic only: +2 trivial inline sites between Spot_Index and Get_Gate, or +2..5 after Get_Gate, give a full MATCH; no natural source for them found.

// FUNCTION: GAMEMD 0x004810A0
int CellClass::Spot_Index(Coord const & coord)
{
	Point2D rel;
	rel.X = coord.X & (CELL_LEPTON_W-1);
	rel.Y = coord.Y & (CELL_LEPTON_H-1);

	if (Distance(rel, Point2D(CELL_LEPTON/2,CELL_LEPTON/2)) < 60) {
		return(0);
	}

	int index = 0;
	if (rel.X > CELL_LEPTON/2) index |= 0x01;
	if (rel.Y > CELL_LEPTON/2) index |= 0x02;
	if (index == 0) return(0);
	return(index+1);
}
// FUNCTION: GAMEMD 0x00481180
Coord CellClass::Closest_Free_Spot(Coord const & xcoord, bool any, bool bridge, bool use_cell_coord) const
{
	int spot_index = Spot_Index(xcoord);

	static unsigned char _sequence[5][4] = {
		{1,2,3,4},
		{0,2,3,4},
		{0,1,4,3},
		{0,1,4,2},
		{0,2,3,1}
	};

	static unsigned char _alternate[4][4] = {
		{1,2,3,4},
		{2,3,4,1},
		{3,4,1,2},
		{4,1,2,3},
	};

	Coord coord;
	if (use_cell_coord) {
		Coord center;
		center = Center_Coord();
		coord = Coord(Point2D(center.X - (center.X & 0xFF), center.Y - (center.Y & 0xFF)), center.Z);
	} else {
		coord = Coord(Point2D(xcoord.X - (xcoord.X & 0xFF), xcoord.Y - (xcoord.Y & 0xFF)), xcoord.Z);
	}

	bool is_vehicle_occupied;
	if (bridge) {
		is_vehicle_occupied = BridgeFlag.Occupy.Vehicle;
	} else {
		is_vehicle_occupied = Flag.Occupy.Vehicle;
	}

	if (!any) {
		if (is_vehicle_occupied || (Flag.Occupy.Monolith && (!Get_Gate() || !Get_Gate()->Is_Gate_Open()))) {
			return(COORD_NONE);
		}
	}

	if (any || Is_Spot_Free(spot_index, bridge)) {
		coord = coord + StoppingCoordAbs[spot_index];
		coord.Z = Map.Get_Height_GL(xcoord);
		if (bridge) {
			coord.Z += BRIDGE_LEPTON_HEIGHT;
		}
		return(coord);
	}

	unsigned char * sequence;
	if (spot_index == 0) {
		sequence = &_alternate[Random_Pick(0, 3)][0];
	} else {
		sequence = &_sequence[spot_index][0];
	}
	for (int index = 0; index < 4; index++) {
		int pos = *sequence++;

		if (Is_Spot_Free(pos, bridge)) {
			coord = coord + StoppingCoordAbs[pos];
			coord.Z = Map.Get_Height_GL(xcoord);
			if (bridge) {
				coord.Z += BRIDGE_LEPTON_HEIGHT;
			}
			return(coord);
		}
	}

	return(COORD_NONE);
}

