#pragma once
#include <memory>
#include <thread>
#include <libusb.h>
#include "dsp/stream.h"

namespace hw {
    class Device {
    public:
        // Constructor
        Device(libusb_device_handle* dev);

        // Destructor
        ~Device();

        // Move constructor
        Device(Device&& b);

        // Move assignment operator
        Device& operator=(Device&& b);

        /**
         * Close the device if it is open.
        */
        void close();

        /**
         * Start the ADC.
        */
        void start();

        /**
         * Stop the ADC.
        */
        void stop();

        /**
         * Output stream.
        */
        dsp::Stream<float> out;

    private:
        void worker();

        libusb_device_handle* dev;
        std::thread workerThread;
    };

    Device open();
}