#pragma once
#include "../shader.h"

namespace crt::shader {
    class Interframe : public Shader {
    public:
        // Default constructor
        Interframe();

        /**
         * Create a beam shader with a given time constant.
         * @param tau Time constant in seconds.
         * @param samplerate Sampling rate in Hz.
        */
        Interframe(double tau, double samplerate);

        // Destructor
        ~Interframe();

        /**
         * Set the time constant of the phosphor emulation.
         * @param tau Time constant in seconds.
         * @param samplerate Sampling rate in Hz.
        */
        void setTimeConstant(double tau, double samplerate);

        /**
         * Use the shader.
         * @param vertexCount Number of vertices that will be used per draw call.
        */
        void use(int vertexCount);

    private:
        using Shader::use;

        // Parameters
        double alpha;

        // Uniform locations
        GLuint alphaLoc;
    };
}