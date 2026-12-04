// SPDX-License-Identifier: MIT
#include "ftimer.h"
#include "_surface.h"

void Set_Render_State(int frame, Surface * logical, DSurface * composite)
{
    Frame = frame;
    LogicalSurface = logical;
    CompositeSurface = composite;
}

bool Render_State_Is(int frame, Surface * logical, DSurface * composite)
{
    return FrameTimerClass()() == frame && LogicalSurface == logical && CompositeSurface == composite;
}
