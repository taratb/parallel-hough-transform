#include "LineDrawer.h"
#include <cmath>

namespace
{
    constexpr double PI = 3.14159265358979323846;
    constexpr double DEG_TO_RAD = PI / 180.0;

    constexpr int LINE_R = 255;
    constexpr int LINE_G = 0;
    constexpr int LINE_B = 0;
}

Image LineDrawer::drawLines(const Image& originalImage, const std::vector<Line>& lines) {
	
	Image result = originalImage;
	const int width = result.width;
	const int height = result.height;

    for (const Line& line : lines) {
        double thetaRad = line.theta * DEG_TO_RAD;

        double cosTheta = std::cos(thetaRad);
        double sinTheta = std::sin(thetaRad);

        if (std::abs(sinTheta) > std::abs(cosTheta)) {
            for (int x = 0; x < width; ++x) {
                int y = static_cast<int>((line.rho - x * cosTheta) / sinTheta);

                if (y >= 0 && y < height) {
                    int index = y * width + x;
                    result.data[index].r = LINE_R;
                    result.data[index].g = LINE_G;
                    result.data[index].b = LINE_B;
                }
            }
        }
        else {
            for (int y = 0; y < height; ++y) {
                int x = static_cast<int>((line.rho - y * sinTheta) / cosTheta);

                if (x >= 0 && x < width) {
                    int index = y * width + x;
                    result.data[index].r = LINE_R;
                    result.data[index].g = LINE_G;
                    result.data[index].b = LINE_B;
                }
            }
        }
    }

    return result;
}