#pragma once
#include "../shader.h"

namespace crt::shader {
    class Beam : public Shader {
    public:
        // Default constructor
        Beam();

        /**
         * Create a beam shader with a given time constant.
         * @param tau Time constant in seconds.
         * @param samplerate Sampling rate in Hz.
         * @param beamWidth Width of the beam.
        */
        Beam(double tau, double samplerate, float beamWidth = 0.005f, float brightness = 0.005f);

        // Destructor
        ~Beam();

        /**
         * Set the time constant of the phosphor emulation.
         * @param tau Time constant in seconds.
         * @param samplerate Sampling rate in Hz.
        */
        void setTimeConstant(double tau, double samplerate);

        /**
         * Set the width of the beam.
         * @param beamWidth Width of the beam.
        */
        void setBeamWidth(float beamWidth);

        /**
         * Set the brightness of the beam.
         * @param beamWidth Brightness of the beam.
        */
        void setBrightness(float brightness);

        /**
         * Use the shader.
         * @param vertexCount Number of vertices that will be used per draw call.
        */
        void use(int vertexCount);

    private:
        using Shader::use;

        void pushParameters();

        // Parameters
        float alpha;
        float beamWidth;
        float brightness;

        // Uniform locations
        GLuint alphaLoc;
        GLuint vertexCountM1Loc;
        GLuint signalScaleLoc;
        GLuint signalOffsetLoc;
        GLuint beamScaleLoc;
        GLuint beamColorLoc;
    };
}