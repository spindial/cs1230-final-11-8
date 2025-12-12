#ifndef SETTINGS_H
#define SETTINGS_H

#include <string>

struct Settings {
    std::string sceneFilePath;

    int shapeParameter1 = 25;
    int shapeParameter2 = 25;
    float nearPlane = 0.10f;
    float farPlane = 100.0f;

    bool inverse = false;
    bool grade = false;
    std::string colorFilter;
    bool particles = false;
    bool orbit = false;

    bool rain;
    bool mist;
    bool snow;
    bool conf;
};


// The global Settings object, will be initialized by MainWindow
extern Settings settings;

#endif // SETTINGS_H
