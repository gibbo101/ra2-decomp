// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright 2026 ra2-decomp contributors

// The zeros after _sqrt_tab are file-backed up to wCODECIndexTab.
// VC6 otherwise moves the zero initializer to BSS.
#pragma data_seg(".data")
extern "C" {
unsigned char DAT_008750C4[2048] = { 0 };
}
#pragma data_seg()
