/// @file vcpicker_app.cpp
/// @brief VCPicker — ENKI Desktop Reactive Color Studio Implementation.

#include "vcpicker_app.hpp"

#include "../core/color_engine.hpp"
#include "../core/global_menu_exporter.hpp"
#include "../core/i18n.hpp"
#include "../portal/screen_picker.hpp"

#include "enki/app/theme.hpp"
#include "enki/widgets/window_frame.hpp"
#include "enki/widgets/titlebar.hpp"
#include "enki/widgets/container.hpp"
#include "enki/widgets/flexbox.hpp"
#include "enki/widgets/text.hpp"
#include "enki/widgets/text_field.hpp"
#include "enki/widgets/button.hpp"
#include "enki/widgets/icon_button.hpp"
#include "enki/widgets/icons_material.hpp"
#include "enki/widgets/card.hpp"
#include "enki/widgets/scroll_view.hpp"
#include "enki/widgets/stack.hpp"
#include "enki/widgets/gesture_detector.hpp"
#include "enki/platform/platform.hpp"

#include <algorithm>
#include <chrono>
#include <cstdio>
#include <iomanip>
#include <iostream>
#include <sstream>

using namespace enki;

namespace {

WidgetPtr makeDirText(std::string s, TextStyle st, TextDirection dir) {
    auto w = text(std::move(s), std::move(st));
    w->text_direction = dir;
    return w;
}

std::vector<WidgetPtr> maybeMirror(std::vector<WidgetPtr> items, bool rtl) {
    if (rtl) std::reverse(items.begin(), items.end());
    return items;
}

Color hexToColor(const std::string& hex) {
    if (hex.empty() || hex[0] != '#') return 0xFF3584E4;
    std::string s = hex.substr(1);
    if (s.length() == 6) {
        try {
            uint32_t val = std::stoul(s, nullptr, 16);
            return 0xFF000000 | val;
        } catch (...) {
            return 0xFF3584E4;
        }
    }
    return 0xFF3584E4;
}

std::string formatRatio(double ratio) {
    std::ostringstream ss;
    ss << std::fixed << std::setprecision(2) << ratio << ":1";
    return ss.str();
}

struct FormattedColorStrings {
    std::string hex;
    std::string rgb;
    std::string hsl;
    std::string hsv;
    std::string cmyk;
};

FormattedColorStrings formatColorStrings(const std::string& current_hex) {
    vcpicker::ColorRGB rgb = vcpicker::hexToRgb(current_hex);
    vcpicker::ColorHSL hsl = vcpicker::rgbToHsl(rgb);
    vcpicker::ColorHSV hsv = vcpicker::rgbToHsv(rgb);
    vcpicker::ColorCMYK cmyk = vcpicker::rgbToCmyk(rgb);

    char rgb_buf[64], hsl_buf[64], hsv_buf[64], cmyk_buf[64];
    std::snprintf(rgb_buf, sizeof(rgb_buf), "rgb(%d, %d, %d)",
                  (int)(rgb.r * 255.0 + 0.5), (int)(rgb.g * 255.0 + 0.5), (int)(rgb.b * 255.0 + 0.5));
    std::snprintf(hsl_buf, sizeof(hsl_buf), "hsl(%.0f, %.0f%%, %.0f%%)",
                  hsl.h, hsl.s * 100.0, hsl.l * 100.0);
    std::snprintf(hsv_buf, sizeof(hsv_buf), "hsv(%.0f, %.0f%%, %.0f%%)",
                  hsv.h, hsv.s * 100.0, hsv.v * 100.0);
    std::snprintf(cmyk_buf, sizeof(cmyk_buf), "cmyk(%.0f%%, %.0f%%, %.0f%%, %.0f%%)",
                  cmyk.c * 100.0, cmyk.m * 100.0, cmyk.y * 100.0, cmyk.k * 100.0);

    return {current_hex, rgb_buf, hsl_buf, hsv_buf, cmyk_buf};
}

} // namespace

class VCPickerAppState : public State {
public:
    std::string current_hex = "#3584E4";
    std::string copied_format = "";
    std::chrono::steady_clock::time_point copied_time;
    std::shared_ptr<TextFieldController> hex_controller;

    vcpicker::GlobalMenuExporter global_menu_;
    size_t poll_cb_ = 0;
    size_t locale_slot_ = 0;

    vcpicker::GlobalMenuState buildMenuState() const {
        int tmode = 0;
        switch (ThemeManager::mode()) {
            case ThemeMode::System: tmode = 0; break;
            case ThemeMode::Light:  tmode = 1; break;
            case ThemeMode::Dark:   tmode = 2; break;
            case ThemeMode::Live:   tmode = 3; break;
        }
        return vcpicker::GlobalMenuState{
            .theme_mode = tmode,
            .locale_tag = vcpicker::i18n::current_tag(),
        };
    }

    void handleMenuAction(vcpicker::GlobalMenuAction act) {
        using A = vcpicker::GlobalMenuAction;
        auto fmt = formatColorStrings(current_hex);
        switch (act) {
            case A::PickScreen:  triggerScreenPick(); break;
            case A::QuitApp:     if (App::instance()) App::instance()->quit(); break;
            case A::CopyHex:     copyToClipboard(fmt.hex,  "HEX"); break;
            case A::CopyRgb:     copyToClipboard(fmt.rgb,  "RGB"); break;
            case A::CopyHsl:     copyToClipboard(fmt.hsl,  "HSL"); break;
            case A::CopyHsv:     copyToClipboard(fmt.hsv,  "HSV"); break;
            case A::CopyCmyk:    copyToClipboard(fmt.cmyk, "CMYK"); break;
            case A::ThemeSystem: ThemeManager::setMode(ThemeMode::System); break;
            case A::ThemeLight:  ThemeManager::setMode(ThemeMode::Light); break;
            case A::ThemeDark:   ThemeManager::setMode(ThemeMode::Dark); break;
            case A::ThemeLive:   ThemeManager::setMode(ThemeMode::Live); break;
            case A::None:        break;
        }
        global_menu_.sync_state(buildMenuState());
    }

    void initState() override {
        State::initState();
        auto* app = static_cast<const VCPickerApp*>(widget());
        if (app && !app->initial_hex.empty()) {
            current_hex = app->initial_hex;
        }
        hex_controller = std::make_shared<TextFieldController>(current_hex);

        global_menu_.start(buildMenuState());
        locale_slot_ = I18n::onLocaleChanged().connect([this](const Locale&) {
            if (mounted()) {
                setState([] {});
            }
        });
        poll_cb_ = SchedulerBinding::instance().addFrameCallback([this]() {
            if (!mounted()) return;
            for (auto act : global_menu_.take_pending_actions()) {
                handleMenuAction(act);
            }
        });
    }

    void dispose() override {
        if (locale_slot_ != 0) {
            I18n::onLocaleChanged().disconnect(locale_slot_);
            locale_slot_ = 0;
        }
        if (poll_cb_ != 0) {
            SchedulerBinding::instance().removeFrameCallback(poll_cb_);
            poll_cb_ = 0;
        }
        global_menu_.stop();
        State::dispose();
    }

    void setColor(std::string hex) {
        if (hex.empty()) return;
        if (hex[0] != '#') hex = "#" + hex;
        std::transform(hex.begin(), hex.end(), hex.begin(), ::toupper);
        if (hex.length() > 7) hex = hex.substr(0, 7);

        setState([this, hex]() {
            current_hex = hex;
            if (hex_controller && hex_controller->text != hex) {
                hex_controller->text = hex;
            }
        });
    }

    void copyToClipboard(const std::string& text, const std::string& format_name) {
        if (auto* plat = Platform::instance()) {
            plat->setClipboardText(text);
        }
        setState([this, format_name]() {
            copied_format = format_name;
            copied_time = std::chrono::steady_clock::now();
        });
    }

    void triggerScreenPick() {
        vcpicker::ScreenPicker::pick([this](const std::string& hex) {
            if (!hex.empty()) {
                this->setColor(hex);
            }
        });
    }

    WidgetPtr buildFormatRow(const std::string& label, const std::string& value,
                             Color tag_color, const ThemeData& theme) {
        bool is_copied = (copied_format == label);

        auto tag = container({
            .color = theme_colors::withAlpha(tag_color, theme.is_dark ? 0.18f : 0.14f),
            .border_radius = BorderRadius::circular(6.0f),
            .border = Border(theme_colors::withAlpha(tag_color, theme.is_dark ? 0.70f : 0.55f), 1.0f),
            .align = Alignment::Center,
            .width = 54_px,
            .height = 28_px,
            .child = text(label, {
                .color = tag_color,
                .font_size = 11.0f,
                .font_weight = FontWeight::Bold,
            })
        });

        const bool rtl = vcpicker::i18n::is_rtl();

        auto value_widget = expanded(container({
            .align = rtl ? Alignment::CenterRight : Alignment::CenterLeft,
            .padding = StyleInsets::symmetric(0.0f, 10.0f),
            .child = text(value, {
                .color = theme.text,
                .font_size = 13.0f,
                .font_weight = FontWeight::Medium,
            })
        }));

        const Color copy_bg = is_copied
            ? 0x3310B981
            : theme.muted_plate;
        const Color copy_bd = is_copied
            ? 0xFF10B981
            : theme.separator;
        const Color copy_fg = is_copied
            ? (theme.is_dark ? 0xFF34D399 : 0xFF059669)
            : theme.disabled_text;

        auto copy_btn = gestureDetector({
            .child = container({
                .color = copy_bg,
                .border_radius = BorderRadius::circular(6.0f),
                .border = Border(copy_bd, 1.0f),
                .align = Alignment::Center,
                .width = 32_px,
                .height = 32_px,
                .child = text(is_copied ? "✓" : "❐", {
                    .color = copy_fg,
                    .font_size = 13.0f,
                    .font_weight = FontWeight::Bold,
                })
            }),
            .hit_test_behavior = HitTestBehavior::Opaque,
            .cursor_type = SystemCursor::Pointer,
            .on_tap = [this, value, label]() {
                copyToClipboard(value, label);
            }
        });

        return container({
            .color = theme_colors::withAlpha(theme.second_background, theme.is_dark ? 0.45f : 0.72f),
            .border_radius = BorderRadius::circular(8.0f),
            .border = Border(theme.separator, 1.0f),
            .padding = StyleInsets::symmetric(6.0f, 12.0f),
            .child = row({
                .align_items = Align::Center,
                .gap = StyleValue::point(8.0f),
                .children = maybeMirror({
                    tag,
                    value_widget,
                    copy_btn
                }, vcpicker::i18n::is_rtl())
            })
        });
    }

    WidgetPtr buildWcagBadge(const std::string& label, bool pass, const ThemeData& theme) {
        const Color pass_fg = theme.is_dark ? 0xFF34D399 : 0xFF059669;
        const Color fail_fg = theme.is_dark ? 0xFFF87171 : 0xFFDC2626;
        std::string badge_text = pass
            ? vcpicker::i18n::tr("{level} PASS", {{"level", label}})
            : vcpicker::i18n::tr("{level} FAIL", {{"level", label}});
        return container({
            .color = pass ? 0x2510B981 : 0x25EF4444,
            .border_radius = BorderRadius::circular(6.0f),
            .border = Border(pass ? 0xFF10B981 : 0xFFEF4444, 1.0f),
            .padding = StyleInsets::symmetric(3.0f, 8.0f),
            .child = makeDirText(std::move(badge_text), {
                .color = pass ? pass_fg : fail_fg,
                .font_size = 10.0f,
                .font_weight = FontWeight::Bold,
            }, vcpicker::i18n::text_direction())
        });
    }

    WidgetPtr buildSwatch(const std::string& hex, const std::string& label,
                          bool is_active, const ThemeData& theme) {
        Color c = hexToColor(hex);
        std::vector<BoxShadow> shadows;
        if (is_active) {
            shadows.push_back(BoxShadow::glow(theme_colors::withAlpha(theme.accent, 0.40f), 8.0f));
        } else {
            shadows.push_back(BoxShadow(0x28000000, {0.0f, 2.0f}, 4.0f));
        }

        return gestureDetector({
            .child = column({
                .align_items = Align::Center,
                .gap = StyleValue::point(6.0f),
                .children = {
                    container({
                        .color = c,
                        .border_radius = BorderRadius::circular(10.0f),
                        .border = Border(is_active ? theme.accent : theme.separator, is_active ? 2.5f : 1.0f),
                        .box_shadow = shadows,
                        .width = 44_px,
                        .height = 44_px,
                    }),
                    makeDirText(label, {
                        .color = theme.disabled_text,
                        .font_size = 10.0f,
                        .font_weight = FontWeight::SemiBold,
                    }, vcpicker::i18n::text_direction()),
                    text(hex, {
                        .color = theme.text,
                        .font_size = 10.0f,
                    })
                }
            }),
            .hit_test_behavior = HitTestBehavior::Opaque,
            .cursor_type = SystemCursor::Pointer,
            .on_tap = [this, hex]() {
                setColor(hex);
            }
        });
    }

    WidgetPtr build(BuildContext&) override {
        return themeBuilder([this](BuildContext&, const ThemeData& theme) -> WidgetPtr {
            global_menu_.sync_state(buildMenuState());

            const bool rtl = vcpicker::i18n::is_rtl();
            const TextDirection dir = vcpicker::i18n::text_direction();

            vcpicker::ColorRGB rgb = vcpicker::hexToRgb(current_hex);
            Color enki_active = hexToColor(current_hex);
            auto fmt = formatColorStrings(current_hex);

            // WCAG Calculations
            vcpicker::ColorRGB white_rgb{1.0, 1.0, 1.0, 1.0};
            vcpicker::ColorRGB black_rgb{0.0, 0.0, 0.0, 1.0};
            double white_ratio = vcpicker::getContrastRatio(rgb, white_rgb);
            double black_ratio = vcpicker::getContrastRatio(rgb, black_rgb);
            bool white_aa  = vcpicker::passesAA(white_ratio);
            bool white_aaa = vcpicker::passesAAA(white_ratio);
            bool black_aa  = vcpicker::passesAA(black_ratio);
            bool black_aaa = vcpicker::passesAAA(black_ratio);

            // Harmonious Palettes
            vcpicker::ColorRGB comp_rgb = vcpicker::getComplementary(rgb);
            std::string comp_hex = vcpicker::rgbToHex(comp_rgb);

            auto [an1_rgb, an2_rgb] = vcpicker::getAnalogous(rgb);
            std::string an1_hex = vcpicker::rgbToHex(an1_rgb);
            std::string an2_hex = vcpicker::rgbToHex(an2_rgb);

            // Text contrast on hero card
            double luma = 0.299 * rgb.r + 0.587 * rgb.g + 0.114 * rgb.b;
            Color hero_fg     = luma > 0.55 ? 0xFF0F172A : 0xFFFFFFFF;
            Color hero_sub_fg = luma > 0.55 ? 0xCC0F172A : 0xCCFFFFFF;

            // 1. Hero Preview Card
            std::vector<BoxShadow> hero_shadows = { BoxShadow::glow(enki_active & 0x66FFFFFF, 16.0f) };
            auto hero_card = container({
                .color = enki_active,
                .border_radius = BorderRadius::circular(14.0f),
                .border = Border(0x30FFFFFF, 1.5f),
                .box_shadow = hero_shadows,
                .align = rtl ? Alignment::CenterRight : Alignment::CenterLeft,
                .height = 100_px,
                .padding = StyleInsets::symmetric(14.0f, 16.0f),
                .child = row({
                    .align_items = Align::Center,
                    .children = maybeMirror({
                        column({
                            .justify_content = Justify::Center,
                            .align_items = rtl ? Align::End : Align::Start,
                            .gap = StyleValue::point(2.0f),
                            .width = 220_px,
                            .children = {
                                makeDirText(vcpicker::i18n::tr("ACTIVE COLOR"), {
                                    .color = hero_sub_fg,
                                    .font_size = 11.0f,
                                    .font_weight = FontWeight::Bold,
                                }, dir),
                                text(current_hex, {
                                    .color = hero_fg,
                                    .font_size = 24.0f,
                                    .font_weight = FontWeight::ExtraBold,
                                })
                            }
                        }),
                        spacer(),
                        button(ButtonProps{
                            .child = row({
                                .align_items = Align::Center,
                                .gap = StyleValue::point(6.0f),
                                .children = maybeMirror({
                                    text("🎯", { .font_size = 14.0f }),
                                    makeDirText(vcpicker::i18n::tr("Pick Screen"), {
                                        .color = 0xFFFFFFFF,
                                        .font_size = 12.0f,
                                        .font_weight = FontWeight::Bold,
                                    }, dir)
                                }, rtl)
                            }),
                            .on_pressed = [this]() { triggerScreenPick(); },
                            .normal_color = 0x50000000,
                            .hover_color = 0x80000000,
                            .pressed_color = 0xAA000000,
                            .border_radius = 8.0f,
                            .padding = EdgeInsets::symmetric(8.0f, 14.0f),
                        })
                    }, rtl)
                })
            });

            // 2. Format Input & Values
            auto formats_section = column({
                .gap = StyleValue::point(6.0f),
                .children = {
                    buildFormatRow("HEX",  fmt.hex,  theme.accent, theme),
                    buildFormatRow("RGB",  fmt.rgb,  0xFF8B5CF6, theme),
                    buildFormatRow("HSL",  fmt.hsl,  0xFF10B981, theme),
                    buildFormatRow("HSV",  fmt.hsv,  0xFFF59E0B, theme),
                    buildFormatRow("CMYK", fmt.cmyk, 0xFFEC4899, theme),
                }
            });

            const Color card_bg = theme_colors::withAlpha(theme.second_background, theme.is_dark ? 0.50f : 0.78f);

            // 3. WCAG Contrast Card
            auto wcag_card = container({
                .color = card_bg,
                .border_radius = BorderRadius::circular(10.0f),
                .border = Border(theme.separator, 1.0f),
                .padding = StyleInsets::all(12.0f),
                .child = column({
                    .gap = StyleValue::point(8.0f),
                    .children = {
                        container({
                            .align = rtl ? Alignment::CenterRight : Alignment::CenterLeft,
                            .child = makeDirText(vcpicker::i18n::tr("WCAG 2.1 CONTRAST ACCESSIBILITY"), {
                                .color = theme.disabled_text,
                                .font_size = 10.0f,
                                .font_weight = FontWeight::Bold,
                            }, dir),
                        }),
                        row({
                            .gap = StyleValue::point(10.0f),
                            .children = maybeMirror({
                                // On White
                                expanded(container({
                                    .color = theme.muted_plate,
                                    .border_radius = BorderRadius::circular(8.0f),
                                    .padding = StyleInsets::all(8.0f),
                                    .child = column({
                                        .align_items = Align::Center,
                                        .gap = StyleValue::point(6.0f),
                                        .children = {
                                            makeDirText(vcpicker::i18n::tr("On White"), { .color = theme.disabled_text, .font_size = 11.0f, .font_weight = FontWeight::SemiBold }, dir),
                                            text(formatRatio(white_ratio), { .color = theme.text, .font_size = 14.0f, .font_weight = FontWeight::Bold }),
                                            row({
                                                .gap = StyleValue::point(4.0f),
                                                .children = {
                                                    buildWcagBadge("AA",  white_aa,  theme),
                                                    buildWcagBadge("AAA", white_aaa, theme),
                                                }
                                            })
                                        }
                                    })
                                })),
                                // On Black
                                expanded(container({
                                    .color = theme.muted_plate,
                                    .border_radius = BorderRadius::circular(8.0f),
                                    .padding = StyleInsets::all(8.0f),
                                    .child = column({
                                        .align_items = Align::Center,
                                        .gap = StyleValue::point(6.0f),
                                        .children = {
                                            makeDirText(vcpicker::i18n::tr("On Black"), { .color = theme.disabled_text, .font_size = 11.0f, .font_weight = FontWeight::SemiBold }, dir),
                                            text(formatRatio(black_ratio), { .color = theme.text, .font_size = 14.0f, .font_weight = FontWeight::Bold }),
                                            row({
                                                .gap = StyleValue::point(4.0f),
                                                .children = {
                                                    buildWcagBadge("AA",  black_aa,  theme),
                                                    buildWcagBadge("AAA", black_aaa, theme),
                                                }
                                            })
                                        }
                                    })
                                }))
                            }, rtl)
                        })
                    }
                })
            });

            // 4. Harmonious Palette
            auto palette_section = container({
                .color = card_bg,
                .border_radius = BorderRadius::circular(10.0f),
                .border = Border(theme.separator, 1.0f),
                .padding = StyleInsets::all(12.0f),
                .child = column({
                    .gap = StyleValue::point(10.0f),
                    .children = {
                        container({
                            .align = rtl ? Alignment::CenterRight : Alignment::CenterLeft,
                            .child = makeDirText(vcpicker::i18n::tr("HARMONIOUS COLOR PALETTE"), {
                                .color = theme.disabled_text,
                                .font_size = 10.0f,
                                .font_weight = FontWeight::Bold,
                            }, dir),
                        }),
                        row({
                            .justify_content = Justify::SpaceAround,
                            .children = maybeMirror({
                                buildSwatch(current_hex, vcpicker::i18n::tr("Base"),        true,  theme),
                                buildSwatch(comp_hex,    vcpicker::i18n::tr("Complement"),  false, theme),
                                buildSwatch(an1_hex,     vcpicker::i18n::tr("Analog +30°"), false, theme),
                                buildSwatch(an2_hex,     vcpicker::i18n::tr("Analog -30°"), false, theme),
                            }, rtl)
                        })
                    }
                })
            });

            // Main Body Column
            auto body = container({
                .padding = StyleInsets::all(16.0f),
                .child = column({
                    .gap = StyleValue::point(12.0f),
                    .children = {
                        hero_card,
                        formats_section,
                        wcag_card,
                        palette_section,
                    }
                })
            });

            return windowFrame(WindowFrameProps{
                .content = body,
                .title = vcpicker::i18n::tr("VCPicker — Color Harmony Studio"),
                .border_radius = theme.window_radius,
                .border_color = theme.separator,
                .border_width = 1.0f,
                .background_color = theme.background,
                .titlebar_style = TitleBarStyle::Sovereign,
                .enable_resize = false,
            });
        });
    }
};

std::unique_ptr<State> VCPickerApp::createState() {
    return std::make_unique<VCPickerAppState>();
}
