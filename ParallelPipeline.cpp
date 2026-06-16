#include "ParallelPipeline.h"

#include "Image.h"
#include "Processing.h"
#include "Hough.h"
#include "LineDrawer.h"
#include "Timer.h"

#include <iostream>
#include <memory>
#include <vector>

namespace
{
	constexpr int SOBEL_THRESHOLD = 100;

	constexpr int LINE_THRESHOLD = 200;

	constexpr int MAX_LINES = 10;

	constexpr int RHO_TOLERANCE = 50;
	constexpr int THETA_TOLERANCE = 10;
}

void ParallelPipeline::runSerial(const std::shared_ptr<PipelineData>& data)
{
	data->serialTimes.grayTimer.start();
	Image graySerial = ImageProcessor::convertToGrayscale(data->originalImage);
	data->serialTimes.grayTimer.stop();

	data->serialTimes.sobelTimer.start();
	Image edgesSerial = ImageProcessor::sobelEdgeDetection(graySerial, SOBEL_THRESHOLD);
	data->serialTimes.sobelTimer.stop();

	data->serialTimes.houghTimer.start();
	HoughSpace houghSerial = HoughSpace::houghTransform(edgesSerial);
	data->serialTimes.houghTimer.stop();

	data->serialTimes.lineDetectionTimer.start();
	data->serialLines = houghSerial.detectLines(LINE_THRESHOLD);
	houghSerial.suppressSimilarLines(data->serialLines, RHO_TOLERANCE, THETA_TOLERANCE);
	houghSerial.keepTopLines(data->serialLines, MAX_LINES);
	data->serialTimes.lineDetectionTimer.stop();

	data->serialTimes.drawTimer.start();
	Image resultSerial = LineDrawer::drawLines(data->originalImage, data->serialLines);
	data->serialTimes.drawTimer.stop();
}

void ParallelPipeline::runParallel(const std::vector<std::string>& inputFilenames) 
{

	tbb::flow::graph graph;

	using PipelineDataPtr = std::shared_ptr<PipelineData>;

	tbb::flow::function_node<std::string, PipelineDataPtr> loadNode(
		graph,
		tbb::flow::unlimited,
		[](const std::string& filename) ->PipelineDataPtr {
			
			PipelineDataPtr data = std::make_shared<PipelineData>(filename);
			
			data->parallelTimes.loadTimer.start();
			data->originalImage = ImageIO::loadPPM(filename);
			data->parallelTimes.loadTimer.stop();

			return data;
		}
	);

	tbb::flow::function_node<PipelineDataPtr, PipelineDataPtr> grayscaleNode(
		graph,
		tbb::flow::unlimited,
		[](const PipelineDataPtr& data) -> PipelineDataPtr {
			
			data->parallelTimes.grayTimer.start();
			data->grayImage = ImageProcessor::convertToGrayscaleParallel(data->originalImage);
			data->parallelTimes.grayTimer.stop();
			
			return data;
		}
	);

	tbb::flow::function_node<PipelineDataPtr, PipelineDataPtr> sobelNode(
		graph,
		tbb::flow::unlimited,
		[](const PipelineDataPtr& data) -> PipelineDataPtr {
			
			data->parallelTimes.sobelTimer.start();
			data->edgeImage = ImageProcessor::sobelEdgeDetectionParallel(data->grayImage, SOBEL_THRESHOLD);
			data->parallelTimes.sobelTimer.stop();
			
			return data;
		}
	);

	tbb::flow::function_node<PipelineDataPtr, PipelineDataPtr> houghNode(
		graph,
		1,
		[](const PipelineDataPtr& data) -> PipelineDataPtr {

			data->parallelTimes.houghTimer.start();
			data->houghSpace = std::make_shared<HoughSpace>(HoughSpace::houghTransformParallel(data->edgeImage));
			data->parallelTimes.houghTimer.stop();

			return data;
		}
	);

	tbb::flow::function_node<PipelineDataPtr, PipelineDataPtr> lineDetectionNode(
		graph,
		tbb::flow::unlimited,
		[](const PipelineDataPtr& data) -> PipelineDataPtr {

			data->parallelTimes.lineDetectionTimer.start();
			data->parallelLines = data->houghSpace->detectLinesParallel(LINE_THRESHOLD);
			data->houghSpace->suppressSimilarLines(data->parallelLines, RHO_TOLERANCE, THETA_TOLERANCE);
			data->houghSpace->keepTopLines(data->parallelLines, MAX_LINES);
			data->parallelTimes.lineDetectionTimer.stop();

			return data;
		}
	);

	tbb::flow::function_node<PipelineDataPtr, PipelineDataPtr> drawNode(
		graph,
		tbb::flow::unlimited,
		[](const PipelineDataPtr& data) -> PipelineDataPtr {
			
			data->parallelTimes.drawTimer.start();
			data->resultImage = LineDrawer::drawLines(data->originalImage, data->parallelLines);
			data->parallelTimes.drawTimer.stop();
			
			return data;
		}
	);

	tbb::flow::function_node<PipelineDataPtr, PipelineDataPtr> analysisNode(
		graph,
		tbb::flow::serial,
		[](const PipelineDataPtr& data) -> PipelineDataPtr {
			
			ParallelPipeline::runSerial(data);
			ParallelPipeline::runThresholAnalysis(data);
			
			return data;
		}
	);

	tbb::flow::function_node<PipelineDataPtr> saveResultNode(
		graph,
		tbb::flow::serial,
		[](const PipelineDataPtr& data) {
			
			std::cout << "Finished: " << data->filename << std::endl;

			ImageIO::savePPM("edges_" + data->filename, data->edgeImage);
			ImageIO::savePPM("result_" + data->filename, data->resultImage);

			ResultWriter::writeResults(
				"results.txt",
				data->filename,
				data->serialLines,
				data->parallelLines,
				data->serialTimes,
				data->parallelTimes,
				data->thresholdAnalysis
			);
			
		}
	);

	tbb::flow::make_edge(loadNode, grayscaleNode);
	tbb::flow::make_edge(grayscaleNode, sobelNode);
	tbb::flow::make_edge(sobelNode, houghNode);
	tbb::flow::make_edge(houghNode, lineDetectionNode);
	tbb::flow::make_edge(lineDetectionNode, drawNode);
	tbb::flow::make_edge(drawNode, analysisNode);
	tbb::flow::make_edge(analysisNode, saveResultNode);

	for (size_t i = 0; i < inputFilenames.size(); ++i) {
		loadNode.try_put(inputFilenames[i]);
	}

	graph.wait_for_all();

	std::cout << "Parallel flow graph completed." << std::endl;
	
}

void ParallelPipeline::runThresholAnalysis(const std::shared_ptr<PipelineData>& data) {

	std::vector<int> thresholds = {100, 200, 300, 400, 500};

	data->thresholdAnalysis.clear();

	for (int threshold : thresholds) {
		std::vector<Line> lines = data->houghSpace->detectLinesParallel(threshold);

		data->thresholdAnalysis.push_back(std::make_pair(threshold, static_cast<int>(lines.size())));
	}
}

double ParallelPipeline::runParallelForScalability(
	const std::vector<Image>& images
) {
	Timer timer;
	timer.start();

	tbb::flow::graph graph;

	using PipelineDataPtr = std::shared_ptr<PipelineData>;

	tbb::flow::function_node<PipelineDataPtr, PipelineDataPtr> grayscaleNode(
		graph,
		tbb::flow::unlimited,
		[](const PipelineDataPtr& data) -> PipelineDataPtr {

			data->grayImage =
				ImageProcessor::convertToGrayscaleParallel(data->originalImage);

			return data;
		}
	);

	tbb::flow::function_node<PipelineDataPtr, PipelineDataPtr> sobelNode(
		graph,
		tbb::flow::unlimited,
		[](const PipelineDataPtr& data) -> PipelineDataPtr {

			data->edgeImage =
				ImageProcessor::sobelEdgeDetectionParallel(
					data->grayImage,
					SOBEL_THRESHOLD
				);

			return data;
		}
	);

	tbb::flow::function_node<PipelineDataPtr, PipelineDataPtr> houghNode(
		graph,
		1,
		[](const PipelineDataPtr& data) -> PipelineDataPtr {

			data->houghSpace =
				std::make_shared<HoughSpace>(
					HoughSpace::houghTransformParallel(data->edgeImage)
				);

			return data;
		}
	);

	tbb::flow::function_node<PipelineDataPtr, PipelineDataPtr> lineDetectionNode(
		graph,
		tbb::flow::unlimited,
		[](const PipelineDataPtr& data) -> PipelineDataPtr {

			data->parallelLines =
				data->houghSpace->detectLinesParallel(LINE_THRESHOLD);

			data->houghSpace->suppressSimilarLines(
				data->parallelLines,
				RHO_TOLERANCE,
				THETA_TOLERANCE
			);

			data->houghSpace->keepTopLines(
				data->parallelLines,
				MAX_LINES
			);

			return data;
		}
	);

	tbb::flow::function_node<PipelineDataPtr> finalNode(
		graph,
		tbb::flow::serial,
		[](const PipelineDataPtr&) {
		}
	);

	tbb::flow::make_edge(grayscaleNode, sobelNode);
	tbb::flow::make_edge(sobelNode, houghNode);
	tbb::flow::make_edge(houghNode, lineDetectionNode);
	tbb::flow::make_edge(lineDetectionNode, finalNode);

	for (size_t i = 0; i <images.size(); ++i) {
		PipelineDataPtr data =
			std::make_shared<PipelineData>(
				"scalability_image_" + std::to_string(i)
			);

		data->originalImage = images[i];

		grayscaleNode.try_put(data);
	}

	graph.wait_for_all();

	timer.stop();

	return timer.getElapsedMilliseconds();
}