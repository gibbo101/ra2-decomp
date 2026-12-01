// best natural 99.6% raw / 99.8% normalised (1478/1478 B), no helpers, no overlay; each loop is entered at its step with a goto (the exe's loops are laid out that way), which the core-team authorship makes doubtful: 11 of 12 clip tests through Rect::Is_Point_Within (out of line at 0x0063DB20, as the exe calls it), plots 1 and 4 as Is_Point_Within(point + Point2D(+-x, pt.Y)); loop-1 plot 2 stays written through cliprect.TopLeft (plots 2 and 3 both inline = 72.9). Insert before Draw_Circle in src/xsurface.cpp.
// left: loop 1's plot 4 loads point.Y before pt.Y (2 bytes); it needs a second pt.Y read the compiler keeps in that block, and no natural form found gives one.
// FUNCTION: GAMEMD 0x007BB350
bool XSurface::Draw_Ellipse(Point2D point, int radx, int rady, Rect cliprect, int color)
{
	int pitch = Stride() >> 1;
	Point2D pt;

	/*
	 * Plot the bottom and top points of the ellipse if they are visible.
	 */
	int bottom = point.Y + rady;
	if (cliprect.Is_Point_Within(Point2D(point.X, bottom))) {
		pt.X = point.X;
		pt.Y = bottom;
		Put_Pixel(pt, color);
	}

	int top = point.Y - rady;
	if (cliprect.Is_Point_Within(Point2D(point.X, top))) {
		pt.X = point.X;
		pt.Y = top;
		Put_Pixel(pt, color);
	}

	/*
	 * Set up the decision variables for the flat (low slope) arcs of the
	 * ellipse that extend away from the vertical extreme points.
	 */
	int radx_squared = radx * radx;
	int rady_squared = rady * rady;
	int product = rady * radx_squared;
	pt.Y = rady;
	int xterm = 0;
	int yterm = 2 * product;
	int decision = radx_squared / 4 - product;

	short * buffer = (short *)Lock();

	int x = 0;
	short * bottom_right = &buffer[pitch * bottom + point.X + x];
	short * top_left = &buffer[pitch * top - x + point.X];
	short * top_right = &buffer[pitch * top + point.X + x];
	short * bottom_left = &buffer[pitch * bottom - x + point.X];

	/*
	 * Step to the next point before plotting it: the extreme points are
	 * already drawn, so the loop is entered at the step.
	 */
	Point2D pixel;
	goto flat_step;
	do {
		if (cliprect.Is_Point_Within(point + Point2D(x, pt.Y))) {
			*bottom_right = color;
		}
		pixel.X = point.X - x;
		pixel.Y = point.Y - pt.Y;
		if (pixel.X >= cliprect.TopLeft.X && pixel.X < cliprect.TopLeft.X + cliprect.Width && pixel.Y >= cliprect.TopLeft.Y && pixel.Y < cliprect.TopLeft.Y + cliprect.Height) {
			*top_left = color;
		}
		pixel.X = point.X + x;
		pixel.Y = point.Y - pt.Y;
		if (cliprect.Is_Point_Within(pixel)) {
			*top_right = color;
		}
		if (cliprect.Is_Point_Within(point + Point2D(-x, pt.Y))) {
			*bottom_left = color;
		}
	flat_step:
		decision += rady_squared + xterm;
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

	/*
	 * Plot the right and left points of the ellipse if they are visible.
	 */
	int xright = point.X + radx;
	if (cliprect.Is_Point_Within(Point2D(xright, point.Y))) {
		Put_Pixel(Point2D(xright, point.Y), color);
	}

	int xleft = point.X - radx;
	if (cliprect.Is_Point_Within(Point2D(xleft, point.Y))) {
		Put_Pixel(Point2D(xleft, point.Y), color);
	}

	/*
	 * Set up the decision variables for the steep (high slope) arcs of the
	 * ellipse that extend away from the horizontal extreme points.
	 */
	product = radx * rady_squared;
	pt.Y = 0;
	xterm = 2 * product;
	pt.X = radx;
	yterm = 0;
	int steep_decision = rady_squared / 4 - product;

	int bottom_offset = pitch * (point.Y + pt.Y);
	bottom_right = &buffer[bottom_offset + point.X + pt.X];
	int top_offset = pitch * (point.Y - pt.Y);
	top_left = &buffer[top_offset - pt.X + point.X];
	top_right = &buffer[top_offset + point.X + pt.X];
	bottom_left = &buffer[bottom_offset - pt.X + point.X];

	x = radx;
	goto steep_step;
	do {
		pixel.X = point.X + x;
		pixel.Y = pt.Y + point.Y;
		if (cliprect.Is_Point_Within(pixel)) {
			*bottom_right = color;
		}
		pixel.X = point.X - x;
		pixel.Y = point.Y - pt.Y;
		if (cliprect.Is_Point_Within(pixel)) {
			*top_left = color;
		}
		pixel.X = point.X + x;
		pixel.Y = point.Y - pt.Y;
		if (cliprect.Is_Point_Within(pixel)) {
			*top_right = color;
		}
		pixel.X = point.X - x;
		pixel.Y = point.Y + pt.Y;
		if (cliprect.Is_Point_Within(pixel)) {
			*bottom_left = color;
		}
	steep_step:
		steep_decision += radx_squared + yterm;
		if (steep_decision >= 0) {
			xterm -= 2 * rady_squared;
			steep_decision -= xterm;
			bottom_right--;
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

	return(Unlock());
}
