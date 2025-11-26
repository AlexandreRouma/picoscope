#pragma once
#include "glad/glad.h"
#include "dsp/stream.h"
#include "dsp/complex.h"
#include "dsp/buffer.h"
#include "shaders/interframe.h"
#include "shaders/beam.h"
#include "shaders/output.h"
#include <mutex>
#include <stddef.h>

namespace crt {
    class Display {
    public:
        Display(int width, int height);
        ~Display();

        void setSize(int width, int height);
        
        void render();

        dsp::Stream<dsp::Complex> in;

    private:
        void bufferWorker();

        // Misc state
        GLuint renderBufferId;
        GLuint renderTexId;
        bool firstFrame = true;
        int width;
        int height;

        // Interframe objects
        shader::Interframe interframeShader;
        GLuint interframeVertLoc;
        GLuint interframeVAO;
        GLuint interframeVBO;

        // Beam rendering objects
        shader::Beam beamShader;
        GLuint beamSampleLoc;
        GLuint beamVAO;
        GLuint beamVBO;

        // Output objects
        shader::Output outputShader;
        GLuint outputVertLoc;
        GLuint outputVAO;
        GLuint outputVBO;

        // Buffer thread
        std::mutex bufferMtx;
        std::thread bufferWorkerThread;
        dsp::Buffer<dsp::Complex> buffer;
        int sampsInBuffer = 1;
    };
}
