#include "beam.h"
#include "flog/flog.h"

namespace crt::shader {
    const char* BEAM_VERTEX_SHADER_SRC = R"(
        #version 330 core

        // Parameters
        uniform float alpha;
        uniform int vertexCountM1;

        // Inputs
        in vec2 sample;

        // Output
        out float vertexDecay;

        void main() {
            // Output the position as is
            gl_Position = vec4(sample, 0.5f, 1.0f);

            // Compute the exponential decay
            vertexDecay = exp(alpha*(float(vertexCountM1 - gl_VertexID)));
        }
    )";

    const char* BEAM_GEOMETRY_SHADER_SRC = R"(
        #version 330 core
        #define POS_LIM 40.0f

        // Parameters
        uniform vec2 signalScale;
        uniform vec2 signalOffset;
        uniform vec2 beamScale;

        // Inputs
        layout (lines) in;
        in float vertexDecay[];

        // Outputs
        layout (triangle_strip, max_vertices = 6) out;
        out float fragmentEnergy;
        out float fragmentPos;

        void main() {
            // Get and transform both ends of the line
            vec2 ra = gl_in[0].gl_Position.xy;
            vec2 rb = gl_in[1].gl_Position.xy;
            vec2 a = ra * signalScale + signalOffset;
            vec2 b = rb * signalScale + signalOffset;

            // Compute the normal vector
            vec2 d = rb - ra;
            vec2 n = normalize(vec2(-d.y, d.x)) * beamScale;

            // Compute the energy of the line
            float lineEnergy;
            if (a == b) {
                lineEnergy = 0.0f;
            }
            else {
                lineEnergy = 1.0 / length(rb - ra);
            }

            // Compute the energy of each vertex
            float vertexEnergyA = lineEnergy * vertexDecay[0];
            float vertexEnergyB = lineEnergy * vertexDecay[1];

            // Compute the output vertices
            vec4 v1 = vec4(a + n, 0.5f, 1.0f);
            vec4 v2 = vec4(a - n, 0.5f, 1.0f);
            vec4 v3 = vec4(b + n, 0.5f, 1.0f);
            vec4 v4 = vec4(b - n, 0.5f, 1.0f);

            // Compute the output vertices
            gl_Position = v1;
            fragmentEnergy = vertexEnergyA;
            fragmentPos = -POS_LIM;
            EmitVertex();
            gl_Position = v2;
            fragmentEnergy = vertexEnergyA;
            fragmentPos = POS_LIM;
            EmitVertex();
            gl_Position = v3;
            fragmentEnergy = vertexEnergyB;
            fragmentPos = -POS_LIM;
            EmitVertex();
            gl_Position = v2;
            fragmentEnergy = vertexEnergyA;
            fragmentPos = POS_LIM;
            EmitVertex();
            gl_Position = v3;
            fragmentEnergy = vertexEnergyB;
            fragmentPos = -POS_LIM;
            EmitVertex();
            gl_Position = v4;
            fragmentEnergy = vertexEnergyB;
            fragmentPos = POS_LIM;
            EmitVertex();
        }
    )";

    const char* BEAM_FRAGMENT_SHADER_SRC = R"(
        #version 330 core

        // Parameters
        uniform vec3 beamColor;

        // Inputs
        in float fragmentEnergy;
        in float fragmentPos;

        // Outputs
        layout(location = 0) out vec4 color;

        void main() {
            // Compute the gaussian profile of the beam
            float gaussian = exp(-fragmentPos*fragmentPos);

            // Output the color proportional to the energy and gaussian profile
            color = vec4(beamColor * fragmentEnergy * gaussian, 1.0f);
        }
    )";

    Beam::Beam() {}

    Beam::Beam(double tau, double samplerate, float beamWidth, float brightness) :
        // Compile the shader
        Shader(BEAM_VERTEX_SHADER_SRC, BEAM_GEOMETRY_SHADER_SRC, BEAM_FRAGMENT_SHADER_SRC)
    {
        // Get the uniform locations
        signalScaleLoc = getUniformLocation("signalScale");
        signalOffsetLoc = getUniformLocation("signalOffset");
        alphaLoc = getUniformLocation("alpha");
        vertexCountM1Loc = getUniformLocation("vertexCountM1");
        beamScaleLoc = getUniformLocation("beamScale");
        beamColorLoc = getUniformLocation("beamColor");

        // Set the parameters
        setTimeConstant(tau, samplerate);
        setBeamWidth(beamWidth);
        setBrightness(brightness);
    }

    Beam::~Beam() {}

    void Beam::setTimeConstant(double tau, double samplerate) {
        // Compute the exponential factor
        alpha = -1.0 / (tau * samplerate);

        // If the shader is in use, push the parameters
        if (inUse()) { pushParameters(); }
    }

    void Beam::setBeamWidth(float beamWidth) {
        // Compute the exponential factor
        this->beamWidth = beamWidth;

        // If the shader is in use, push the parameters
        if (inUse()) { pushParameters(); }
    }

    void Beam::setBrightness(float brightness) {
        // Compute the exponential factor
        this->brightness = brightness;
        // TODO: Apply correction factor to brightness depending on samplerate

        // If the shader is in use, push the parameters
        if (inUse()) { pushParameters(); }
    }

    void Beam::use(int vertexCount) {
        // Use the shader
        Shader::use();

        // Update the vertex count
        glUniform1i(vertexCountM1Loc, vertexCount - 1);

        // Update the other parameters
        pushParameters();
    }

    void Beam::pushParameters() {
        // Send the parameters to the GPU
        glUniform1f(alphaLoc, alpha);
        // TODO: Give function for color
        glUniform3f(beamColorLoc, brightness * 0.01865534, brightness * 1.0, brightness * 0.16574533);
        
        // TODO: Move to dedicated functions
        glUniform2f(signalScaleLoc, 0.53771f, 1.0f);
        glUniform2f(signalOffsetLoc, 0.0f, 0.0f);
        glUniform2f(beamScaleLoc, 0.2f*0.53771f / 2, 0.2f / 2);
    }
}