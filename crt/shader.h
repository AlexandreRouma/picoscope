#pragma once
#include "glad/glad.h"
#include <string>

namespace crt {
    class Shader {
    public:
        Shader();
        Shader(std::string vertexShaderSource, std::string fragmentShaderSource);
        Shader(std::string vertexShaderSource, std::string geometryShaderSource, std::string fragmentShaderSource);
        virtual ~Shader();

        GLuint getAttribLocation(std::string name);

        void use();

        /**
         * Check if the shader is currently in use.
         * @return True if the shader is in use, false otherwise.
        */
        bool inUse();

    protected:
        GLuint getUniformLocation(std::string name);

    public:
        GLuint program = 0;
        static GLuint programInUse;
    };
}