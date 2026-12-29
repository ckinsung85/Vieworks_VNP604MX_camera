#include "vnp/camera_metadata.h"

namespace vnp {
namespace {

struct Temperatures {
    double sensor;
    double mainboard;
};

Temperatures readTemperatures(Euresys::EGrabber<Euresys::CallbackOnDemand> &grabber) {
    const auto original = grabber.getString<Euresys::RemoteModule>("DeviceTemperatureSelector");
    try {
        grabber.setString<Euresys::RemoteModule>("DeviceTemperatureSelector", "Sensor");
        const double sensor = grabber.getFloat<Euresys::RemoteModule>("DeviceTemperature");
        grabber.setString<Euresys::RemoteModule>("DeviceTemperatureSelector", "Mainboard");
        const double mainboard = grabber.getFloat<Euresys::RemoteModule>("DeviceTemperature");
        grabber.setString<Euresys::RemoteModule>("DeviceTemperatureSelector", original);
        return {sensor, mainboard};
    } catch (...) {
        try {
            grabber.setString<Euresys::RemoteModule>("DeviceTemperatureSelector", original);
        } catch (...) {
        }
        throw;
    }
}

}  // namespace

void writeCommonCameraMetadata(std::ostream &out, Camera &camera, const Config &config) {
    auto &g = camera.grabber();
    out << "black_level = " << g.getFloat<Euresys::RemoteModule>("BlackLevel") << '\n'
        << "hot_pixel_correction = " << g.getString<Euresys::RemoteModule>("HotPixelCorrection") << '\n'
        << "dynamic_defective_pixel_correction = " << g.getString<Euresys::RemoteModule>("DynamicDefectivePixelCorrection") << '\n'
        << "defective_pixel_offset_threshold = " << g.getFloat<Euresys::RemoteModule>("DefectivePixelOffsetThreshold") << '\n'
        << "defective_pixel_offset_threshold_12bit = " << config.defectivePixelOffsetThreshold << '\n'
        << "test_pattern = " << g.getString<Euresys::RemoteModule>("TestPattern") << '\n'
        << "reverse_x = " << g.getString<Euresys::RemoteModule>("ReverseX") << '\n'
        << "flat_field_correction = " << g.getString<Euresys::RemoteModule>("FlatFieldCorrection") << '\n'
        << "flat_field_data_selector = " << g.getString<Euresys::RemoteModule>("FlatFieldDataSelector") << '\n'
        << "fan_operation_mode = " << g.getString<Euresys::RemoteModule>("FanOperationMode") << '\n'
        << "peltier_operation_mode = " << g.getString<Euresys::RemoteModule>("PeltierOperationMode") << '\n'
        << "target_temperature = " << g.getFloat<Euresys::RemoteModule>("TargetTemperature") << '\n'
        << "acquisition_frame_rate = " << g.getFloat<Euresys::RemoteModule>("AcquisitionFrameRate") << '\n';
    try {
        out << "fan_rpm = " << g.getFloat<Euresys::RemoteModule>("FanSpeed") << '\n';
    } catch (const std::exception &) {
        out << "fan_rpm = unavailable\n";
    }
    const auto awbOffsetX = g.getInteger<Euresys::RemoteModule>("RoiOffsetX");
    const auto awbOffsetY = g.getInteger<Euresys::RemoteModule>("RoiOffsetY");
    const auto awbWidth = g.getInteger<Euresys::RemoteModule>("RoiWidth");
    const auto awbHeight = g.getInteger<Euresys::RemoteModule>("RoiHeight");
    const bool matchesImageRoi = awbOffsetX == g.getInteger<Euresys::RemoteModule>("OffsetX") &&
                                 awbOffsetY == g.getInteger<Euresys::RemoteModule>("OffsetY") &&
                                 awbWidth == g.getInteger<Euresys::RemoteModule>("Width") &&
                                 awbHeight == g.getInteger<Euresys::RemoteModule>("Height");
    out << "awb_data_roi_mode = " << (matchesImageRoi ? "image_roi" : "custom") << '\n'
        << "awb_data_roi_offset_x = " << awbOffsetX << '\n'
        << "awb_data_roi_offset_y = " << awbOffsetY << '\n'
        << "awb_data_roi_width = " << awbWidth << '\n'
        << "awb_data_roi_height = " << awbHeight << '\n';
    const auto temperatures = readTemperatures(g);
    out << "sensor_temperature_c = " << temperatures.sensor << '\n'
        << "mainboard_temperature_c = " << temperatures.mainboard << '\n';
}

}  // namespace vnp
