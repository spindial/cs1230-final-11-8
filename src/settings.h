#ifndef SETTINGS_H
#define SETTINGS_H

#include <string>

struct Settings {
    // std::string sceneFilePath;
    int shapeParameter1 = 1;
    int shapeParameter2 = 1;

    bool inverse = false;
    bool grade = false;
    std::string colorFilter;
    bool particles = false;
    // bool orbit = false;
};


// The global Settings object, will be initialized by MainWindow
extern Settings settings;

#endif // SETTINGS_H
