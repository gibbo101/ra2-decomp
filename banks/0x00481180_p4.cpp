// best natural 53.8% (809/795 bytes), no overlay: the exe's exact inline decisions (operator- called, Length inlined, both Get_Gate Cell_Find_Object calls out of line) at probe counts 0..3, register permutation left; the old 70.2 bank (build/batch/cell/0x00481180.cpp, TibSun Spot_Index) still scores higher.
// Needs Spot_Index (0x004810A0) in the assign form below (pending ruling; still MATCH, as do all 170 other cell.cpp functions); insert before Get_Gate (0x004814A0).
// Origin uses YR's own floor spelling from Coord_Scatter (0x0049F420): coord - Point2D(coord.X & (CELL_LEPTON_W-1), coord.Y & (CELL_LEPTON_H-1)); it supplies the 2 missing inline sites the hand-mask bank _p3 lacks, but any subtraction inside an inline (TPoint3D/Point2D operator-, Coord_Fraction, a helper) gives this, esi->edi, spot edi->ebp, 0x80/coord.X ebx->esi, xcoord ebp->ebx.
// Measured: inline state is a pure count of top-level inline sites after Spot_Index (2 trivial probes anywhere after it MATCH _p3) plus CFS own size (pool above its floor: +2 named locals need +1 site); header ctor bodies (Coord/TPoint3D init-list vs body), statement order, explicit conversions, statics, ternaries are 0 units.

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
		coord = center - Point2D(center.X & (CELL_LEPTON_W-1), center.Y & (CELL_LEPTON_H-1));
	} else {
		coord = xcoord - Point2D(xcoord.X & (CELL_LEPTON_W-1), xcoord.Y & (CELL_LEPTON_H-1));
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
