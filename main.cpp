#include <iostream>
#include <vector>
#include <string>
#include <fstream>
#include <tbb/global_control.h>

#include "Timer.h"
#include "ParallelPipeline.h"
#include "Image.h"

int main()
{
    std::cout << "Parallel Hough Transform Project\n" << std::endl;

    std::vector<std::string> images = {
        "shelve.ppm",
        "chess.ppm",
        "road.ppm"
    };

    std::ofstream resultsFile("results.txt");
    if (!resultsFile.is_open()) {
        std::cerr << "Failed to create results.txt" << std::endl;
        return 1;
    }

    resultsFile << "Parallel Hough Transform Project Results\n";
    resultsFile << "========================================\n\n";
    resultsFile.close();

    Timer graphTimer;
    graphTimer.start();

    ParallelPipeline::runParallel(images);

    graphTimer.stop();

    std::vector<int> threadCounts = { 1, 2, 4, 8 };

    std::ofstream scalabilityFile("results.txt", std::ios::app);

    scalabilityFile << "\n";
    scalabilityFile << "==================================================\n";
    scalabilityFile << "Scalability Analysis\n";
    scalabilityFile << "==================================================\n\n";

    double baselineTime = 0.0;

    for (int threads : threadCounts) {

        tbb::global_control control(
            tbb::global_control::max_allowed_parallelism,
            threads
        );

        std::vector<Image> loadedImages;

        for (const std::string& filename : images) {
            loadedImages.push_back(ImageIO::loadPPM(filename));
        }

        double executionTime = ParallelPipeline::runParallelForScalability(loadedImages);

        if (threads == 1) {
            baselineTime = executionTime;
        }

        double speedup = baselineTime / executionTime;

        scalabilityFile
            << "Threads: " << threads
            << ", Time: " << executionTime << " ms"
            << ", Speedup: " << speedup << "x"
            << "\n";

        std::cout
            << "Threads: " << threads
            << ", Time: " << executionTime << " ms"
            << ", Speedup: " << speedup << "x"
            << std::endl;
    }

    scalabilityFile.close();

    std::cout << "Total graph time: "
        << graphTimer.getElapsedMilliseconds()
        << " ms" << std::endl;

    std::cout << "Results written to results.txt" << std::endl;

    return 0;
}