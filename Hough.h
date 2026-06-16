#pragma once

#include "Image.h"
#include <vector>
#include <tbb/blocked_range.h>
#include <tbb/parallel_reduce.h>

struct Line {
	int rho;
	int theta;
	int votes;
	Line(int r, int t, int v);
};

class HoughAccumulatorReducer {
private:
	const Image& edgeImage;

	int width;
	int height;

	int rhoMax;
	int rhoCount;
	int thetaCount;

public:
	std::vector<int> accumulator;

	HoughAccumulatorReducer(const Image& image, int rhoMax, int rhoCount, int thetaCount);
	HoughAccumulatorReducer(HoughAccumulatorReducer& other, tbb::split);

	void operator()(const tbb::blocked_range<int>& range);
	void join(const HoughAccumulatorReducer& other);
};

class HoughSpace {
private:
	int rhoMax;
	int rhoCount;
	int thetaCount;
	std::vector<int> accumulator;

public:
	HoughSpace(int rhoMax, int rhoCount, int thetaCount, const std::vector<int>& accumulator);
	
	static HoughSpace houghTransform(const Image& edgeImage);
	std::vector<Line> detectLines(int threshold) const;
	std::vector<Line> detectLinesParallel(int threshold) const;
	void suppressSimilarLines(std::vector<Line>& lines, int rhoTolerance, int thetaTolerance) const;
	void keepTopLines(std::vector<Line>& lines, int maxLines) const;

	static HoughSpace houghTransformParallel(const Image& edgeImage);

	int getRhoMax() const;
	int getRhoCount() const;
	int getThetaCount() const;
	int getAccumulatorValue(int rhoIndex, int theta) const;
};