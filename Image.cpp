#include "Image.h"

#include <fstream>
#include <iostream>

Image ImageIO::loadPPM(const std::string& filename) {
	
    std::ifstream file(filename);

    if (!file.is_open()) {
        std::cerr << "Failed to open file." << std::endl;
        return Image{};
    }

    std::string format;
    file >> format;

    if (format != "P3") {
        std::cerr << "Unsupported format!" << std::endl;
        return Image{};
    }

    Image image;

    file >> image.width >> image.height;

    int maxValue;
    file >> maxValue;

    const int size = image.width * image.height;
    image.data.resize(size);

    for (int i = 0; i < size; ++i) {

        int r, g, b;

        file >> r >> g >> b;

        image.data[i].r = static_cast<unsigned char>(r);
        image.data[i].g = static_cast<unsigned char>(g);
        image.data[i].b = static_cast<unsigned char>(b);
    }

    return image;
}

void ImageIO::savePPM(const std::string& filename, const Image& image) {
	
	std::ofstream file(filename);
	
	if (!file.is_open()) {
		std::cerr << "Failed to create file." << std::endl;
		return;
	}

	file << "P3\n";
	file << image.width << " " << image.height << "\n";
	file << "255\n";

	const int size = image.width * image.height;

	for (int i = 0; i < size; ++i) {
		file << static_cast<int>(image.data[i].r) << " "
			<< static_cast<int>(image.data[i].g) << " "
			<< static_cast<int>(image.data[i].b) << "\n";
	}

	file.close();
}