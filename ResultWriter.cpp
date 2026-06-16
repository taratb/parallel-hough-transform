#include "ResultWriter.h"

#include <fstream>
#include <iostream>

void ResultWriter::writeResults(

    const std::string& filename,
    const std::string& imageName,

    const std::vector<Line>& serialLines,
    const std::vector<Line>& parallelLines,

    const PhaseTimers& serialTimes,
    const PhaseTimers& parallelTimes,


    const std::vector<std::pair<int, int>>& thresholdAnalysis
) {
    std::ofstream file(filename, std::ios::app);

    if (!file.is_open()) {
        std::cerr << "Failed to create results file." << std::endl;
        return;
    }

    double serialTotal =
        serialTimes.grayTimer.getElapsedMilliseconds() +
        serialTimes.sobelTimer.getElapsedMilliseconds() +
        serialTimes.houghTimer.getElapsedMilliseconds() +
        serialTimes.lineDetectionTimer.getElapsedMilliseconds() +
        serialTimes.drawTimer.getElapsedMilliseconds();

    double parallelTotal =
        parallelTimes.grayTimer.getElapsedMilliseconds() +
        parallelTimes.sobelTimer.getElapsedMilliseconds() +
        parallelTimes.houghTimer.getElapsedMilliseconds() +
        parallelTimes.lineDetectionTimer.getElapsedMilliseconds() +
        parallelTimes.drawTimer.getElapsedMilliseconds();

    double speedup = 0.0;

    if (parallelTotal > 0) {
        speedup = serialTotal / parallelTotal;
    }

    file << "==================================================\n";
    file << "Image: " << imageName << "\n";
    file << "==================================================\n\n";

    file << "Detected lines serial: " << serialLines.size() << "\n";
    file << "Detected lines parallel: " << parallelLines.size() << "\n\n";

    file << "Image load time: "
        << parallelTimes.loadTimer.getElapsedMilliseconds()
        << " ms\n\n";

    file << "--- Serial times ---\n";
    file << "Grayscale: " << serialTimes.grayTimer.getElapsedMilliseconds() << " ms\n";
    file << "Edge detection / Sobel: " << serialTimes.sobelTimer.getElapsedMilliseconds() << " ms\n";
    file << "Hough transform: " << serialTimes.houghTimer.getElapsedMilliseconds() << " ms\n";
    file << "Line detection: " << serialTimes.lineDetectionTimer.getElapsedMilliseconds() << " ms\n";
    file << "Drawing result image: " << serialTimes.drawTimer.getElapsedMilliseconds() << " ms\n";
    file << "Serial total: " << serialTotal << " ms\n\n";

    file << "--- Parallel times ---\n";
    file << "Grayscale: " << parallelTimes.grayTimer.getElapsedMilliseconds() << " ms\n";
    file << "Edge detection / Sobel: " << parallelTimes.sobelTimer.getElapsedMilliseconds() << " ms\n";
    file << "Hough transform: " << parallelTimes.houghTimer.getElapsedMilliseconds() << " ms\n";
    file << "Line detection: " << parallelTimes.lineDetectionTimer.getElapsedMilliseconds() << " ms\n";
    file << "Drawing result image: " << parallelTimes.drawTimer.getElapsedMilliseconds() << " ms\n";
    file << "Parallel total: " << parallelTotal << " ms\n\n";

    file << "Speedup: " << speedup << "x\n\n";


    file << "--- Threshold analysis ---\n";
    file << "Threshold -> Detected lines\n";

    for (const std::pair<int, int>& item : thresholdAnalysis) {
        file << item.first << " -> " << item.second << "\n";
    }
    file << "\n";


    file << "--- Parallel detected lines ---\n";

    for (const Line& line : parallelLines) {
        file << "rho = " << line.rho
            << ", theta = " << line.theta
            << ", votes = " << line.votes
            << "\n";
    }

    file << "\n\n";
}