#include "lutloader.h"
#include <fstream>
#include <sstream>
#include <string>
#include <vector>
#include <iostream>

bool loadCubeLUT(const std::string& path, CubeLUT& lut)
{
    std::ifstream file(path);
    if (!file.is_open()) {
        std::cerr << "Cannot open LUT file: " << path << "\n";
        return false;
    }

    std::string line;
    int size = 0;

    std::vector<std::array<float,3>> entries;

    while (std::getline(file, line))
    {
        // Remove comments
        if (line.size() == 0 || line[0] == '#')
            continue;

        std::istringstream ss(line);
        std::string keyword;
        ss >> keyword;

        if (keyword == "TITLE") {
            continue; // ignore
        }
        else if (keyword == "LUT_3D_SIZE") {
            ss >> size;
            lut.size = size;
        }
        else if (keyword == "DOMAIN_MIN") {
            ss >> lut.domainMin[0] >> lut.domainMin[1] >> lut.domainMin[2];
        }
        else if (keyword == "DOMAIN_MAX") {
            ss >> lut.domainMax[0] >> lut.domainMax[1] >> lut.domainMax[2];
        }
        else {
            // It might be a data line: three floats R G B
            float r, g, b;

            // Try parsing numbers directly from the *whole line*
            std::istringstream rgbss(line);
            if (rgbss >> r >> g >> b) {
                entries.push_back({r, g, b});
            }
        }
    }

    // Validate
    if (size == 0) {
        std::cerr << "LUT_3D_SIZE missing or zero in file: " << path << "\n";
        return false;
    }

    int expected = size * size * size;
    if ((int)entries.size() != expected) {
        std::cerr << "LUT data count mismatch: expected "
                  << expected << " entries, got "
                  << entries.size() << "\n";
        return false;
    }

    // Copy to final float buffer (RGB float per entry)
    lut.data.resize(expected * 3);
    for (int i=0; i<expected; i++) {
        lut.data[i*3 + 0] = entries[i][0];
        lut.data[i*3 + 1] = entries[i][1];
        lut.data[i*3 + 2] = entries[i][2];
    }

    return true;
}

bool loadIdLUT(CubeLUT& lut) {
    lut.size = 32;
    lut.data.resize(lut.size * lut.size * lut.size * 3);

    for (int b = 0; b < lut.size; b++) {
        for (int g = 0; g < lut.size; g++) {
            for (int r = 0; r < lut.size; r++) {

                int index = ((b * lut.size + g) * lut.size + r) * 3;

                lut.data[index + 0] = r / float(lut.size - 1);
                lut.data[index + 1] = g / float(lut.size - 1);
                lut.data[index + 2] = b / float(lut.size - 1);
            }
        }
    }

    return true;
}
