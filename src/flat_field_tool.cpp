#include "vnp/camera.h"
#include "vnp/flat_field.h"

#include <iostream>
#include <stdexcept>
#include <string>

int main(int argc, char **argv) {
    try {
        const auto options = vnp::parseFlatFieldToolCommandLine(argc, argv);
        if (options.help) {
            std::cout << vnp::flatFieldToolHelp(argv[0]);
            return 0;
        }
        if (options.action == vnp::FlatFieldAction::Generate &&
            (options.config.width != 14192 || options.config.height != 10640 ||
             options.config.offsetX != 0 || options.config.offsetY != 0)) {
            throw std::invalid_argument("Flat-field generation requires full-sensor ROI: offset 0,0 and size 14192x10640");
        }

        vnp::Camera camera;
        auto &grabber = camera.grabber();
        grabber.setString<Euresys::RemoteModule>("FlatFieldDataSelector", options.dataSelector);
        if (options.action == vnp::FlatFieldAction::Save) {
            grabber.execute<Euresys::RemoteModule>("FlatFieldDataSave");
            std::cout << "Saved generated flat-field data to camera flash in " << options.dataSelector << '\n';
            return 0;
        }
        if (options.action == vnp::FlatFieldAction::Load) {
            grabber.execute<Euresys::RemoteModule>("FlatFieldDataLoad");
            std::cout << "Loaded flat-field data from camera flash in " << options.dataSelector << '\n';
            return 0;
        }

        auto config = options.config;
        config.flatFieldCorrection = "Off";
        camera.configureNative(config);
        grabber.setString<Euresys::RemoteModule>("FlatFieldDataSelector", options.dataSelector);
        grabber.execute<Euresys::RemoteModule>("FlatFieldDataGenerate");
        grabber.reallocBuffers(1);
        grabber.start(1);
        if (vnp::shouldIssueSoftwareTrigger(config)) grabber.execute<Euresys::RemoteModule>("TriggerSoftware");
        const auto frame = camera.captureFrame();
        camera.stop();
        vnp::validateNativeFrame(frame, config);
        std::cout << "Generated flat-field data in volatile memory for " << options.dataSelector
                  << "; use --action save to write it to camera flash\n";
        return 0;
    } catch (const std::exception &e) {
        std::cerr << "flat_field_tool: " << e.what() << '\n';
        return 1;
    }
}
