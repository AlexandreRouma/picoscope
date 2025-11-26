#include "scan_controller.h"

ScanController::ScanController(dsp::Stream<float>* in, dsp::Stream<dsp::Complex>* out) {
    // Save the parameters
    this->in = in;
    this->out = out;
}

ScanController::~ScanController() {
    // TODO
}

void ScanController::start() {
    // Start the worker
    workerThread = std::thread(&ScanController::worker, this);
}

void ScanController::stop() {
    // Stop the worker
    in->stopReceiver();
    out->stopSender();
    if (workerThread.joinable()) { workerThread.join(); }
    in->clearRecvStop();
    out->clearSendStop();
}

void ScanController::worker() {
    dx = 2.0 / 2500.0;
    bool shmidt = false;
    bool lastShmidt = false;
    while (true) {
        // Get the input buffer
        auto inset = in->recv();
        if (!inset.samples) { break; }
        size_t count = inset.samples;

        // Get the output buffer
        auto outset = out->reserve(count);

        // Process
        const float* inbuf = inset.buffer[0];
        dsp::Complex* outbuf = outset.buffer[0];
        for (uintptr_t i = 0; i < count; i++) {
            // Get the input sample
            float in = inbuf[i]*2.0f - 1.0f;

            // Run the shmidt trigger
            if (shmidt && in < 0.2f) {
                shmidt = false;
            }
            else if (!shmidt && in > 0.3f) {
                shmidt = true;
            }

            // Write the output
            outbuf[i].re = x;
            outbuf[i].im = in;

            // Move the beam
            x += dx;
            if (x > 2.0f && shmidt == !lastShmidt) {
                x = -2.0f;
            }
            else if (x > 4.0f) {
                x = -2.0f;
            }
            lastShmidt = shmidt;
        }

        // Flush the input
        in->flush();

        // Send the output
        if (!out->send(count)) { break; }
    }
}