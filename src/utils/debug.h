#pragma once
#include <GL/glew.h>
#include <iostream>

namespace Debug
{
    inline void glErrorCheck(const char* fileName, int lineNumber) {
        GLenum errorNumber = glGetError();
        while (errorNumber != GL_NO_ERROR) {
            std::cout << "Error " << errorNumber << " in file: " << fileName << " at line: " << lineNumber << std::endl;
            
            errorNumber = glGetError();
        }
    }
}

#define glErrorCheck() glErrorCheck(__FILE__, __LINE__);
