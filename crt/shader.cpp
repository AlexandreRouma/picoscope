#include "shader.h"
#include <stdexcept>

namespace crt {
    GLuint Shader::programInUse = 0;

    Shader::Shader() {}

    Shader::Shader(std::string vertexShaderSource, std::string fragmentShaderSource) :
        Shader(vertexShaderSource, "", fragmentShaderSource)
    {}

    Shader::Shader(std::string vertexShaderSource, std::string geometryShaderSource, std::string fragmentShaderSource) {
        // Create the shader
        program = glCreateProgram();
        
        // Compile the vertex shader
        GLuint vertexShader = glCreateShader(GL_VERTEX_SHADER);
        const char* src = vertexShaderSource.c_str();
        glShaderSource(vertexShader, 1, &src, NULL);
        glCompileShader(vertexShader);

        // Check vertex shader compilation
        GLint success;
        char cLogs[1024];
        glGetShaderiv(vertexShader, GL_COMPILE_STATUS, &success);
        if (!success) {
            glGetShaderInfoLog(vertexShader, 1024, NULL, cLogs);
            throw std::runtime_error(cLogs);
        }

        // If a geometry shader is provided, compile it
        GLuint geometryShader;
        if (!geometryShaderSource.empty()) {
            // Compile the geometry shader
            geometryShader = glCreateShader(GL_GEOMETRY_SHADER);
            src = geometryShaderSource.c_str();
            glShaderSource(geometryShader, 1, &src, NULL);
            glCompileShader(geometryShader);

            // Check geometry shader compilation
            glGetShaderiv(geometryShader, GL_COMPILE_STATUS, &success);
            if (!success) {
                glGetShaderInfoLog(geometryShader, 1024, NULL, cLogs);
                throw std::runtime_error(cLogs);
            }
        }

        // Compile the fragment shader
        GLuint fragmentShader = glCreateShader(GL_FRAGMENT_SHADER);
        src = fragmentShaderSource.c_str();
        glShaderSource(fragmentShader, 1, &src, NULL);
        glCompileShader(fragmentShader);

        // Check fragment shader compilation
        glGetShaderiv(fragmentShader, GL_COMPILE_STATUS, &success);
        if (!success) {
            glGetShaderInfoLog(fragmentShader, 1024, NULL, cLogs);
            throw std::runtime_error(cLogs);
        }

        // Link shader
        glAttachShader(program, vertexShader);
        if (!geometryShaderSource.empty()) {
            glAttachShader(program, geometryShader);
        }
        glAttachShader(program, fragmentShader);
        glLinkProgram(program);
        
        // Check shader linking
        glGetProgramiv(program, GL_LINK_STATUS, &success);
        if (!success) {
            glGetProgramInfoLog(program, 1024, NULL, cLogs);
            throw std::runtime_error(cLogs);
        }

        // Delete the individual shaders
        glDeleteShader(vertexShader);
        if (!geometryShaderSource.empty()) {
            glDeleteShader(geometryShader);
        }
        glDeleteShader(fragmentShader);
    }

    Shader::~Shader() {
        // TODO: Be careful to not delete all willy nilly (ban copies, etc)
    }

    GLuint Shader::getAttribLocation(std::string name) {
        // If the program doesn't exist, throw an error
        if (!program) {
            throw std::runtime_error("Attempted to use non-existant shader");
        }

        // Return the location
        return glGetAttribLocation(program, name.c_str());
    }

    GLuint Shader::getUniformLocation(std::string name) {
        // If the program doesn't exist, throw an error
        if (!program) {
            throw std::runtime_error("Attempted to use non-existant shader");
        }

        // Return the location
        return glGetUniformLocation(program, name.c_str());
    }

    void Shader::use() {
        // If the program is already in use, do nothing
        if (inUse()) { return; }

        // Use the program
        glUseProgram(program);
        programInUse = program;
    }

    bool Shader::inUse() {
        // If the program doesn't exist, throw an error
        if (!program) {
            throw std::runtime_error("Attempted to use non-existant shader");
        }
        
        // Return whether or not the program is in use
        return programInUse == program;
    }
}