// 89.3% raw (1476/1478 B), frame 0x38; natural goto form from _md: Row_Is_Visible written out as TibSun, gotos to the step of do/while loops, both halves' corner pointers as &buffer[(pitch * row) + point.X +- x]. Insert before Draw_Circle.
// Only gap: cliprect.Height must be referenced (IL order) before cliprect.Y; Row_Is_Visible(y, top, height) or a dead Height read restores 99.6 (= _md bytes); left: loop 1 plot 4 load order.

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
	short * top_left = &buffer[(pitch * top) - x + point.X];
	short * top_right = &buffer[(pitch * top) + point.X + x];
	short * bottom_left = &buffer[(pitch * bottom) - x + point.X];
	goto Advance_Flat;
	do {
		pixel = point + Point2D(x, pt.Y);
		if (pixel.X >= cliprect.X && pixel.X < cliprect.X + cliprect.Width && pixel.Y >= cliprect.Y && pixel.Y < cliprect.Y + cliprect.Height) {
			*bottom_right = color;
		}
		ypos = point.Y - pt.Y;
		if (point.X - x >= cliprect.X && point.X - x < cliprect.X + cliprect.Width && ypos >= cliprect.Y && ypos < cliprect.Y + cliprect.Height) {
			*top_left = color;
		}
		ypos = point.Y - pt.Y;
		if (point.X + x >= cliprect.X && point.X + x < cliprect.X + cliprect.Width && ypos >= cliprect.Y && ypos < cliprect.Y + cliprect.Height) {
			*top_right = color;
		}
		pixel = point + Point2D(-x, pt.Y);
		if (pixel.X >= cliprect.X && pixel.X < cliprect.X + cliprect.Width && pixel.Y >= cliprect.Y && pixel.Y < cliprect.Y + cliprect.Height) {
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
	} while (xterm < yterm);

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

	bottom_right = &buffer[(pitch * (point.Y + pt.Y)) + point.X + x];
	top_left = &buffer[(pitch * (point.Y - pt.Y)) - x + point.X];
	top_right = &buffer[(pitch * (point.Y - pt.Y)) + point.X + x];
	bottom_left = &buffer[(pitch * (point.Y + pt.Y)) - x + point.X];

	goto Advance_Steep;
	do {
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
	} while (yterm <= xterm);

	return Unlock();
}
