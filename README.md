# Parallel Hough Transform using Intel oneAPI TBB

## Overview

This project implements a parallel version of the Hough Transform for line detection in digital images using Intel oneAPI Threading Building Blocks (TBB).

The application processes color images through several stages:

1. Image loading
2. Grayscale conversion
3. Edge detection using the Sobel operator
4. Hough Transform computation
5. Line detection in the accumulator space
6. Drawing detected lines on the original image

The implementation combines TBB Flow Graph for pipeline execution and TBB parallel algorithms for data-parallel processing inside individual stages.

---

## Features

* Parallel grayscale conversion
* Parallel Sobel edge detection
* Parallel Hough Transform
* Parallel line detection
* Flow Graph based pipeline
* Threshold analysis
* Scalability analysis with different thread counts

---

## Technologies

* C++
* Intel oneAPI Threading Building Blocks (TBB)

---


## Parallelization

### Flow Graph

The processing stages are implemented as nodes of a TBB Flow Graph.

### Parallel Algorithms

The following TBB algorithms are used:

* `parallel_for`

  * Grayscale conversion
  * Sobel edge detection
  * Line detection

* `parallel_reduce`

  * Hough accumulator construction

---

## Performance Analysis

The project measures:

* Execution time of each processing phase
* Total serial execution time
* Total parallel execution time
* Speedup compared to the serial implementation
* Scalability for different thread counts

---

## Example Output

The application generates:

* Edge image (output of Sobel phase)
* Final image with detected lines
* Detailed performance report

---
