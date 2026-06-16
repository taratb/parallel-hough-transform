#pragma once
#include "Image.h"
#include "Hough.h"
#include "ResultWriter.h"
#include <string>
#include <tbb/flow_graph.h>
#include <utility>

struct PipelineData {

	std::string filename;

	Image originalImage;
	Image grayImage;
	Image edgeImage;
	Image resultImage;

	std::shared_ptr<HoughSpace> houghSpace;

	std::vector<Line> serialLines;
	std::vector<Line> parallelLines;

	PhaseTimers serialTimes;
	PhaseTimers parallelTimes;

	double loadTime = 0.0;
	double speedup = 0.0;

	std::vector<std::pair<int, int>> thresholdAnalysis;

	PipelineData(const std::string& filename): filename(filename) {}
};

class ParallelPipeline {
public:
	static void runSerial(const std::shared_ptr<PipelineData>& data);

	static void runParallel(const std::vector<std::string>& inputFilenames);

	static void runThresholAnalysis(const std::shared_ptr<PipelineData>& data);

	static double runParallelForScalability(const std::vector<Image>& images);
};