#include "crt.h"
#include "flog/flog.h"
#include <stdexcept>

namespace crt {
    Display::Display(int width, int height) {
        // Create the linear render buffer
        glGenFramebuffers(1, &renderBufferId);
        glBindFramebuffer(GL_FRAMEBUFFER, renderBufferId);

        // Create the linear render texture
        glGenTextures(1, &renderTexId);

        // Initialize the render texture and scaling variables
        setSize(width, height);

        // Configure the render buffer to use the texture as a target
        glFramebufferTexture(GL_FRAMEBUFFER, GL_COLOR_ATTACHMENT0, renderTexId, 0);
        GLenum drawBuffers[] = { GL_COLOR_ATTACHMENT0 };
        glDrawBuffers(1, drawBuffers);

        // Initialize the shaders
        interframeShader = shader::Interframe(0.02, 192000);
        beamShader = shader::Beam(0.02, 192000, 0.0025, 0.001);
        outputShader = shader::Output();

        // Get attribute locations
        // TODO: Need to garanteed they're the same on both shaders
        interframeVertLoc = interframeShader.getAttribLocation("vert");
        beamSampleLoc = beamShader.getAttribLocation("sample");
        outputVertLoc = outputShader.getAttribLocation("vert");

        // Generate and bind the interframe vertex array object
        glGenVertexArrays(1, &interframeVAO);
        glBindVertexArray(interframeVAO);

        // Generate and bind the interframe vertex buffer
        glGenBuffers(1, &interframeVBO);
        glBindBuffer(GL_ARRAY_BUFFER, interframeVBO);
        float quadVertices[] = {
            -1.0f, -1.0f,
             1.0f, -1.0f,
            -1.0f,  1.0f,
             1.0f,  1.0f
        };
        glBufferData(GL_ARRAY_BUFFER, sizeof(quadVertices), quadVertices, GL_STATIC_DRAW);
        glVertexAttribPointer(interframeVertLoc, 2, GL_FLOAT, GL_FALSE, 2*sizeof(float), NULL);
        glEnableVertexAttribArray(interframeVertLoc);

        // Generate and bind the beam vertex array object
        glGenVertexArrays(1, &beamVAO);
        glBindVertexArray(beamVAO);

        // Generate and bind ther vertiex buffer
        buffer.reserve(2000000);
        glGenBuffers(1, &beamVBO);
        glBindBuffer(GL_ARRAY_BUFFER, beamVBO);
        glVertexAttribPointer(beamSampleLoc, 2, GL_FLOAT, GL_FALSE, 2*sizeof(float), NULL);
        glEnableVertexAttribArray(beamSampleLoc);

        // Generate and bind the output vertex array object
        glGenVertexArrays(1, &outputVAO);
        glBindVertexArray(outputVAO);

        // Generate and bind the output vertex buffer
        glGenBuffers(1, &outputVBO);
        glBindBuffer(GL_ARRAY_BUFFER, outputVBO);
        glBufferData(GL_ARRAY_BUFFER, sizeof(quadVertices), quadVertices, GL_STATIC_DRAW);
        glVertexAttribPointer(outputVertLoc, 2, GL_FLOAT, GL_FALSE, 2*sizeof(float), NULL);
        glEnableVertexAttribArray(outputVertLoc);

        // Start the buffer worker
        bufferWorkerThread = std::thread(&Display::bufferWorker, this);
    }

    Display::~Display() {
        // TODO
    }

    void Display::setSize(int width, int height) {
        // Save size
        this->width = width;
        this->height = height;
        firstFrame = true;

        // TODO: Rest

        // Reconfigure the render texture
        glBindTexture(GL_TEXTURE_2D, renderTexId);
        glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA32F, width, height, 0, GL_RGBA, GL_FLOAT, NULL);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_NEAREST);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_NEAREST);
    }

    void Display::render() {
        // Bind the render buffer
        glBindFramebuffer(GL_FRAMEBUFFER, renderBufferId);
        glViewport(0, 0, width, height);

        if (firstFrame) {
            // Fully clear the framebuffer
            glClearColor(0, 0, 0, 1);
            glClear(GL_COLOR_BUFFER_BIT);
            firstFrame = false;
        }

        // Enable color blending
        glEnable(GL_BLEND);
        glBlendEquation(GL_FUNC_ADD);

        // Disable depth checking
        glDisable(GL_DEPTH_TEST);

        {
            // Acquire the buffer
            std::lock_guard<std::mutex> lck(bufferMtx);

            // If there are no samples to render, there is nothing more to do
            if (sampsInBuffer < 2) { return; }

            // Do inter-frame processing
            interframeShader.use(sampsInBuffer);
            glBindVertexArray(interframeVAO);
            glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
            glDrawArrays(GL_TRIANGLE_STRIP, 0, 4);

            // Prepare for beam processing
            beamShader.use(sampsInBuffer);
            glBindVertexArray(beamVAO);
            glBindBuffer(GL_ARRAY_BUFFER, beamVBO);
            glBlendFunc(GL_ONE, GL_ONE);

            // Send the samples to the GPU and render the beam
            glBufferData(GL_ARRAY_BUFFER, sampsInBuffer*sizeof(dsp::Complex), buffer.data(), GL_DYNAMIC_DRAW);
            int toDraw = sampsInBuffer-1;
            buffer[0] = buffer[toDraw];
            sampsInBuffer = 1;
            glDrawArrays(GL_LINE_STRIP, 0, toDraw);
        }

        // Select the screen framebuffer
        glBindFramebuffer(GL_FRAMEBUFFER, 0);
        glViewport(0, 0, width, height);
        glClearColor(0, 0, 0, 1);
        glClear(GL_COLOR_BUFFER_BIT);

        // Do output processing
        outputShader.use();
        glBindVertexArray(outputVAO);
        glBindTexture(GL_TEXTURE0, renderTexId);
        glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
        glDrawArrays(GL_TRIANGLE_STRIP, 0, 4);
    }

    void Display::bufferWorker() {
        while (true) {
            // Receive samples from the stream
            auto bset = in.recv();
            if (!bset.samples) { break; }

            {
                // Acquire the buffer
                std::lock_guard<std::mutex> lck(bufferMtx);

                // If there is enough space, copy the samples
                if (sampsInBuffer + bset.samples <= 2000000) {
                    memcpy(&buffer[sampsInBuffer], bset.buffer[0], bset.samples * sizeof(dsp::Complex));
                    sampsInBuffer += bset.samples;
                }
            }

            // Flush the samples
            in.flush();
        }
    }
}
