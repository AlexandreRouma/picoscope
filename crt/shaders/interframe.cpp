#include "interframe.h"

namespace crt::shader {
    const char* INTERFRAME_VERTEX_SHADER_SRC = R"(
        #version 330 core

        // Inputs
        in vec2 vert;

        void main() {
            // Output the position as is
            gl_Position = vec4(vert, 0.5, 1.0);
        }
    )";

    const char* INTERFRAME_FRAGMENT_SHADER_SRC = R"(
        #version 330 core

        // Parameter
        uniform float alpha;

        // Output
        layout(location = 0) out vec4 color;

        void main() {
            color = vec4(0.0f, 0.0f, 0.0f, alpha);
        }
    )";

    Interframe::Interframe() {}

    Interframe::Interframe(double tau, double samplerate) :
        // Compile the shader
        Shader(INTERFRAME_VERTEX_SHADER_SRC, INTERFRAME_FRAGMENT_SHADER_SRC)
    {
        // Get the uniform locations
        alphaLoc = getUniformLocation("alpha");

        // Set parameters
        setTimeConstant(tau, samplerate);
    }

    Interframe::~Interframe() {}

    void Interframe::setTimeConstant(double tau, double samplerate) {
        // Compute the exponential parameter
        alpha = -1.0 / (tau * samplerate);
    }

    void Interframe::use(int vertexCount) {
        // Use the shader
        Shader::use();

        // Update the vertex count
        glUniform1f(alphaLoc, 1.0 - exp(alpha*(double)vertexCount));
    }
}