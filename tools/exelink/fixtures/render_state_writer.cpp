// SPDX-License-Identifier: MIT
#include "ftimer.h"
#include "render_state.h"

void Set_Render_State(const RenderState & state)
{
    Frame = state.frame;
    LogicalSurface = state.logical;
    CompositeSurface = state.composite;
    SidebarSurface = state.sidebar;
    VisibleSurface = state.visible;
    HiddenSurface = state.hidden;
    AlternateSurface = state.alternate;
}

bool Render_State_Is(const RenderState & state)
{
    return FrameTimerClass()() == state.frame && LogicalSurface == state.logical
        && CompositeSurface == state.composite && SidebarSurface == state.sidebar
        && VisibleSurface == state.visible && HiddenSurface == state.hidden
        && AlternateSurface == state.alternate;
}
