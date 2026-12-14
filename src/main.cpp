/// @file main.cpp
/// @brief VCPicker — Desktop Reactive Color Studio Main Entrypoint.

#include "core/i18n.hpp"
#include "enki/app/app.hpp"
#include "ui/vcpicker_app.hpp"
#include <iostream>

int main(int argc, char** argv) {
    std::cout << "================================================\n";
    std::cout << "  VCPicker — ENKI Desktop Color Studio (VAXP OS)\n";
    std::cout << "================================================\n";

    vcpicker::i18n::initialize();

    enki::AppConfig config;
    config.title       = vcpicker::i18n::tr("VCPicker");
    config.width       = 440;
    config.height      = 730;
    config.resizable   = false;
    config.enable_csd  = true;
    config.enable_blur = true;
    config.app_id      = "org.vaxp.ColorPicker";
    config.clear_color = enki::Colors::Transparent;

    std::string initial_hex = "#3584E4";
    if (argc > 1 && argv[1] != nullptr && argv[1][0] != '\0') {
        initial_hex = argv[1];
    }

    return enki::runApp(std::make_shared<VCPickerApp>(initial_hex), config);
}
