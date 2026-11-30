// best 82.8% raw / 99.8% normalised (6965/6967 B), no overlay, = c3 (no natural form moved it): Next_Tile_From_Set below replaces main's body at 0x00544E00; the rest splices after the _$E214 marker before 0x00549830
// needs rulings 1 and 7; left: the no-z alpha buffer-end multiply loads SpanHeight after SpanWidth's side (exe: mov edi,[SpanHeight]; mov edx,[SpanWidth]; mov ecx,edi; imul ecx,[ebp+0x28]; add ecx,edx); NOT the re-tree sort (the comparator log is the same in a form that gives the exe's code): set later by register pressure or scheduling
// FUNCTION: GAMEMD 0x00544E00
IsometricTileTypeClass * IsometricTileTypeClass::Next_Tile_From_Set(int index)
{
	int num = NumTileTypesInSet;
	int i = index;
	if (i > num - 1) {
		i = i % num;
	}

	if (i == 0) {
		return(this);
	}

	IsometricTileTypeClass * next = this;
	for (; i != 0; --i) {
		next = next->NextTileTypeInSet;
	}
	return(next);
}

struct IsoBlitState {
	unsigned char const *SrcPixel;
	unsigned char const *SrcDepth;
	unsigned short *PixelTranslate;
	unsigned short *DepthPtr;
	unsigned short *AlphaPtr;
	unsigned short *DestPtr;
	unsigned short *LightRemap;
	unsigned short *RowSrcOffset;
	unsigned char *RowStartCol;
	unsigned char *RowRunLength;
	unsigned char const *ImageBase;
	unsigned char const *DepthBase;
	unsigned short *RowDest;
	unsigned short *RowDepth;
	unsigned short *RowAlpha;
	signed int SpanWidth;
	signed int SpanHeight;
	signed int ClipLeft;
	signed int ClipTop;
	unsigned int BaseDepth;
	unsigned int DepthWidth;
	unsigned int AlphaWidth;
	unsigned int SurfacePitch;
	unsigned int ImageRowStep;
	unsigned int FillDepth;
	unsigned int FogColor;
	unsigned short HalfbrightMask;
};

enum { ISO_DRAW_WIDTH = 60, ISO_DRAW_HEIGHT = 29 };

unsigned short _iso_row_offsets[ISO_DRAW_WIDTH*ISO_DRAW_HEIGHT];
unsigned char _iso_start_cols[ISO_DRAW_WIDTH*ISO_DRAW_HEIGHT];
unsigned char _iso_run_lengths[ISO_DRAW_WIDTH][ISO_DRAW_WIDTH*ISO_DRAW_HEIGHT];
char IsoSpanTablesBuilt;
char IsoTileUseAsmDrawFunc;
extern "C" void __cdecl Iso_Blit_Asm2(IsoBlitState *state);

// FUNCTION: GAMEMD 0x00547CF0
void IsometricTileTypeClass::Draw_Tile(LightConvertClass * drawer, int subtile, Surface & surface, int x, int y, Rect cliprect, int height, int brightness, bool use_z, int cell_variation, bool fill, bool depth_only, bool fog, signed int fog_color) const
{
	static IsoBlitState IsoDrawData;
	static int const _iso_row_bases[30] = {
		0, 4, 12, 24, 40, 60, 84, 112, 144, 180, 220, 264, 312, 364, 420, 480, 536, 588, 636, 680, 720, 756, 788, 816, 840, 860, 876, 888, 896, 900
	};

	#define __ "\x20"
	#define XX "\xDB"
	static const unsigned char _tilemask[] = {
		__ __ __ __ __ __ __ __ __ __ __ __ __ __ __ __ __ __ __ __ __ __ __ __ __ __ __ __ XX XX XX XX __ __ __ __ __ __ __ __ __ __ __ __ __ __ __ __ __ __ __ __ __ __ __ __ __ __ __ __
		__ __ __ __ __ __ __ __ __ __ __ __ __ __ __ __ __ __ __ __ __ __ __ __ __ __ XX XX XX XX XX XX XX XX __ __ __ __ __ __ __ __ __ __ __ __ __ __ __ __ __ __ __ __ __ __ __ __ __ __
		__ __ __ __ __ __ __ __ __ __ __ __ __ __ __ __ __ __ __ __ __ __ __ __ XX XX XX XX XX XX XX XX XX XX XX XX __ __ __ __ __ __ __ __ __ __ __ __ __ __ __ __ __ __ __ __ __ __ __ __
		__ __ __ __ __ __ __ __ __ __ __ __ __ __ __ __ __ __ __ __ __ __ XX XX XX XX XX XX XX XX XX XX XX XX XX XX XX XX __ __ __ __ __ __ __ __ __ __ __ __ __ __ __ __ __ __ __ __ __ __
		__ __ __ __ __ __ __ __ __ __ __ __ __ __ __ __ __ __ __ __ XX XX XX XX XX XX XX XX XX XX XX XX XX XX XX XX XX XX XX XX __ __ __ __ __ __ __ __ __ __ __ __ __ __ __ __ __ __ __ __
		__ __ __ __ __ __ __ __ __ __ __ __ __ __ __ __ __ __ XX XX XX XX XX XX XX XX XX XX XX XX XX XX XX XX XX XX XX XX XX XX XX XX __ __ __ __ __ __ __ __ __ __ __ __ __ __ __ __ __ __
		__ __ __ __ __ __ __ __ __ __ __ __ __ __ __ __ XX XX XX XX XX XX XX XX XX XX XX XX XX XX XX XX XX XX XX XX XX XX XX XX XX XX XX XX __ __ __ __ __ __ __ __ __ __ __ __ __ __ __ __
		__ __ __ __ __ __ __ __ __ __ __ __ __ __ XX XX XX XX XX XX XX XX XX XX XX XX XX XX XX XX XX XX XX XX XX XX XX XX XX XX XX XX XX XX XX XX __ __ __ __ __ __ __ __ __ __ __ __ __ __
		__ __ __ __ __ __ __ __ __ __ __ __ XX XX XX XX XX XX XX XX XX XX XX XX XX XX XX XX XX XX XX XX XX XX XX XX XX XX XX XX XX XX XX XX XX XX XX XX __ __ __ __ __ __ __ __ __ __ __ __
		__ __ __ __ __ __ __ __ __ __ XX XX XX XX XX XX XX XX XX XX XX XX XX XX XX XX XX XX XX XX XX XX XX XX XX XX XX XX XX XX XX XX XX XX XX XX XX XX XX XX __ __ __ __ __ __ __ __ __ __
		__ __ __ __ __ __ __ __ XX XX XX XX XX XX XX XX XX XX XX XX XX XX XX XX XX XX XX XX XX XX XX XX XX XX XX XX XX XX XX XX XX XX XX XX XX XX XX XX XX XX XX XX __ __ __ __ __ __ __ __
		__ __ __ __ __ __ XX XX XX XX XX XX XX XX XX XX XX XX XX XX XX XX XX XX XX XX XX XX XX XX XX XX XX XX XX XX XX XX XX XX XX XX XX XX XX XX XX XX XX XX XX XX XX XX __ __ __ __ __ __
		__ __ __ __ XX XX XX XX XX XX XX XX XX XX XX XX XX XX XX XX XX XX XX XX XX XX XX XX XX XX XX XX XX XX XX XX XX XX XX XX XX XX XX XX XX XX XX XX XX XX XX XX XX XX XX XX __ __ __ __
		__ __ XX XX XX XX XX XX XX XX XX XX XX XX XX XX XX XX XX XX XX XX XX XX XX XX XX XX XX XX XX XX XX XX XX XX XX XX XX XX XX XX XX XX XX XX XX XX XX XX XX XX XX XX XX XX XX XX __ __
		XX XX XX XX XX XX XX XX XX XX XX XX XX XX XX XX XX XX XX XX XX XX XX XX XX XX XX XX XX XX XX XX XX XX XX XX XX XX XX XX XX XX XX XX XX XX XX XX XX XX XX XX XX XX XX XX XX XX XX XX
		__ __ XX XX XX XX XX XX XX XX XX XX XX XX XX XX XX XX XX XX XX XX XX XX XX XX XX XX XX XX XX XX XX XX XX XX XX XX XX XX XX XX XX XX XX XX XX XX XX XX XX XX XX XX XX XX XX XX __ __
		__ __ __ __ XX XX XX XX XX XX XX XX XX XX XX XX XX XX XX XX XX XX XX XX XX XX XX XX XX XX XX XX XX XX XX XX XX XX XX XX XX XX XX XX XX XX XX XX XX XX XX XX XX XX XX XX __ __ __ __
		__ __ __ __ __ __ XX XX XX XX XX XX XX XX XX XX XX XX XX XX XX XX XX XX XX XX XX XX XX XX XX XX XX XX XX XX XX XX XX XX XX XX XX XX XX XX XX XX XX XX XX XX XX XX __ __ __ __ __ __
		__ __ __ __ __ __ __ __ XX XX XX XX XX XX XX XX XX XX XX XX XX XX XX XX XX XX XX XX XX XX XX XX XX XX XX XX XX XX XX XX XX XX XX XX XX XX XX XX XX XX XX XX __ __ __ __ __ __ __ __
		__ __ __ __ __ __ __ __ __ __ XX XX XX XX XX XX XX XX XX XX XX XX XX XX XX XX XX XX XX XX XX XX XX XX XX XX XX XX XX XX XX XX XX XX XX XX XX XX XX XX __ __ __ __ __ __ __ __ __ __
		__ __ __ __ __ __ __ __ __ __ __ __ XX XX XX XX XX XX XX XX XX XX XX XX XX XX XX XX XX XX XX XX XX XX XX XX XX XX XX XX XX XX XX XX XX XX XX XX __ __ __ __ __ __ __ __ __ __ __ __
		__ __ __ __ __ __ __ __ __ __ __ __ __ __ XX XX XX XX XX XX XX XX XX XX XX XX XX XX XX XX XX XX XX XX XX XX XX XX XX XX XX XX XX XX XX XX __ __ __ __ __ __ __ __ __ __ __ __ __ __
		__ __ __ __ __ __ __ __ __ __ __ __ __ __ __ __ XX XX XX XX XX XX XX XX XX XX XX XX XX XX XX XX XX XX XX XX XX XX XX XX XX XX XX XX __ __ __ __ __ __ __ __ __ __ __ __ __ __ __ __
		__ __ __ __ __ __ __ __ __ __ __ __ __ __ __ __ __ __ XX XX XX XX XX XX XX XX XX XX XX XX XX XX XX XX XX XX XX XX XX XX XX XX __ __ __ __ __ __ __ __ __ __ __ __ __ __ __ __ __ __
		__ __ __ __ __ __ __ __ __ __ __ __ __ __ __ __ __ __ __ __ XX XX XX XX XX XX XX XX XX XX XX XX XX XX XX XX XX XX XX XX __ __ __ __ __ __ __ __ __ __ __ __ __ __ __ __ __ __ __ __
		__ __ __ __ __ __ __ __ __ __ __ __ __ __ __ __ __ __ __ __ __ __ XX XX XX XX XX XX XX XX XX XX XX XX XX XX XX XX __ __ __ __ __ __ __ __ __ __ __ __ __ __ __ __ __ __ __ __ __ __
		__ __ __ __ __ __ __ __ __ __ __ __ __ __ __ __ __ __ __ __ __ __ __ __ XX XX XX XX XX XX XX XX XX XX XX XX __ __ __ __ __ __ __ __ __ __ __ __ __ __ __ __ __ __ __ __ __ __ __ __
		__ __ __ __ __ __ __ __ __ __ __ __ __ __ __ __ __ __ __ __ __ __ __ __ __ __ XX XX XX XX XX XX XX XX __ __ __ __ __ __ __ __ __ __ __ __ __ __ __ __ __ __ __ __ __ __ __ __ __ __
		__ __ __ __ __ __ __ __ __ __ __ __ __ __ __ __ __ __ __ __ __ __ __ __ __ __ __ __ XX XX XX XX __ __ __ __ __ __ __ __ __ __ __ __ __ __ __ __ __ __ __ __ __ __ __ __ __ __ __ __
		__ __ __ __ __ __ __ __ __ __ __ __ __ __ __ __ __ __ __ __ __ __ __ __ __ __ __ __ __ __ __ __ __ __ __ __ __ __ __ __ __ __ __ __ __ __ __ __ __ __ __ __ __ __ __ __ __ __ __ __
	};
	#undef __
	#undef XX

	if (drawer != NULL) {
		IsoDrawData.HalfbrightMask = DSurface::Get_Halfbright_Mask();
		if (cell_variation != 0) {
			IsometricTileTypeClass * next = ((IsometricTileTypeClass *)this)->Next_Tile_From_Set(cell_variation);
			if (next != this) {
				next->Draw_Tile(drawer, subtile, surface, x, y, cliprect, height, brightness, use_z, 0, fill, depth_only, fog, fog_color);
				return;
			}
		}

		int drawx = x;
		int drawy = y;
		bool clipped_out = false;
		AlphaLightingRemapClass * aremap = AlphaLightingRemapInit.Init(drawer->IntensityLevels);
		IsoDrawData.LightRemap = aremap->Get_Table(brightness);
		IsoDrawData.PixelTranslate = (unsigned short *)drawer->IntensityTranslator;

		if (!IsoSpanTablesBuilt) {
			for (int row = 0; row < ISO_DRAW_HEIGHT; ++row) {
				int cell_offset = row * ISO_DRAW_WIDTH;
				int span_count;
				int first_col;
				for (first_col = 0; first_col < ISO_DRAW_WIDTH; ++first_col) {
					if (_tilemask[cell_offset + first_col] != 32) {
						for (span_count = 1; first_col + span_count < ISO_DRAW_WIDTH; ++span_count) {
							if (_tilemask[cell_offset + first_col + span_count] == 32) {
								break;
							}
						}
						break;
					}
				}
				if (first_col >= ISO_DRAW_WIDTH) {
					first_col = 0;
					span_count = 0;
				}
				int base = _iso_row_bases[row];
				for (int i = 0; i < ISO_DRAW_WIDTH; ++i) {
					int startcol = first_col - i;
					_iso_start_cols[cell_offset + i] = max(0, startcol);
					_iso_row_offsets[cell_offset + i] = (unsigned short)(base + MAX(0, i - first_col));
				}
				unsigned char * runp = &_iso_run_lengths[ISO_DRAW_WIDTH-1][cell_offset];
				for (int width = ISO_DRAW_WIDTH; width > 0; --width) {
					for (i = 0; i < ISO_DRAW_WIDTH; ++i) {
						int run = span_count - max(0, i - first_col) - max(0, span_count + first_col - width);
						runp[i] = max(0, run);
					}
					runp -= (ISO_DRAW_WIDTH*ISO_DRAW_HEIGHT);
				}
			}
			IsoSpanTablesBuilt = 1;
		}

		if (surface.Bytes_Per_Pixel() == 2) {
			const IsoTileSet * set = (const IsoTileSet *)this->Get_Image_Data();
			if (set != NULL) {
				if (use_z) {
					IsoDrawData.BaseDepth = (unsigned short)(LOWORD(DepthBuffer->Bounds.Y) + LOWORD(DepthBuffer->ScrollOffset) - y - LOWORD(set->Height));
					IsoDrawData.BaseDepth += height * set->Height / -2;
				}

				const IsoTileRecord * record = set->Fetch_Record_Pointer(subtile);
				if (record == NULL) {
					return;
				}

				int spanh = ISO_DRAW_HEIGHT;
				IsoDrawData.SpanWidth = ISO_DRAW_WIDTH;
				IsoDrawData.SpanHeight = spanh;
				IsoDrawData.ClipLeft = 0;
				IsoDrawData.ClipTop = 0;
				IsoDrawData.RowSrcOffset = _iso_row_offsets;
				IsoDrawData.RowStartCol = (unsigned char *)_iso_start_cols;
				IsoDrawData.RowRunLength = (unsigned char *)_iso_run_lengths;

				if (x < cliprect.X) {
					IsoDrawData.SpanWidth = x - cliprect.X + IsoDrawData.SpanWidth;
					IsoDrawData.ClipLeft = cliprect.X - x;
					drawx = cliprect.X;
					if (IsoDrawData.SpanWidth <= 0) {
						clipped_out = true;
					}
				}
				if (y < cliprect.Y) {
					spanh = y - cliprect.Y + IsoDrawData.SpanHeight;
					IsoDrawData.SpanHeight = spanh;
					IsoDrawData.ClipTop = cliprect.Y - y;
					drawy = cliprect.Y;

					if (IsoDrawData.SpanHeight <= 0) {
						clipped_out = true;
					}
				}

				int right_clip = ISO_DRAW_WIDTH-1;
				if (drawx + IsoDrawData.SpanWidth > (cliprect.Width + cliprect.X)) {
					int overhang = IsoDrawData.SpanWidth - cliprect.Width - cliprect.X + drawx;
					IsoDrawData.SpanWidth -= overhang;
					right_clip -= overhang;
					if (IsoDrawData.SpanWidth <= 0) {
						clipped_out = true;
					}
				}
				int clip_bottom = cliprect.Y + cliprect.Height;
				if (IsoDrawData.SpanHeight + drawy > clip_bottom) {
					IsoDrawData.SpanHeight = cliprect.Height - drawy + cliprect.Y;
					if (IsoDrawData.SpanHeight <= 0) {
						clipped_out = true;
					}
				}

				bool skip_extra = false;
				if (!clipped_out) {
					if (IsoDrawData.ClipLeft > ISO_DRAW_WIDTH-1) {
						IsoDrawData.ClipLeft = ISO_DRAW_WIDTH-1;
					}
					if (IsoDrawData.ClipTop > ISO_DRAW_HEIGHT-1) {
						IsoDrawData.ClipTop = ISO_DRAW_HEIGHT-1;
					}

					int table_off = IsoDrawData.ClipLeft + ISO_DRAW_WIDTH * IsoDrawData.ClipTop;
					IsoDrawData.RowSrcOffset = &_iso_row_offsets[table_off];
					IsoDrawData.RowStartCol = (unsigned char *)&_iso_start_cols[table_off];
					IsoDrawData.RowRunLength = (unsigned char *)&_iso_run_lengths[MAX(0, right_clip)][table_off];
					IsoDrawData.SurfacePitch = surface.Stride();
					IsoDrawData.DestPtr = (unsigned short *)surface.Lock(Point2D(drawx, drawy));
					if (IsoDrawData.DestPtr == NULL) {
						skip_extra = true;
					} else {

						if (!record->IsHasZData) {
							use_z = 0;
						} else if (use_z) {
							IsoDrawData.DepthPtr = (unsigned short *)DepthBuffer->Get_Buffer_Offset(Point2D(drawx, drawy - TacticalRect.Y));
							IsoDrawData.DepthWidth = DepthBuffer->BufferWidth;
						}
						IsoDrawData.AlphaPtr = (unsigned short *)AlphaBuffer->Get_Buffer_Offset(Point2D(drawx, drawy - TacticalRect.Y));

						IsoDrawData.AlphaWidth = AlphaBuffer->Get_Buffer_Width();
						IsoDrawData.SrcPixel = (unsigned char const *)(record + 1);
						unsigned char const * image_start = IsoDrawData.SrcPixel;
						if (fill || fog) {
							IsoDrawData.FillDepth = 0;
						} else {
							IsoDrawData.FillDepth = 0xFFFF;
						}
						IsoDrawData.FogColor = IsoDrawData.HalfbrightMask & (fog_color >> 1);
						if (use_z && record->IsHasZData) {
							IsoDrawData.SrcDepth = (unsigned char const *)record + record->ZDataOffset;
						}
						IsoDrawData.ImageBase = (unsigned char const *)(record + 1);
						IsoDrawData.DepthBase = IsoDrawData.SrcDepth;

						if (use_z) {

							if ((unsigned int)IsoDrawData.DepthPtr + (IsoDrawData.SpanWidth + 2 + IsoDrawData.SpanHeight * DepthBuffer->BufferWidth) * sizeof(*IsoDrawData.DepthPtr) >= DepthBuffer->Get_Buffer_End()) {
								if (fill) {

									for (int row = 0; row < IsoDrawData.SpanHeight; ++row) {
										int start = *IsoDrawData.RowStartCol;
										IsoDrawData.RowDest = IsoDrawData.DestPtr;
										IsoDrawData.RowDepth = IsoDrawData.DepthPtr;
										IsoDrawData.DestPtr = IsoDrawData.DestPtr + start;
										IsoDrawData.DepthPtr = IsoDrawData.DepthPtr + start;
										IsoDrawData.DepthPtr = (unsigned short *)DepthBuffer->Wrap_Overflow((unsigned int)IsoDrawData.DepthPtr);
										int run = *IsoDrawData.RowRunLength;
										if (run > 0) {
											do {
												*IsoDrawData.DepthPtr = IsoDrawData.FillDepth;
												*IsoDrawData.DestPtr = (unsigned short)IsoDrawData.FogColor;
												++IsoDrawData.DestPtr;
												++IsoDrawData.DepthPtr;
												IsoDrawData.DepthPtr = (unsigned short *)DepthBuffer->Wrap_Overflow((unsigned int)IsoDrawData.DepthPtr);
												--run;
											} while (run != 0);
										}
										IsoDrawData.DestPtr = (unsigned short *)((char *)IsoDrawData.RowDest + IsoDrawData.SurfacePitch);
										IsoDrawData.DepthPtr = &IsoDrawData.RowDepth[IsoDrawData.DepthWidth];

										IsoDrawData.RowStartCol += ISO_DRAW_WIDTH;
										IsoDrawData.RowRunLength += ISO_DRAW_WIDTH;
									}
								} else if (depth_only) {

									for (int row = 0; row < IsoDrawData.SpanHeight; ++row) {
										int start = *IsoDrawData.RowStartCol;
										IsoDrawData.RowDepth = IsoDrawData.DepthPtr;
										IsoDrawData.DepthPtr += start;
										IsoDrawData.DepthPtr = (unsigned short *)DepthBuffer->Wrap_Overflow((unsigned int)IsoDrawData.DepthPtr);
										int run = *IsoDrawData.RowRunLength;
										if (run > 0) {
											do {
												*IsoDrawData.DepthPtr = IsoDrawData.FillDepth;
												++IsoDrawData.DepthPtr;
												IsoDrawData.DepthPtr = (unsigned short *)DepthBuffer->Wrap_Overflow((unsigned int)IsoDrawData.DepthPtr);
												--run;
											} while (run != 0);
										}
										IsoDrawData.DepthPtr = &IsoDrawData.RowDepth[IsoDrawData.DepthWidth];
										IsoDrawData.RowStartCol += ISO_DRAW_WIDTH;
										IsoDrawData.RowRunLength += ISO_DRAW_WIDTH;
									}
								} else if (fog) {
									if (!Rule->IsBlendedFog) {

										for (int row = 0; row < IsoDrawData.SpanHeight; ++row) {
											int rowoff = *IsoDrawData.RowSrcOffset;
											IsoDrawData.SrcPixel = IsoDrawData.ImageBase + rowoff;
											int start = *IsoDrawData.RowStartCol;
											IsoDrawData.RowDest = IsoDrawData.DestPtr;
											IsoDrawData.RowDepth = IsoDrawData.DepthPtr;
											IsoDrawData.DestPtr = IsoDrawData.DestPtr + start;
											IsoDrawData.DepthPtr = IsoDrawData.DepthPtr + start;
											IsoDrawData.DepthPtr = (unsigned short *)DepthBuffer->Wrap_Overflow((unsigned int)IsoDrawData.DepthPtr);
											int run = *IsoDrawData.RowRunLength;
											int checker = (IsoDrawData.SrcPixel - image_start + row + IsoDrawData.ClipTop) & 1;
											while (run > 0) {
													if (checker) {
														*IsoDrawData.DestPtr = (unsigned short)IsoDrawData.FogColor;
													}
													*IsoDrawData.DepthPtr = 0;
													checker = checker == 0;
													++IsoDrawData.SrcPixel;
													++IsoDrawData.DestPtr;
													++IsoDrawData.DepthPtr;
													IsoDrawData.DepthPtr = (unsigned short *)DepthBuffer->Wrap_Overflow((unsigned int)IsoDrawData.DepthPtr);
													--run;
												}
											IsoDrawData.DestPtr = (unsigned short *)((char *)IsoDrawData.RowDest + IsoDrawData.SurfacePitch);
											IsoDrawData.DepthPtr = &IsoDrawData.RowDepth[IsoDrawData.DepthWidth];

											IsoDrawData.RowStartCol += ISO_DRAW_WIDTH;
											IsoDrawData.RowRunLength += ISO_DRAW_WIDTH;
										}
									} else {

										for (int row = 0; row < IsoDrawData.SpanHeight; ++row) {
											IsoDrawData.SrcPixel = IsoDrawData.ImageBase + *IsoDrawData.RowSrcOffset;
											int start = *IsoDrawData.RowStartCol;
											IsoDrawData.RowDest = IsoDrawData.DestPtr;
											IsoDrawData.RowDepth = IsoDrawData.DepthPtr;
											IsoDrawData.DestPtr = IsoDrawData.DestPtr + start;
											IsoDrawData.DepthPtr = IsoDrawData.DepthPtr + start;
											IsoDrawData.DepthPtr = (unsigned short *)DepthBuffer->Wrap_Overflow((unsigned int)IsoDrawData.DepthPtr);
											int run = *IsoDrawData.RowRunLength;
											if (run > 0) {
												do {
													if (*IsoDrawData.DepthPtr > (int)IsoDrawData.FillDepth) {
														*IsoDrawData.DestPtr = (unsigned short)IsoDrawData.FogColor + (IsoDrawData.HalfbrightMask & (*IsoDrawData.DestPtr >> 1));
													}
													*IsoDrawData.DepthPtr = 0;
													++IsoDrawData.SrcPixel;
													++IsoDrawData.DestPtr;
													++IsoDrawData.DepthPtr;
													IsoDrawData.DepthPtr = (unsigned short *)DepthBuffer->Wrap_Overflow((unsigned int)IsoDrawData.DepthPtr);
													--run;
												} while (run != 0);
											}
											IsoDrawData.DestPtr = (unsigned short *)((char *)IsoDrawData.RowDest + IsoDrawData.SurfacePitch);
											IsoDrawData.DepthPtr = &IsoDrawData.RowDepth[IsoDrawData.DepthWidth];

											IsoDrawData.RowStartCol += ISO_DRAW_WIDTH;
											IsoDrawData.RowRunLength += ISO_DRAW_WIDTH;
										}
									}
								} else {

									for (int row = 0; row < IsoDrawData.SpanHeight; ++row) {
										int rowoff = *IsoDrawData.RowSrcOffset;
										IsoDrawData.SrcPixel = IsoDrawData.ImageBase + rowoff;
										IsoDrawData.SrcDepth = IsoDrawData.DepthBase + rowoff;
										int startcol = *IsoDrawData.RowStartCol;
										IsoDrawData.RowDest = IsoDrawData.DestPtr;
										IsoDrawData.RowDepth = IsoDrawData.DepthPtr;
										IsoDrawData.DestPtr = IsoDrawData.DestPtr + startcol;
										IsoDrawData.DepthPtr = IsoDrawData.DepthPtr + startcol;
										IsoDrawData.DepthPtr = (unsigned short *)DepthBuffer->Wrap_Overflow((unsigned int)IsoDrawData.DepthPtr);
										IsoDrawData.RowAlpha = IsoDrawData.AlphaPtr;
										IsoDrawData.AlphaPtr = IsoDrawData.AlphaPtr + startcol;
										IsoDrawData.AlphaPtr = (unsigned short *)AlphaBuffer->Wrap_Overflow((unsigned int)IsoDrawData.AlphaPtr);
										int run = *IsoDrawData.RowRunLength;
										while (run > 0) {
																								if (*IsoDrawData.DepthPtr >= (unsigned short)(IsoDrawData.BaseDepth + *IsoDrawData.SrcDepth)) {
													*IsoDrawData.DepthPtr = IsoDrawData.BaseDepth + *IsoDrawData.SrcDepth;
													*IsoDrawData.DestPtr = IsoDrawData.PixelTranslate[*IsoDrawData.SrcPixel | IsoDrawData.LightRemap[*IsoDrawData.AlphaPtr]];
												}
												++IsoDrawData.SrcDepth;
												++IsoDrawData.SrcPixel;
												++IsoDrawData.DestPtr;
												++IsoDrawData.DepthPtr;
												IsoDrawData.DepthPtr = (unsigned short *)DepthBuffer->Wrap_Overflow((unsigned int)IsoDrawData.DepthPtr);
												++IsoDrawData.AlphaPtr;
												IsoDrawData.AlphaPtr = (unsigned short *)AlphaBuffer->Wrap_Overflow((unsigned int)IsoDrawData.AlphaPtr);
												--run;
											}
										IsoDrawData.DestPtr = (unsigned short *)((char *)IsoDrawData.RowDest + IsoDrawData.SurfacePitch);
										IsoDrawData.DepthPtr = &IsoDrawData.RowDepth[IsoDrawData.DepthWidth];

										IsoDrawData.AlphaPtr = &IsoDrawData.RowAlpha[IsoDrawData.AlphaWidth];

										IsoDrawData.RowSrcOffset += ISO_DRAW_WIDTH;
										IsoDrawData.RowStartCol += ISO_DRAW_WIDTH;
										IsoDrawData.RowRunLength += ISO_DRAW_WIDTH;
									}
								}
							} else if (!IsoTileUseAsmDrawFunc || depth_only || fill || fog) {
								if (fill) {

									for (int row = 0; row < IsoDrawData.SpanHeight; ++row) {
										int start = *IsoDrawData.RowStartCol;
										IsoDrawData.RowDest = IsoDrawData.DestPtr;
										IsoDrawData.RowDepth = IsoDrawData.DepthPtr;
										IsoDrawData.DepthPtr = IsoDrawData.DepthPtr + start;
										IsoDrawData.DestPtr = IsoDrawData.DestPtr + start;
										int run = *IsoDrawData.RowRunLength;
										if (run > 0) {
											do {
												*IsoDrawData.DepthPtr = IsoDrawData.FillDepth;
												*IsoDrawData.DestPtr = (unsigned short)IsoDrawData.FogColor;
												++IsoDrawData.DestPtr;
												++IsoDrawData.DepthPtr;
												--run;
											} while (run != 0);
										}
										IsoDrawData.DestPtr = (unsigned short *)((char *)IsoDrawData.RowDest + IsoDrawData.SurfacePitch);
										IsoDrawData.DepthPtr = &IsoDrawData.RowDepth[IsoDrawData.DepthWidth];

										IsoDrawData.RowStartCol += ISO_DRAW_WIDTH;
										IsoDrawData.RowRunLength += ISO_DRAW_WIDTH;
									}
								} else if (depth_only) {
									for (int row = 0; row < IsoDrawData.SpanHeight; ++row) {
										int start = *IsoDrawData.RowStartCol;
										IsoDrawData.RowDepth = IsoDrawData.DepthPtr;
										IsoDrawData.DepthPtr += start;
										int run = *IsoDrawData.RowRunLength;
										if (run > 0) {
											do {
												*IsoDrawData.DepthPtr = IsoDrawData.FillDepth;
												++IsoDrawData.DepthPtr;
												--run;
											} while (run != 0);
										}
										IsoDrawData.DepthPtr = &IsoDrawData.RowDepth[IsoDrawData.DepthWidth];
										IsoDrawData.RowStartCol += ISO_DRAW_WIDTH;
										IsoDrawData.RowRunLength += ISO_DRAW_WIDTH;
									}
								} else if (fog && !Rule->IsBlendedFog) {

										for (int row = 0; row < IsoDrawData.SpanHeight; ++row) {
											int rowoff = *IsoDrawData.RowSrcOffset;
											IsoDrawData.SrcPixel = IsoDrawData.ImageBase + rowoff;
											int start = *IsoDrawData.RowStartCol;
											IsoDrawData.RowDest = IsoDrawData.DestPtr;
											IsoDrawData.RowDepth = IsoDrawData.DepthPtr;
											IsoDrawData.DestPtr = IsoDrawData.DestPtr + start;
											IsoDrawData.DepthPtr = &IsoDrawData.DepthPtr[start];
											int run = *IsoDrawData.RowRunLength;
											int checker = IsoDrawData.SrcPixel - image_start;
											checker += row;
											checker += IsoDrawData.ClipTop;
											checker &= 1;
											if (run > 0) {
												do {
													if (checker) {
														*IsoDrawData.DestPtr = (unsigned short)IsoDrawData.FogColor;
													}
													*IsoDrawData.DepthPtr = 0;
													checker = checker == 0;
													++IsoDrawData.SrcPixel;
													++IsoDrawData.DestPtr;
													++IsoDrawData.DepthPtr;
													--run;
												} while (run != 0);
											}
											IsoDrawData.DestPtr = (unsigned short *)((char *)IsoDrawData.RowDest + IsoDrawData.SurfacePitch);
											IsoDrawData.DepthPtr = &IsoDrawData.RowDepth[IsoDrawData.DepthWidth];

											IsoDrawData.RowStartCol += ISO_DRAW_WIDTH;
											IsoDrawData.RowRunLength += ISO_DRAW_WIDTH;
										}
									} else if (fog) {

										for (int row = 0; row < IsoDrawData.SpanHeight; ++row) {
											IsoDrawData.SrcPixel = IsoDrawData.ImageBase + *IsoDrawData.RowSrcOffset;
											int start = *IsoDrawData.RowStartCol;
											IsoDrawData.RowDest = IsoDrawData.DestPtr;
											IsoDrawData.RowDepth = IsoDrawData.DepthPtr;
											IsoDrawData.DestPtr = IsoDrawData.DestPtr + start;
											IsoDrawData.DepthPtr = &IsoDrawData.DepthPtr[start];
											int run = *IsoDrawData.RowRunLength;
											if (run > 0) {
												do {
													if (*IsoDrawData.DepthPtr > (int)IsoDrawData.FillDepth) {
														*IsoDrawData.DestPtr = (unsigned short)IsoDrawData.FogColor + (IsoDrawData.HalfbrightMask & (*IsoDrawData.DestPtr >> 1));
													}
													*IsoDrawData.DepthPtr = 0;
													++IsoDrawData.SrcPixel;
													++IsoDrawData.DestPtr;
													++IsoDrawData.DepthPtr;
													--run;
												} while (run != 0);
											}
											IsoDrawData.DestPtr = (unsigned short *)((char *)IsoDrawData.RowDest + IsoDrawData.SurfacePitch);
											IsoDrawData.DepthPtr = &IsoDrawData.RowDepth[IsoDrawData.DepthWidth];

											IsoDrawData.RowStartCol += ISO_DRAW_WIDTH;
											IsoDrawData.RowRunLength += ISO_DRAW_WIDTH;
										}
									} else {

									for (int row = 0; row < IsoDrawData.SpanHeight; ++row) {
										int rowoff = *IsoDrawData.RowSrcOffset;
										IsoDrawData.SrcPixel = IsoDrawData.ImageBase + rowoff;
										IsoDrawData.SrcDepth = IsoDrawData.DepthBase + rowoff;
										int start = *IsoDrawData.RowStartCol;
										IsoDrawData.RowDest = IsoDrawData.DestPtr;
										IsoDrawData.RowDepth = IsoDrawData.DepthPtr;
										IsoDrawData.RowAlpha = IsoDrawData.AlphaPtr;
										IsoDrawData.DestPtr = IsoDrawData.DestPtr + start;
										IsoDrawData.DepthPtr = IsoDrawData.DepthPtr + start;
										IsoDrawData.AlphaPtr = IsoDrawData.AlphaPtr + start;
										int run = *IsoDrawData.RowRunLength;
										while (run > 0) {
																								if (*IsoDrawData.DepthPtr >= (unsigned short)(IsoDrawData.BaseDepth + *IsoDrawData.SrcDepth)) {
													*IsoDrawData.DepthPtr = IsoDrawData.BaseDepth + *IsoDrawData.SrcDepth;
													*IsoDrawData.DestPtr = IsoDrawData.PixelTranslate[*IsoDrawData.SrcPixel | IsoDrawData.LightRemap[*IsoDrawData.AlphaPtr]];
												}
												++IsoDrawData.SrcDepth;
												++IsoDrawData.SrcPixel;
												++IsoDrawData.DestPtr;
												++IsoDrawData.DepthPtr;
												++IsoDrawData.AlphaPtr;
												--run;
											}
										IsoDrawData.DestPtr = (unsigned short *)((char *)IsoDrawData.RowDest + IsoDrawData.SurfacePitch);
										IsoDrawData.DepthPtr = &IsoDrawData.RowDepth[IsoDrawData.DepthWidth];

										IsoDrawData.AlphaPtr = &IsoDrawData.RowAlpha[IsoDrawData.AlphaWidth];

										IsoDrawData.RowSrcOffset += ISO_DRAW_WIDTH;
										IsoDrawData.RowStartCol += ISO_DRAW_WIDTH;
										IsoDrawData.RowRunLength += ISO_DRAW_WIDTH;
									}
								}
							}
						} else {
							if ((unsigned int)IsoDrawData.AlphaPtr + (IsoDrawData.SpanWidth + 2 + IsoDrawData.SpanHeight * AlphaBuffer->Get_Buffer_Width()) * sizeof(*IsoDrawData.AlphaPtr) >= AlphaBuffer->Get_Buffer_End()) {

								for (int row = 0; row < IsoDrawData.SpanHeight; ++row) {
									IsoDrawData.SrcPixel = IsoDrawData.ImageBase + *IsoDrawData.RowSrcOffset;
									int startcol = *IsoDrawData.RowStartCol;
									IsoDrawData.RowDest = IsoDrawData.DestPtr;
									IsoDrawData.RowAlpha = IsoDrawData.AlphaPtr;
									IsoDrawData.DestPtr = IsoDrawData.DestPtr + startcol;
									IsoDrawData.AlphaPtr = IsoDrawData.AlphaPtr + startcol;
									IsoDrawData.AlphaPtr = (unsigned short *)AlphaBuffer->Wrap_Overflow((unsigned int)IsoDrawData.AlphaPtr);
									int run = *IsoDrawData.RowRunLength;
									if (run > 0) {
										do {
											*IsoDrawData.DestPtr = IsoDrawData.PixelTranslate[*IsoDrawData.SrcPixel | IsoDrawData.LightRemap[*IsoDrawData.AlphaPtr]];
											++IsoDrawData.DestPtr;
											++IsoDrawData.SrcPixel;
											++IsoDrawData.AlphaPtr;
											IsoDrawData.AlphaPtr = (unsigned short *)AlphaBuffer->Wrap_Overflow((unsigned int)IsoDrawData.AlphaPtr);
											--run;
										} while (run != 0);
									}
									IsoDrawData.DestPtr = (unsigned short *)((char *)IsoDrawData.RowDest + IsoDrawData.SurfacePitch);
									IsoDrawData.AlphaPtr = &IsoDrawData.RowAlpha[IsoDrawData.AlphaWidth];

									IsoDrawData.RowSrcOffset += ISO_DRAW_WIDTH;
									IsoDrawData.RowStartCol += ISO_DRAW_WIDTH;
									IsoDrawData.RowRunLength += ISO_DRAW_WIDTH;
								}
							} else {

								for (int row = 0; row < IsoDrawData.SpanHeight; ++row) {
									IsoDrawData.SrcPixel = IsoDrawData.ImageBase + *IsoDrawData.RowSrcOffset;
									int startcol = *IsoDrawData.RowStartCol;
									IsoDrawData.RowDest = IsoDrawData.DestPtr;
									IsoDrawData.RowAlpha = IsoDrawData.AlphaPtr;
									IsoDrawData.DestPtr = IsoDrawData.DestPtr + startcol;
									IsoDrawData.AlphaPtr = IsoDrawData.AlphaPtr + startcol;
									int run = *IsoDrawData.RowRunLength;
									if (run > 0) {
										do {
											*IsoDrawData.DestPtr = IsoDrawData.PixelTranslate[*IsoDrawData.SrcPixel | IsoDrawData.LightRemap[*IsoDrawData.AlphaPtr]];
											++IsoDrawData.DestPtr;
											++IsoDrawData.SrcPixel;
											++IsoDrawData.AlphaPtr;
											--run;
										} while (run != 0);
									}
									IsoDrawData.DestPtr = (unsigned short *)((char *)IsoDrawData.RowDest + IsoDrawData.SurfacePitch);
									IsoDrawData.RowSrcOffset += ISO_DRAW_WIDTH;
									IsoDrawData.AlphaPtr = &IsoDrawData.RowAlpha[IsoDrawData.AlphaWidth];

									IsoDrawData.RowStartCol += ISO_DRAW_WIDTH;
									IsoDrawData.RowRunLength += ISO_DRAW_WIDTH;
								}
							}
						}
						surface.Unlock();
					}
				}

				if (!skip_extra) {
					if (record->IsHasExtraData && !fill && !depth_only && !fog) {
						drawx = record->ExtraX - record->X + x;
						drawy = record->ExtraY - record->Y + y;
						IsoDrawData.SpanWidth = record->ExtraWidth;
						IsoDrawData.SpanHeight = record->ExtraHeight;
						IsoDrawData.ClipLeft = 0;
						IsoDrawData.ClipTop = 0;
						bool extra_ok = true;

						if (drawx < cliprect.X) {
							IsoDrawData.SpanWidth = drawx - cliprect.X + IsoDrawData.SpanWidth;
							IsoDrawData.ClipLeft = cliprect.X - drawx;
							drawx = cliprect.X;
							if (IsoDrawData.SpanWidth <= 0) {
								extra_ok = false;
							}
						}
						if (extra_ok && drawy < cliprect.Y) {
							IsoDrawData.SpanHeight = drawy - cliprect.Y + IsoDrawData.SpanHeight;
							IsoDrawData.ClipTop = cliprect.Y - drawy;
							drawy = cliprect.Y;
							if (IsoDrawData.SpanHeight <= 0) {
								extra_ok = false;
							}
						}
						if (extra_ok && (int)IsoDrawData.SpanWidth + drawx > (cliprect.Width + cliprect.X)) {
							IsoDrawData.SpanWidth = cliprect.Width - drawx + cliprect.X;
							if (IsoDrawData.SpanWidth <= 0) {
								extra_ok = false;
							}
						}
						if (extra_ok && IsoDrawData.SpanHeight + drawy > clip_bottom) {
							IsoDrawData.SpanHeight = cliprect.Height - drawy + cliprect.Y;
							if (IsoDrawData.SpanHeight <= 0) {
								extra_ok = false;
							}
						}
						if (extra_ok) {
							IsoDrawData.ImageRowStep = record->ExtraWidth - IsoDrawData.SpanWidth;
							IsoDrawData.SurfacePitch = surface.Stride() - IsoDrawData.SpanWidth * surface.Bytes_Per_Pixel();
							if (use_z) {
								IsoDrawData.DepthPtr = (unsigned short *)DepthBuffer->Get_Buffer_Offset(Point2D(drawx, drawy - TacticalRect.Y));
								IsoDrawData.DepthWidth = DepthBuffer->BufferWidth - IsoDrawData.SpanWidth;
							}
							IsoDrawData.AlphaPtr = (unsigned short *)AlphaBuffer->Get_Buffer_Offset(Point2D(drawx, drawy - TacticalRect.Y));
							IsoDrawData.AlphaWidth = AlphaBuffer->Get_Buffer_Width() - IsoDrawData.SpanWidth;

							IsoDrawData.DestPtr = (unsigned short *)surface.Lock(Point2D(drawx, drawy));
							if (IsoDrawData.DestPtr != NULL) {
								IsoDrawData.SrcPixel = (unsigned char const *)record + record->ExtraOffset + IsoDrawData.ClipLeft;
								IsoDrawData.SrcPixel = IsoDrawData.ClipTop * record->ExtraWidth + IsoDrawData.SrcPixel;
								if (use_z) {
									IsoDrawData.SrcDepth = (unsigned char const *)record + record->ExtraZOffset + IsoDrawData.ClipLeft;
									IsoDrawData.SrcDepth = IsoDrawData.ClipTop * record->ExtraWidth + IsoDrawData.SrcDepth;
									if ((unsigned int)IsoDrawData.DepthPtr + (IsoDrawData.SpanWidth + 2 + IsoDrawData.SpanHeight * DepthBuffer->BufferWidth) * sizeof(*IsoDrawData.DepthPtr) >= DepthBuffer->Get_Buffer_End()) {

										for (int row = 0; row < IsoDrawData.SpanHeight; ++row) {
											for (int col = 0; col < (int)IsoDrawData.SpanWidth; ++col) {
												if (*IsoDrawData.SrcPixel) {
													if (*IsoDrawData.DepthPtr >= (unsigned short)(IsoDrawData.BaseDepth + *IsoDrawData.SrcDepth)) {
														*IsoDrawData.DestPtr = IsoDrawData.PixelTranslate[*IsoDrawData.SrcPixel | IsoDrawData.LightRemap[*IsoDrawData.AlphaPtr]];
														*IsoDrawData.DepthPtr = IsoDrawData.BaseDepth + *IsoDrawData.SrcDepth;
													}
												}
												++IsoDrawData.DestPtr;
												++IsoDrawData.SrcPixel;
												++IsoDrawData.SrcDepth;
												++IsoDrawData.DepthPtr;
												IsoDrawData.DepthPtr = (unsigned short *)DepthBuffer->Wrap_Overflow((unsigned int)IsoDrawData.DepthPtr);
												++IsoDrawData.AlphaPtr;
												IsoDrawData.AlphaPtr = (unsigned short *)AlphaBuffer->Wrap_Overflow((unsigned int)IsoDrawData.AlphaPtr);
											}
											IsoDrawData.DestPtr = (unsigned short *)((char *)IsoDrawData.DestPtr + IsoDrawData.SurfacePitch);
											IsoDrawData.SrcPixel += IsoDrawData.ImageRowStep;
											IsoDrawData.SrcDepth += IsoDrawData.ImageRowStep;
											IsoDrawData.DepthPtr = &IsoDrawData.DepthPtr[IsoDrawData.DepthWidth];
											IsoDrawData.DepthPtr = (unsigned short *)DepthBuffer->Wrap_Overflow((unsigned int)IsoDrawData.DepthPtr);
											IsoDrawData.AlphaPtr = &IsoDrawData.AlphaPtr[IsoDrawData.AlphaWidth];
											IsoDrawData.AlphaPtr = (unsigned short *)AlphaBuffer->Wrap_Overflow((unsigned int)IsoDrawData.AlphaPtr);
										}
									} else if (IsoTileUseAsmDrawFunc) {
										Iso_Blit_Asm2(&IsoDrawData);
									} else {

										for (int row = 0; row < IsoDrawData.SpanHeight; ++row) {
											for (int col = 0; col < (int)IsoDrawData.SpanWidth; ++col) {
												if (*IsoDrawData.SrcPixel) {
													if (*IsoDrawData.DepthPtr >= (unsigned short)(IsoDrawData.BaseDepth + *IsoDrawData.SrcDepth)) {
														*IsoDrawData.DestPtr = IsoDrawData.PixelTranslate[*IsoDrawData.SrcPixel | IsoDrawData.LightRemap[*IsoDrawData.AlphaPtr]];
														*IsoDrawData.DepthPtr = IsoDrawData.BaseDepth + *IsoDrawData.SrcDepth;
													}
												}
												++IsoDrawData.DestPtr;
												++IsoDrawData.SrcPixel;
												++IsoDrawData.SrcDepth;
												++IsoDrawData.DepthPtr;
												++IsoDrawData.AlphaPtr;
											}
											IsoDrawData.DestPtr = (unsigned short *)((char *)IsoDrawData.DestPtr + IsoDrawData.SurfacePitch);
											IsoDrawData.SrcPixel += IsoDrawData.ImageRowStep;
											IsoDrawData.SrcDepth += IsoDrawData.ImageRowStep;
											IsoDrawData.DepthPtr = &IsoDrawData.DepthPtr[IsoDrawData.DepthWidth];
											IsoDrawData.AlphaPtr = &IsoDrawData.AlphaPtr[IsoDrawData.AlphaWidth];
										}
									}
								} else if ((unsigned int)IsoDrawData.AlphaPtr + (IsoDrawData.SpanWidth + 2 + IsoDrawData.SpanHeight * AlphaBuffer->Get_Buffer_Width()) * sizeof(*IsoDrawData.AlphaPtr) >= AlphaBuffer->Get_Buffer_End()) {

									for (int row = 0; row < IsoDrawData.SpanHeight; ++row) {
										for (int col = 0; col < (int)IsoDrawData.SpanWidth; ++col) {
											if (*IsoDrawData.SrcPixel) {
												*IsoDrawData.DestPtr = IsoDrawData.PixelTranslate[*IsoDrawData.SrcPixel | IsoDrawData.LightRemap[*IsoDrawData.AlphaPtr]];
											}
											++IsoDrawData.DestPtr;
											++IsoDrawData.AlphaPtr;
											IsoDrawData.AlphaPtr = (unsigned short *)AlphaBuffer->Wrap_Overflow((unsigned int)IsoDrawData.AlphaPtr);
											++IsoDrawData.SrcPixel;
										}
										IsoDrawData.DestPtr = (unsigned short *)((char *)IsoDrawData.DestPtr + IsoDrawData.SurfacePitch);
										IsoDrawData.AlphaPtr = &IsoDrawData.AlphaPtr[IsoDrawData.AlphaWidth];
										IsoDrawData.AlphaPtr = (unsigned short *)AlphaBuffer->Wrap_Overflow((unsigned int)IsoDrawData.AlphaPtr);
										IsoDrawData.SrcPixel += IsoDrawData.ImageRowStep;
									}
								} else {

									for (int row = 0; row < IsoDrawData.SpanHeight; ++row) {
										for (int col = 0; col < (int)IsoDrawData.SpanWidth; ++col) {
											if (*IsoDrawData.SrcPixel) {
												*IsoDrawData.DestPtr = IsoDrawData.PixelTranslate[*IsoDrawData.SrcPixel | IsoDrawData.LightRemap[*IsoDrawData.AlphaPtr]];
											}
											++IsoDrawData.DestPtr;
											++IsoDrawData.SrcPixel;
											++IsoDrawData.AlphaPtr;
										}
										IsoDrawData.DestPtr = (unsigned short *)((char *)IsoDrawData.DestPtr + IsoDrawData.SurfacePitch);
										IsoDrawData.AlphaPtr = &IsoDrawData.AlphaPtr[IsoDrawData.AlphaWidth];
										IsoDrawData.SrcPixel += IsoDrawData.ImageRowStep;
									}
								}
								surface.Unlock();
							}
						}
					}
				}
			}
		}
		AlphaLightingRemapInit.Deinit(aremap);
	}
}
