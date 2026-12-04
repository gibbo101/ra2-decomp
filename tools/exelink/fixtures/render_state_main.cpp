// SPDX-License-Identifier: MIT
#include "ftimer.h"
#include "_surface.h"

void Set_Render_State(int, Surface *, DSurface *);
bool Render_State_Is(int, Surface *, DSurface *);

int main()
{
    if (!Render_State_Is(0, 0, 0)) return 1;
    // The addresses distinguish the two pointer slots. Neither caller dereferences them.
    int tokens[2];
    Surface * a = reinterpret_cast<Surface *>(&tokens[0]);
    DSurface * b = reinterpret_cast<DSurface *>(&tokens[1]);
    Set_Render_State(17, a, b);
    if (Frame != 17 || LogicalSurface != a || CompositeSurface != b) return 2;
    ++Frame;
    LogicalSurface = 0;
    CompositeSurface = b;
    return Render_State_Is(18, 0, b) ? 0 : 3;
}
