// 0x0060B950 99.8% raw / 99.6% normalised (1895/1895 B), no overlay, 30 Nov: one line differs, the w/old_w compare (exe mov eax,[w]; mov ecx,[old_w]; cmp eax,ecx, ours cmp ecx,eax). The natural w != old_w spelling is 99.3/98.9.
// Splice: replaces the block from 'namespace Drawing {' (the RenderWidth/RenderHeight one) to the end of FUN_0060B950 in meastes' PR #454 ownrdraw.cpp minus its no-op (worktree verify-190-191); that file's other PR #454 changes (Has_Top_Panel_Animation, declaration moves) are needed.
namespace Drawing {
extern int RenderWidth;
extern int RenderHeight;
}

extern int DAT_007F5BEC;
inline bool Is_Flag_Control_A_Type(int type)
{
	return type == 0x10c || type == 0x94 || type == 0xa3 || type == 0x73 || type == 0xd8 || type == 0xbbb || type == 0xf5 || type == 0x105 || type == 0xe2 || type == 0xd5 || type == 0x2b5 || type == 0xb7 || type == 0x2b4 || type == 0xbc7 || type == 0x101 || type == 0x129 || type == 0xbc6 || type == 0xd7 || type == 0x108 || type == 0xbc || type == 0xbd || type == 0xbb || type == 0xb5 || type == 0xbba || type == 0xff || type == 0x6b || type == 0x100 || type == 0x102 || type == 0xb8 || type == 0xd6 || type == 0x103;
}

// FUNCTION: GAMEMD 0x0060B950
void __fastcall FUN_0060B950(HWND window)
{
	HWND parent = GetParent(window);
	RECT frame;
	RECT own;
	GetWindowRect(parent, &frame);
	GetWindowRect(window, &own);
	int x = own.left - frame.left;
	int y = own.top - frame.top;
	int w = own.right - own.left;
	int h = own.bottom - own.top;
	OwnerDraw::WinData *data = Find_Data(parent);
	int type = data ? data->DialogID : 0;
	int id = GetDlgCtrlID(window);
	int old_x = x;
	int old_y = y;
	int old_w = w;
	int old_h = h;
	if (Is_Flag_Control_A(type, id)) {
		if (Is_Flag_Control_A_Type(type)) {
			if (Has_Top_Panel_Animation(type)) {
				if (!Session.FUN_0069BBE0()) {
					y += 1;
				}
			} else {
				if (!Session.FUN_0069BBE0()) {
					y += 7;
					h += 1;
				}
			}
		} else if (Is_Owner_Draw_Subset_Message(type)) {
			if (type != 0xc2 && type != 0xc9 && type != 0x113) {
				y += 2;
			}
		}
	} else if (type == 0x102) {
		if (id == 0x50c) {
			y -= 1;
		} else if (id == 0x54e || id == 0x693 || id == 0x696 || id == 0x69a) {
			x -= 1;
		} else if (id == 0x6a0) {
			x += 1;
			w += 1;
		}
	} else if (type == 0xbb) {
		if (id == 0x540) {
			w -= 1;
		}
	} else if (type == 0xbc || type == 0xbd) {
		if (id == 0x53f) {
			w += 1;
		} else if (id == 0x54f) {
			y -= 1;
		} else if (id == 0x54e || id == 1000 || id == 0x54d || id == 0x69a) {
			x -= 1;
		} else if (id == 0x402) {
			y -= 1;
		}
	} else if (type == 0x103) {
		if (id == 0x6f3 || id == 0x6f4 || id == 0x69f || id == 0x6f6 || id == 0x6ef || id == 0x6f1 || id == 0x6f0 || id == 0x6f2) {
			if (Drawing::RenderWidth >= DAT_007F5BE4) {
				y += 10 - (DAT_007F5BF0 - DAT_007F5BEC) / 2;
			}
		}
	} else if (type == 0xbc7) {
	} else if (type == 0x108) {
		if (id == 0x793 || id == 0x794 || id == 0x792 || id == 0x795) {
			y += 1;
		}
		if (id == 0x797 || id == 0x796 || id == 0x798) {
			y += 2;
		}
		if (id == 0x790 || id == 0x791 || id == 0x78f || id == 0x792 || id == 0x793 || id == 0x794 || id == 0x795 || id == 0x796 || id == 0x797 || id == 0x798) {
			x += 1;
		}
	} else if (type == 0x113) {
		if (id == 0x768) {
			x += 1;
		} else if (id == 0x53f) {
			w -= 1;
		}
	} else if (type == 0x10e) {
		if (id == 0x79f) {
			x += 1;
		}
	}
	if (x != old_x || y != old_y || old_w != w || h != old_h) {
		MoveWindow(window, x, y, w, h, FALSE);
	}
}
