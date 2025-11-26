#include "output.h"

namespace crt::shader {
    const char* OUTPUT_VERTEX_SHADER_SRC = R"(
        #version 330 core

        // Inputs
        in vec2 vert;

        // Outputs
        out vec2 texCoord;

        void main() {
            // Output the position as is
            gl_Position = vec4(vert, 0.5, 1.0);
            texCoord = vec2((vert.x + 1.0) * 0.5, (vert.y + 1.0) * 0.5);
        }
    )";

    const char* OUTPUT_FRAGMENT_SHADER_SRC = R"(
        #version 330 core

        // Parameters
        uniform sampler2D sampler;

        // Inputs
        in vec2 texCoord;

        // Outputs
        out vec4 colorOut;

        float linearToSRGB(float L) {
            if (L < 0.0031308f) {
                return clamp(L*12.92f, 0.0, 1.0);
            }
            else {
                return clamp(1.055f*pow(L, 0.4166666667f) - 0.055f, 0.0, 1.0);
            }
        }

        void main() {
            // Get the value from the texture
            vec4 colorIn = texture2D(sampler, texCoord);

            // Convert to sRGB and output
            colorOut = vec4(linearToSRGB(colorIn.r), linearToSRGB(colorIn.g), linearToSRGB(colorIn.b), 1.0);
        }
    )";

    Output::Output() :
        // Compile the shader
        Shader(OUTPUT_VERTEX_SHADER_SRC, OUTPUT_FRAGMENT_SHADER_SRC)
    {
        // Get the sampler uniform
        GLuint samplerLoc = getUniformLocation("sampler");

        // Set the uniform to use texture unit 0
        glUniform1i(samplerLoc, 0);
    }

    Output::~Output() {}
}