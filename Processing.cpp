#include "Processing.h"
#include <cmath>
#include <tbb/parallel_for.h>
#include <tbb/blocked_range.h>

namespace
{
	constexpr double RED_WEIGHT = 0.299;
	constexpr double GREEN_WEIGHT = 0.587;
	constexpr double BLUE_WEIGHT = 0.114;

	constexpr unsigned char EDGE_PIXEL = 255;
	constexpr unsigned char NON_EDGE_PIXEL = 0;
}

Image ImageProcessor::convertToGrayscale(const Image& image) {

	Image grayImage;

	const int size = image.width * image.height;

	grayImage.width = image.width;
	grayImage.height = image.height;
	grayImage.data.resize(size);

	for (int i = 0; i < size;++i) {
		unsigned char gray = static_cast<unsigned char>(
			RED_WEIGHT * image.data[i].r +
			GREEN_WEIGHT * image.data[i].g +
			BLUE_WEIGHT * image.data[i].b
			);

		grayImage.data[i].r = gray;
		grayImage.data[i].g = gray;
		grayImage.data[i].b = gray;
	}

	return grayImage;
}

Image ImageProcessor::sobelEdgeDetection(const Image& grayImage, int treshold) {
	
	Image edgeImage;
	edgeImage.width = grayImage.width;
	edgeImage.height = grayImage.height;
	edgeImage.data.resize(grayImage.width * grayImage.height);

	const int width = grayImage.width;
	const int height = grayImage.height;

	for (int y = 1; y < height - 1; ++y) {
		for (int x = 1; x < width - 1; ++x) {

			int topLeft = grayImage.data[(y - 1) * width + (x - 1)].r;
			int top = grayImage.data[(y - 1) * width + x].r;
			int topRight = grayImage.data[(y - 1) * width + (x + 1)].r;


			int left = grayImage.data[y * width + (x - 1)].r;
			int right = grayImage.data[y * width + (x + 1)].r;

			int bottomLeft = grayImage.data[(y + 1) * width + (x - 1)].r;
			int bottom = grayImage.data[(y + 1) * width + x].r;
			int bottomRight = grayImage.data[(y + 1) * width + (x + 1)].r;

			int gx = -topLeft + topRight - 2 * left + 2 * right - bottomLeft + bottomRight;

			int gy = -topLeft - 2 * top - topRight + bottomLeft + 2 * bottom + bottomRight;

			int magnitude = static_cast<int>(std::sqrt(gx * gx + gy * gy));

			unsigned char value = magnitude > treshold ? EDGE_PIXEL : NON_EDGE_PIXEL;

			edgeImage.data[y * width + x].r = value;
			edgeImage.data[y * width + x].g = value;
			edgeImage.data[y * width + x].b = value;
		}
	}

	return edgeImage; 
}

Image ImageProcessor::convertToGrayscaleParallel(const Image& image) {
	
	Image grayImage;

	const int size = image.width * image.height;

	grayImage.width = image.width;
	grayImage.height = image.height;
	grayImage.data.resize(size);

	tbb::parallel_for(
		tbb::blocked_range<int>(0, size),
		[&](const tbb::blocked_range<int>& range) {

			for (int i = range.begin(); i < range.end(); ++i) {

				unsigned char gray = static_cast<unsigned char>(
					RED_WEIGHT * image.data[i].r +
					GREEN_WEIGHT * image.data[i].g +
					BLUE_WEIGHT * image.data[i].b
					);

				grayImage.data[i].r = gray;
				grayImage.data[i].g = gray;
				grayImage.data[i].b = gray;
			}
		});

	return grayImage;
}

Image ImageProcessor::sobelEdgeDetectionParallel(const Image& grayImage, int threshold) {
	Image edgeImage;
	edgeImage.width = grayImage.width;
	edgeImage.height = grayImage.height;
	edgeImage.data.resize(grayImage.width * grayImage.height);

	const int width = grayImage.width;
	const int height = grayImage.height;

	tbb::parallel_for(
		tbb::blocked_range<int>(1, height - 1),
		[&](const tbb::blocked_range<int>& range) {
			for (int y = range.begin(); y < range.end(); ++y) {
				for (int x = 1; x < width - 1; ++x) {

					int topLeft = grayImage.data[(y - 1) * width + (x - 1)].r;
					int top = grayImage.data[(y - 1) * width + x].r;
					int topRight = grayImage.data[(y - 1) * width + (x + 1)].r;


					int left = grayImage.data[y * width + (x - 1)].r;
					int right = grayImage.data[y * width + (x + 1)].r;

					int bottomLeft = grayImage.data[(y + 1) * width + (x - 1)].r;
					int bottom = grayImage.data[(y + 1) * width + x].r;
					int bottomRight = grayImage.data[(y + 1) * width + (x + 1)].r;

					int gx = -topLeft + topRight - 2 * left + 2 * right - bottomLeft + bottomRight;

					int gy = -topLeft - 2 * top - topRight + bottomLeft + 2 * bottom + bottomRight;

					int magnitude = static_cast<int>(std::sqrt(gx * gx + gy * gy));

					unsigned char value = magnitude > threshold ? EDGE_PIXEL : NON_EDGE_PIXEL;

					edgeImage.data[y * width + x].r = value;
					edgeImage.data[y * width + x].g = value;
					edgeImage.data[y * width + x].b = value;
				}
			}
		});

	return edgeImage;
}