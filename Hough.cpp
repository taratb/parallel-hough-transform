#include "Hough.h"
#include <cmath>
#include <algorithm>
#include <tbb/concurrent_vector.h>
#include <tbb/parallel_for.h>
#include <tbb/blocked_range.h>

namespace 
{
	constexpr double PI = 3.14159265358979323846;
	constexpr double DEG_TO_RAD = PI / 180.0;

	constexpr int THETA_COUNT = 180;

	constexpr int RHO_WINDOW = 2;
	constexpr int THETA_WINDOW = 2;

	constexpr int LINE_R = 255;
	constexpr int LINE_G = 0;
	constexpr int LINE_B = 0;
}

Line::Line(int r, int t, int v): rho(r), theta(t), votes(v) {}

HoughSpace::HoughSpace(int rhoMax, int rhoCount, int thetaCount, const std::vector<int>& accumulator)
	: rhoMax(rhoMax),
	  rhoCount(rhoCount),
	  thetaCount(thetaCount),
	  accumulator(accumulator){}

HoughSpace HoughSpace::houghTransform(const Image& edgeImage) {
	
	const int width = edgeImage.width;
	const int height = edgeImage.height;

	const int thetaCount = THETA_COUNT;

	const int rhoMax = static_cast<int>(std::sqrt(width * width + height * height));
	
	const int rhoCount = 2 * rhoMax + 1;

	std::vector<int> accumulator(rhoCount * thetaCount, 0);

	for (int y = 0; y < height; ++y) {
		for (int x = 0; x < width;++x) {

			const Pixel& pixel = edgeImage.data[y * width + x];

			if (pixel.r == LINE_R) {

				for (int theta = 0; theta < thetaCount; ++theta) {

					double radians = theta * DEG_TO_RAD;

					int rho = static_cast<int>(x * std::cos(radians) + y * std::sin(radians));

					int rhoIndex = rho + rhoMax;

					++accumulator[rhoIndex * thetaCount + theta];
				}
			}
		}
	}
	return HoughSpace(rhoMax, rhoCount, thetaCount, accumulator);
}

std::vector<Line> HoughSpace::detectLines(int threshold) const {

	std::vector<Line> lines;

	for (int rhoIndex = RHO_WINDOW; rhoIndex < rhoCount - RHO_WINDOW; ++rhoIndex) {
		for (int theta = THETA_WINDOW; theta < thetaCount - THETA_WINDOW; ++theta) {

			int votes = accumulator[rhoIndex * thetaCount + theta];

			if (votes < threshold) {
				continue;
			}

			bool isLocalMaximum = true;

			for (int dr = -RHO_WINDOW; dr <= RHO_WINDOW && isLocalMaximum; ++dr) {
				for (int dt = -THETA_WINDOW; dt <= THETA_WINDOW; ++dt) {

					if (dr == 0 && dt == 0) {
						continue;
					}

					int neighbourVotes =
						accumulator[(rhoIndex + dr) * thetaCount + (theta + dt)];

					if (neighbourVotes >= votes) {
						isLocalMaximum = false;
						break;
					}
				}
			}

			if (isLocalMaximum) {
				lines.push_back(Line(rhoIndex - rhoMax, theta, votes));
			}
		}
	}

	return lines;
}

std::vector<Line> HoughSpace::detectLinesParallel(int threshold) const {

	tbb::concurrent_vector<Line> concurrentLines;

	tbb::parallel_for(
		tbb::blocked_range<int>(RHO_WINDOW, rhoCount - RHO_WINDOW),
		[&](const tbb::blocked_range<int>& range) {

			for (int rhoIndex = range.begin(); rhoIndex < range.end(); ++rhoIndex) {
				for (int theta = THETA_WINDOW; theta < thetaCount - THETA_WINDOW; ++theta) {

					int votes = getAccumulatorValue(rhoIndex, theta);

					if (votes < threshold) {
						continue;
					}

					bool isLocalMaximum = true;

					for (int dr = -RHO_WINDOW; dr <= RHO_WINDOW && isLocalMaximum; ++dr) {
						for (int dt = -THETA_WINDOW; dt <= THETA_WINDOW; ++dt) {

							if (dr == 0 && dt == 0) {
								continue;
							}

							if (getAccumulatorValue(rhoIndex + dr, theta + dt) >= votes) {
								isLocalMaximum = false;
								break;
							}
						}
					}

					if (isLocalMaximum) {
						int rho = rhoIndex - rhoMax;
						concurrentLines.push_back(Line(rho, theta, votes));
					}
				}
			}
		}
	);

	return std::vector<Line>(concurrentLines.begin(), concurrentLines.end());
}

void HoughSpace::suppressSimilarLines(std::vector<Line>& lines,int rhoTolerance,int thetaTolerance) const 
{
	std::sort(lines.begin(),lines.end(),
		[](const Line& a, const Line& b) {
			return a.votes > b.votes;
		}
	);

	std::vector<Line> filteredLines;

	for (const Line& candidate : lines) {

		bool isSimilar = false;

		for (const Line& accepted : filteredLines) {

			if (
				std::abs(candidate.rho - accepted.rho) <= rhoTolerance &&
				std::abs(candidate.theta - accepted.theta) <= thetaTolerance
				) {
				isSimilar = true;
				break;
			}
		}

		if (!isSimilar) {
			filteredLines.push_back(candidate);
		}
	}

	lines = filteredLines;
}

void HoughSpace::keepTopLines(std::vector<Line>& lines, int maxLines) const{

	if (lines.size() > maxLines) {
		lines.erase(lines.begin() + maxLines, lines.end());
	}

}

HoughAccumulatorReducer::HoughAccumulatorReducer(const Image& image, int rhoMax, int rhoCount, int thetaCount)
	:   edgeImage(image),
		width(edgeImage.width),
		height(edgeImage.height),
		rhoMax(rhoMax),
		rhoCount(rhoCount),
		thetaCount(thetaCount),
		accumulator(rhoCount * thetaCount, 0){}

HoughAccumulatorReducer::HoughAccumulatorReducer(HoughAccumulatorReducer& other, tbb::split)
	:   edgeImage(other.edgeImage),
		width(other.width),
		height(other.height),
		rhoMax(other.rhoMax),
		rhoCount(other.rhoCount),
		thetaCount(other.thetaCount),
		accumulator(other.rhoCount* other.thetaCount, 0) {}

void HoughAccumulatorReducer::operator()(const tbb::blocked_range<int>& range) {
	for (int y = range.begin(); y < range.end(); ++y) {
		for (int x = 0; x < width;++x) {

			const Pixel& pixel = edgeImage.data[y * width + x];

			if (pixel.r == LINE_R) {

				for (int theta = 0; theta < thetaCount; ++theta) {

					double radians = theta * DEG_TO_RAD;

					int rho = static_cast<int>(x * std::cos(radians) + y * std::sin(radians));

					int rhoIndex = rho + rhoMax;

					++accumulator[rhoIndex * thetaCount + theta];
				}
			}
		}
	}
}

void HoughAccumulatorReducer::join(const HoughAccumulatorReducer& other) {
	const int size = rhoCount * thetaCount;

	for (int i = 0; i < size;++i) {
		accumulator[i] += other.accumulator[i];
	}
}
HoughSpace HoughSpace::houghTransformParallel(const Image& edgeImage) {
	const int width = edgeImage.width;
	const int height = edgeImage.height;

	const int rhoMax = static_cast<int>(std::sqrt(width * width + height * height));

	const int rhoCount = 2 * rhoMax + 1;

	HoughAccumulatorReducer reducer(edgeImage, rhoMax, rhoCount, THETA_COUNT);

	tbb::parallel_reduce(tbb::blocked_range<int>(0, height), reducer);

	return HoughSpace(
		rhoMax,
		rhoCount,
		THETA_COUNT,
		reducer.accumulator
	);
}

int HoughSpace::getRhoMax() const {
	return rhoMax;
}

int HoughSpace::getRhoCount() const {
	return rhoCount;
}

int HoughSpace::getThetaCount() const {
	return thetaCount;
}

int HoughSpace::getAccumulatorValue(
	int rhoIndex,
	int theta
) const {
	return accumulator[rhoIndex * thetaCount + theta];
}