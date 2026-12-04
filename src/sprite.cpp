// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright 2026 ra2-decomp contributors
// Copyright 2025 Electronic Arts Inc.; 2026 OpenTS contributors
// Derived from Electronic Arts source code; EA's GPL Section 7 terms apply (COPYING.md).


#include "always.h"
#include "rect.h"
#include "face.h"
#include "surface.h"

// SYNTHETIC: GAMEMD 0x006B8EE0 SYMBOL
// _$E2

class BitmapClass
{
	public:
		BitmapClass(int w, int h, unsigned char * data) :
			Width(w), Height(h), Data(data) {};

		int Width;
		int Height;
		unsigned char * Data;
};

int _SineTab[256] = {
0 ,6 ,12 , 18 , 25 , 31 , 37 , 43 , 49 , 56 , 62 , 68 , 74 , 80 , 86 ,
92 , 97 , 103 , 109 , 115 , 120 , 126 , 131 , 136 , 142 , 147 , 152 ,
157 , 162 , 167 , 171 , 176 , 180 , 185 , 189 , 193 , 197 , 201 , 205 ,
209 , 212 , 216 , 219 , 222 , 225 , 228 , 231 , 233 , 236 , 238 , 240 ,
243 , 244 , 246 , 248 , 249 , 251 , 252 , 253 , 254 , 254 , 255 , 255 ,
255 , 255 , 255 , 255 , 255 , 254 , 254 , 253 , 252 , 251 , 249 , 248 ,
246 , 245 , 243 , 241 , 238 , 236 , 234 , 231 , 228 , 225 , 222 , 219 ,
216 , 213 , 209 , 205 , 201 , 198 , 194 , 189 , 185 , 181 , 176 , 172 ,
167 , 162 , 157 , 152 , 147 , 142 , 137 , 131 , 126 , 120 , 115 , 109 ,
104 , 98 , 92 , 86 , 80 , 74 , 68 , 62 , 56 , 50 , 44 , 37 , 31 , 25 ,
19 , 12 , 6 , 0 , -5 , -12 , -18 , -24 , -30 , -37 , -43 , -49 , -55 ,
-61 , -67 , -73 , -79 , -85 , -91 , -97 , -103 , -109 , -114 , -120 ,
-125 , -131 , -136 , -141 , -147 , -152 , -157 , -162 , -166 , -171 ,
-176 , -180 , -185 , -189 , -193 , -197 , -201 , -205 , -208 , -212 ,
-215 , -219 , -222 , -225 , -228 , -231 , -233 , -236 , -238 , -240 ,
-242 , -244 , -246 , -248 , -249 , -250 , -252 , -253 , -254 , -254 ,
-255 , -255 , -255 , -255 , -255 , -255 , -255 , -254 , -254 , -253 ,
-252 , -251 , -249 , -248 , -246 , -245 , -243 , -241 , -239 , -236 ,
-234 , -231 , -228 , -226 , -223 , -219 , -216 , -213 , -209 , -206 ,
-202 , -198 , -194 , -190 , -185 , -181 , -177 , -172 , -167 , -162 ,
-158 , -153 , -148 , -142 , -137 , -132 , -126 , -121 , -115 , -110 ,
-104 , -98 , -92 , -86 , -81 , -75 , -69 , -62 , -56 , -50 , -44 ,
-38 , -32 , -25 , -19 , -13 , -7 ,
};
int _CosineTab[256] = {
256 , 255 , 255 , 255 , 254 , 254 , 253 , 252 , 251 , 249 , 248 , 246 ,
244 , 243 , 241 , 238 , 236 , 234 , 231 , 228 , 225 , 222 , 219 , 216 ,
212 , 209 , 205 , 201 , 197 , 193 , 189 , 185 , 181 , 176 , 171 , 167 ,
162 , 157 , 152 , 147 , 142 , 137 , 131 , 126 , 120 , 115 , 109 , 103 ,
98 , 92 , 86 , 80 , 74 , 68 , 62 , 56 , 50 , 43 , 37 , 31 , 25 , 19 ,
12 , 6 , 0 , -6 , -12 , -18 , -24 , -31 , -37 , -43 , -49 , -55 , -61 ,
-68 , -74 , -80 , -86 , -91 , -97 , -103 , -109 , -114 , -120 , -125 , -131 ,
-136 , -141 , -147 , -152 , -157 , -162 , -166 , -171 , -176 , -180 ,
-185 , -189 , -193 , -197 , -201 , -205 , -209 , -212 , -216 , -219 , -222 ,
-225 , -228 , -231 , -233 , -236 , -238 , -240 , -242 , -244 , -246 ,
-248 , -249 , -251 , -252 , -253 , -254 , -254 , -255 , -255 , -255 ,
-255 , -255 , -255 , -255 , -254 , -254 , -253 , -252 , -251 , -249 , -248 ,
-246 , -245 , -243 , -241 , -239 , -236 , -234 , -231 , -228 , -225 ,
-222 , -219 , -216 , -213 , -209 , -205 , -202 , -198 , -194 , -190 , -185 ,
-181 , -176 , -172 , -167 , -162 , -157 , -152 , -147 , -142 , -137 , -132 ,
-126 , -121 , -115 , -109 , -104 , -98 , -92 , -86 , -80 , -74 , -68 ,
-62 , -56 , -50 , -44 , -38 , -31 , -25 , -19 , -13 , -6 , 0 , 5 , 11 ,
18 , 24 , 30 , 36 , 43 , 49 , 55 , 61 , 67 , 73 , 79 , 85 , 91 , 97 , 103 ,
108 , 114 , 120 , 125 , 131 , 136 , 141 , 146 , 151 , 156 , 161 , 166 ,
171 , 176 , 180 , 184 , 189 , 193 , 197 , 201 , 205 , 208 , 212 , 215 ,
219 , 222 , 225 , 228 , 231 , 233 , 236 , 238 , 240 , 242 , 244 , 246 ,
248 , 249 , 250 , 252 , 253 , 253 , 254 , 255 , 255 , 255 ,
};

// FUNCTION: GAMEMD 0x006B8F00
void Scale_Rotate(Surface &surf, BitmapClass &bmp,Point2D const &pt,int scale,unsigned char angle)
{
	void *buf = surf.Lock();

	signed int scrpos;
	signed int temp;

	int i,j;
	int pxerror	=0;
	int pyerror	=0;
	int pixpos	=0;
	unsigned char pixel;

	Point2D p0;
	Point2D p1;
	Point2D p2;

	{
		angle &= DIR_MAX;
		int c = _CosineTab[angle];
 		int s = _SineTab[angle];
		int W = (scale*bmp.Width)>>1;
		int L = (scale*bmp.Height)>>1;

		p0.X = (pt.X + ((( (L*c) >> 8)-((W*s) >> 8)) >> 8));
		p0.Y = (pt.Y + (((-(L*s) >> 8)-((W*c) >> 8)) >> 8));
		p1.X = (pt.X + ((( (L*c) >> 8)+((W*s) >> 8)) >> 8));
		p1.Y = (pt.Y + (((-(L*s) >> 8)+((W*c) >> 8)) >> 8));
		p2.X = (pt.X + (((-(L*c) >> 8)-((W*s) >> 8)) >> 8));
		p2.Y = (pt.Y + ((( (L*s) >> 8)-((W*c) >> 8)) >> 8));
	}

	int f_deltax	=(p1.X-p0.X);
	int f_deltay	=(p1.Y-p0.Y);
	int f_error		=0;
	int f_xstep		=1;
	int f_ystep		=surf.Stride();

	int s_deltax	=(p2.X-p0.X);
	int s_deltay	=(p2.Y-p0.Y);
	int s_error		=0;
	int s_xstep		=1;
	int s_ystep		=surf.Stride();

	if (f_deltay<0) {
		f_deltay=-f_deltay;
		f_ystep=-surf.Stride();
	};

	if (f_deltax<0) {
		f_deltax=-f_deltax;
		f_xstep=-1;
	};

	if (s_deltay<0) {
		s_deltay=-s_deltay;
		s_ystep=-surf.Stride();
	};

	if (s_deltax<0) {
		s_deltax=-s_deltax;
		s_xstep=-1;
	};

	scrpos=p0.X+surf.Stride()*p0.Y;
	temp=scrpos;

	if (scrpos >= 0) {

		if (f_deltax>f_deltay) {

			for (j=0;j<s_deltay;j++)
			{
				if (scrpos < 0) break;
				temp=scrpos;

				for (i=0;i<f_deltax;i++)
				{
					pixel=bmp.Data[pixpos];
					if (pixel) ((unsigned char *)buf)[scrpos]=pixel;
					pxerror+=bmp.Width;
					while (pxerror>f_deltax)
					{
						pixpos++;
						pxerror-=f_deltax;
					};
					scrpos+=f_xstep;
					f_error+=f_deltay;
					if (f_error>f_deltax)
					{
						if (pixel) ((unsigned char *)buf)[scrpos]=pixel;
						f_error-=f_deltax;
						scrpos+=f_ystep;
					};
				};
				pxerror=0;
				pixpos-=bmp.Width-1;
				pyerror+=bmp.Height;

				while (pyerror>s_deltay)
				{
					pixpos+=bmp.Width;
					pyerror-=s_deltay;
				};

				f_error=0;
				scrpos=temp;
				scrpos+=s_ystep;
				s_error+=s_deltax;

				if (s_error>s_deltay)
				{
					s_error-=s_deltay;
					scrpos+=s_xstep;
				};
			}

		} else {

			for (j=0;j<s_deltax;j++)
			{
				if (scrpos < 0) break;
				temp=scrpos;

				for (i=0;i<f_deltay;i++)
				{
					pixel=bmp.Data[pixpos];
					if (pixel) ((unsigned char *)buf)[scrpos]=pixel;
					pxerror+=bmp.Width;
					while (pxerror>f_deltay)
					{
						pixpos++;
						pxerror-=f_deltay;
					};

					scrpos+=f_ystep;
					f_error+=f_deltax;
					if (f_error>f_deltay)
					{
						if (pixel) ((unsigned char *)buf)[scrpos]=pixel;
						f_error-=f_deltay;
						scrpos+=f_xstep;
					};
				};

				pxerror=0;
				pixpos-=bmp.Width-1;
				pyerror+=bmp.Height;
				while (pyerror>s_deltax)
				{
					pixpos+=bmp.Width;
					pyerror-=s_deltax;
				};

				scrpos=temp;
				scrpos+=s_xstep;
				s_error+=s_deltay;
				f_error=0;
				if (s_error>s_deltax)
				{
					s_error-=s_deltax;
					scrpos+=s_ystep;
				};
			}
		}
	}
	surf.Unlock();
}
