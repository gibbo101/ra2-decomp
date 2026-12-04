// SPDX-License-Identifier: MIT
#pragma once
#include "_surface.h"

struct RenderState {
    int frame;
    Surface * logical;
    DSurface * composite;
    DSurface * sidebar;
    Surface * visible;
    Surface * hidden;
    Surface * alternate;
};

void Set_Render_State(const RenderState & state);
bool Render_State_Is(const RenderState & state);
