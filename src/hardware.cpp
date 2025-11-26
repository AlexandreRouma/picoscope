#include "hardware.h"
#include <stdexcept>
#include "dsp/buffer.h"
#include "flog/flog.h"

namespace hw {
    libusb_context* ctx = NULL;

    enum Commands {
        CMD_ADC_START,
        CMD_ADC_STOP
    };

    Device::Device(libusb_device_handle* dev) {
        // Save the device handle
        this->dev = dev;
    }

    Device::~Device() {
        // Close the device
        close();
    }

    Device::Device(Device&& b) {
        // Copy all members
        dev = b.dev;

        // Neutralize the previous object
        b.dev = NULL;
    }

    Device& Device::operator=(Device&& b) {
        // TODO
        return *this;
    }

    void Device::close() {
        // If already closed, do nothing
        if (!dev) { return; }

        // Stop the device
        stop();

        // Release the interface
        libusb_release_interface(dev, 0);

        // Close the device
        libusb_close(dev);
        dev = NULL;
    }

    void Device::start() {
        // Send the start command
        libusb_control_transfer(dev, LIBUSB_REQUEST_TYPE_VENDOR, CMD_ADC_START, 0, 0, NULL, 0, 1000);

        // Start the worker
        workerThread = std::thread(&Device::worker, this);
    }

    void Device::stop() {
        // Stop the worker
        out.stopSender();
        if (workerThread.joinable()) { workerThread.join(); }
        out.clearSendStop();

        // Send the stop command
        libusb_control_transfer(dev, LIBUSB_REQUEST_TYPE_VENDOR, CMD_ADC_STOP, 0, 0, NULL, 0, 1000);
    }

    void Device::worker() {
        // Allocate the buffer
        size_t bufferSize = 2048;
        dsp::Buffer<uint8_t> buf(bufferSize);
        
        while (true) {
            // Receive data from the device
            int count;
            int err = libusb_bulk_transfer(dev, LIBUSB_ENDPOINT_IN | 1, buf.data(), buf.size(), &count, 1000);
            if (err == LIBUSB_ERROR_TIMEOUT || count == 0) { continue; }
            else if (err) {
                flog::error("Error: {} -> {}", err, libusb_error_name(err));
                break;
            }

            // Get a stream buffer
            auto bset = out.reserve(count);

            // Convert the samples to float
            for (int i = 0; i < count; i++) {
                bset.buffer[0][i] = (float)buf[i] * (1.0f / 255.0f);
            }

            // Send the samples
            if (!out.send(count)) { break; }
        }
    }
    
    Device open() {
        // Init libusb if done yet
        if (!ctx) {
            libusb_init(&ctx);
            libusb_set_debug(ctx, LIBUSB_LOG_LEVEL_WARNING);
        }

        // Open the first scope device found
        libusb_device_handle* dev = libusb_open_device_with_vid_pid(ctx, 0xCAFE, 0x5C06);
        if (!dev) { throw std::runtime_error("No device found"); }

        // Claim the interface
        libusb_claim_interface(dev, 0);

        // Create and return the device object
        return Device(dev);
    }
}