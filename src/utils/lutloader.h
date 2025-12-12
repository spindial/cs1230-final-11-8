#pragma once
#include <string>
#include <vector>

struct CubeLUT {
    int size = 0;
    std::vector<float> data;
    float domainMin[3] = {0,0,0};
    float domainMax[3] = {1,1,1};
};

bool loadCubeLUT(const std::string& path, CubeLUT& lut);
bool loadIdLUT(CubeLUT& lut);
