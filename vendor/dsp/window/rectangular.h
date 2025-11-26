#pragma once
#include "../window.h"

namespace dsp::window {
    class Rectangular : public Window {
    public:
        Rectangular();
        
    private:
        void define();
    };
}