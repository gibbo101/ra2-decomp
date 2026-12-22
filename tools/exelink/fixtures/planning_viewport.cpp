// SPDX-License-Identifier: MIT
#include "always.h"
#include "_rect.h"
#include "rect.h"
#include "xsurface.h"

class DSurface;
DSurface * CompositeSurface;
bool PlanningDashPattern[16];

void Planning_Draw_Line(Point2D from, Point2D to, int spread, int color, bool dashed);

static Rect observed;
static int clips;

// Observe the rectangle passed by the actual planning renderer and stop before rasterization.
bool Clip_Line_To_Rect(Point2D &, Point2D &, Rect const & bounds)
{
    observed = bounds;
    ++clips;
    return false;
}

int main()
{
    Planning_Draw_Line(Point2D(2, 3), Point2D(6, 9), 0, 0, false);
    if (clips != 1 || observed.X != 0 || observed.Y != 0
        || observed.Width != 640 || observed.Height != 400) return 1;

    TacticalRect = Rect(17, -5, 307, 211);
    Planning_Draw_Line(Point2D(2, 3), Point2D(6, 9), 0, 0, false);
    return clips == 2 && observed.X == 17 && observed.Y == -5
        && observed.Width == 307 && observed.Height == 211 ? 0 : 2;
}
