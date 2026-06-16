#pragma once

#include "Image.h"

class ImageProcessor {
public:
	static Image convertToGrayscale(const Image& image);
	static Image sobelEdgeDetection(const Image& grayImage, int threshold);

	static Image convertToGrayscaleParallel(const Image& image);
	static Image sobelEdgeDetectionParallel(const Image& grayImage, int treshold);
};
