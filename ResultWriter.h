#pragma once

#include "Hough.h"
#include "Timer.h"

#include <string>
#include <vector>
#include <utility>

struct PhaseTimers {
    Timer loadTimer;
    Timer grayTimer;
    Timer sobelTimer;
    Timer houghTimer;
    Timer lineDetectionTimer;
    Timer drawTimer;
};

class ResultWriter {
public:
    static void writeResults(
        const std::string& filename,
        const std::string& imageName,

        const std::vector<Line>& serialLines,
        const std::vector<Line>& parallelLines,

        const PhaseTimers& serialTimes,
        const PhaseTimers& parallelTimes,

        const std::vector<std::pair<int,int>>& thresholdAnalysis
    );
};