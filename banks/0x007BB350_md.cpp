// 99.6% raw / 99.8% norm (1478/1478 B), frame 0x38; STEERED like _steer (two gotos, Row_Is_Visible). Insert before Draw_Circle in src/xsurface.cpp.
// _steer plus meastes' lead: loop 1 plots 1 and 4 through point + Point2D(...) (Draw_Circle's idiom), end pixels as Point2D temporaries; left: plot 4's sum loads point.Y before pt.Y.
static inline bool Row_Is_Visible(int y, int top, int height)
{
	return(y >= top && y < top + height);
}

// FUNCTION: GAMEMD 0x007BB350
bool XSurface::Draw_Ellipse(Point2D point, int radx, int rady, Rect cliprect, int color)
{
	Point2D pt;
	Point2D pixel;
	int pitch = Stride() >> 1;

	int bottom = point.Y + rady;
	if (cliprect.Is_Point_Within(Point2D(point.X, bottom))) {
		pt = Point2D(point.X, bottom);
		Put_Pixel(pt, color);
	}
	int top = point.Y - rady;
	if (cliprect.Is_Point_Within(Point2D(point.X, top))) {
		pt = Point2D(point.X, top);
		Put_Pixel(pt, color);
	}

	int radx_squared = radx * radx;

	int rady_squared = rady * rady;
	pt.Y = rady;
	int product = rady * radx_squared;
	int yterm = 2 * product;
	int xterm = 0;
	int decision = radx_squared / 4 - product;

	int x = 0;
	int ypos;
	short * buffer = (short *)Lock();
	short * bottom_right = &buffer[(pitch * bottom) + point.X + x];
	short * top_left = &buffer[(pitch * top) + point.X - x];
	short * top_right = &buffer[(pitch * top) + point.X + x];
	short * bottom_left = &buffer[(pitch * bottom) + point.X - x];
	goto Advance_Flat;
	while (true) {
		pixel = point + Point2D(x, pt.Y);
		if (pixel.X >= cliprect.X && pixel.X < cliprect.X + cliprect.Width && Row_Is_Visible(pixel.Y, cliprect.Y, cliprect.Height)) {
			*bottom_right = color;
		}
		ypos = point.Y - pt.Y;
		if (point.X - x >= cliprect.X && point.X - x < cliprect.X + cliprect.Width && Row_Is_Visible(ypos, cliprect.Y, cliprect.Height)) {
			*top_left = color;
		}
		ypos = point.Y - pt.Y;
		if (point.X + x >= cliprect.X && point.X + x < cliprect.X + cliprect.Width && Row_Is_Visible(ypos, cliprect.Y, cliprect.Height)) {
			*top_right = color;
		}
		pixel = point + Point2D(-x, pt.Y);
		if (pixel.X >= cliprect.X && pixel.X < cliprect.X + cliprect.Width && Row_Is_Visible(pixel.Y, cliprect.Y, cliprect.Height)) {
			*bottom_left = color;
		}
	Advance_Flat:
		decision += xterm + rady_squared;
		if (decision >= 0) {
			yterm -= 2 * radx_squared;
			decision -= yterm;
			pt.Y--;

			bottom_right -= pitch;
			top_left += pitch;
			top_right += pitch;
			bottom_left -= pitch;
		}

		xterm += 2 * rady_squared;
		x++;
		bottom_right++;
		top_left--;
		top_right++;
		bottom_left--;

		if (xterm >= yterm) {
			break;
		}
	}

	int xright = point.X + radx;

	if (cliprect.Is_Point_Within(Point2D(xright, point.Y))) {
		Put_Pixel(Point2D(xright, point.Y), color);
	}

	int xleft = point.X - radx;
	if (cliprect.Is_Point_Within(Point2D(xleft, point.Y))) {
		Put_Pixel(Point2D(xleft, point.Y), color);
	}
	pt.Y = 0;
	product = radx * rady_squared;
	xterm = 2 * product;
	yterm = 0;
	decision = rady_squared / 4 - product;

	pt.X = radx;
	x = radx;

	int bottom_offset = pitch * (point.Y + pt.Y);
	bottom_right = &buffer[bottom_offset + point.X + x];
	int top_offset = pitch * (point.Y - pt.Y);
	top_left = &buffer[top_offset - x + point.X];
	top_right = &buffer[top_offset + point.X + x];
	bottom_left = &buffer[bottom_offset - x + point.X];

	goto Advance_Steep;
	while (true) {
		ypos = pt.Y + point.Y;
		if (cliprect.Is_Point_Within(Point2D(point.X + x, ypos))) {
			*bottom_right = color;
		}
		ypos = point.Y - pt.Y;
		if (cliprect.Is_Point_Within(Point2D(point.X - x, ypos))) {
			*top_left = color;
		}
		ypos = point.Y - pt.Y;
		if (cliprect.Is_Point_Within(Point2D(point.X + x, ypos))) {
			*top_right = color;
		}
		ypos = point.Y + pt.Y;
		if (cliprect.Is_Point_Within(Point2D(point.X - x, ypos))) {
			*bottom_left = color;
		}
	Advance_Steep:
		decision += yterm + radx_squared;
		if (decision >= 0) {
			xterm -= 2 * rady_squared;

			bottom_right--;
			decision -= xterm;
			x--;
			top_left++;
			top_right--;
			bottom_left++;
		}
		yterm += 2 * radx_squared;
		pt.Y++;
		bottom_right += pitch;
		top_left -= pitch;
		top_right -= pitch;

		bottom_left += pitch;
		if (yterm > xterm) {
			break;
		}
	}

	return Unlock();
}
