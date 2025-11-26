#pragma once
#include "dsp/stream.h"
#include "dsp/complex.h"

class ScanController {
public:
    ScanController(dsp::Stream<float>* in, dsp::Stream<dsp::Complex>* out);
    ~ScanController();

    void start();
    void stop();

private:
    void worker();

    std::thread workerThread;
    dsp::Stream<float>* in;
    dsp::Stream<dsp::Complex>* out;
    float x;
    float dx;
};