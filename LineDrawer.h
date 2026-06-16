#pragma once

#include "Image.h"
#include "Hough.h"
#include <vector>

class LineDrawer {
public:
	static Image drawLines(const Image& originalImage, const std::vector<Line>& lines);
};