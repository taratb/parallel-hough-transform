#pragma once

#include <vector>
#include <string>

struct Pixel {
	unsigned char r;
	unsigned char g;
	unsigned char b;
};

struct Image {
	int width;
	int height;
	std::vector<Pixel> data;
};

class ImageIO {
public:
	static Image loadPPM(const std::string& filename);
	static void savePPM(const std::string& filename, const Image& image);
};