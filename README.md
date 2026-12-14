# VCPicker — Desktop Color Studio

**VCPicker** is a high-performance, modern, and lightweight color studio designed natively for **VAXP OS**, powered by the **ENKI Reactive UI Framework (C++20)**.

---

## ✨ Features

- ** Precision Screen Picking**: Native Wayland protocol integration (`zwlr_screencopy_v1`, `zwlr_layer_shell_v1`) with magnified loupe lens, alongside automatic fallback to X11 pointer grab.
- **🎨 Instant Multi-Format Conversion**: Real-time reactive updates for **HEX**, **RGB**, **HSL**, **HSV**, and **CMYK**.
- ** One-Click Native Clipboard**: Instant clipboard copy for each format via ENKI's native platform abstraction.
- ** Harmonious Color Palette**: Real-time generation of mathematical **Complementary** and dual **Analogous** (+30° / -30°) swatches with instant one-click color switching.
- ** WCAG 2.1 Accessibility Verification**: Live contrast ratio verification against pure white (`#FFFFFF`) and deep black (`#000000`) with dynamic **AA** and **AAA** Pass/Fail status badges.
- **🌐 Live Localization & RTL**: Dynamic `.po`/`.mo` translation support across 46 languages via `enki::I18n` with automatic RTL layout mirroring for Arabic, Persian, Central Kurdish, and Urdu.
- ** Sovereign VAXPOS Aesthetics**: Deep obsidian translucent glass surface, interactive VAXPOS client-side decorations (CSD), rounded geometry (16px), and hardware-accelerated rendering.

---

## 🛠️ Build Requirements

- `meson` (>= 0.62.0)
- `ninja`
- `enki` (>= 0.1.0)
- `wayland-client`, `wayland-cursor` (optional, for Wayland direct screencopy)
- `x11` (optional, for X11 fallback)

---

## 🚀 Building and Running

```bash
meson setup build --prefix=/usr --buildtype=release
ninja -C build
./build/src/vcpicker
```

To install system-wide:
```bash
sudo meson install -C build
```

To build Debian package:
```bash
./package.sh
```

---

## 🌐 Supported Languages

VCPicker ships with **46 languages**, all at **100% translation completion** (`28/28` strings):

| Locale | Language | Completion | Locale | Language | Completion |
| :--- | :--- | :---: | :--- | :--- | :---: |
| `ar` | Arabic (العربية) — *RTL* | 100% | `ko_KR` | Korean (한국어) | 100% |
| `az_AZ` | Azerbaijani (Azərbaycan) | 100% | `lt_LT` | Lithuanian (Lietuvių) | 100% |
| `bg_BG` | Bulgarian (Български) | 100% | `lv_LV` | Latvian (Latviešu) | 100% |
| `bn_BD` | Bengali (বাংলা) | 100% | `ms_MY` | Malay (Bahasa Melayu) | 100% |
| `ca_ES` | Catalan (Català) | 100% | `nb_NO` | Norwegian Bokmål (Norsk bokmål) | 100% |
| `ckb_IQ` | Central Kurdish (کوردیی ناوەندی) — *RTL* | 100% | `nl_NL` | Dutch (Nederlands) | 100% |
| `cs_CZ` | Czech (Čeština) | 100% | `pl_PL` | Polish (Polski) | 100% |
| `da_DK` | Danish (Dansk) | 100% | `pt_BR` | Portuguese — Brazil (Português) | 100% |
| `de_DE` | German (Deutsch) | 100% | `ro_RO` | Romanian (Română) | 100% |
| `el_GR` | Greek (Ελληνικά) | 100% | `ru_RU` | Russian (Русский) | 100% |
| `en_US` | English (US) | 100% | `sk_SK` | Slovak (Slovenčina) | 100% |
| `es_ES` | Spanish (Español) | 100% | `sl_SI` | Slovenian (Slovenščina) | 100% |
| `et_EE` | Estonian (Eesti) | 100% | `sr_RS` | Serbian (Српски) | 100% |
| `fa_IR` | Persian (فارسی) — *RTL* | 100% | `sv_SE` | Swedish (Svenska) | 100% |
| `fi_FI` | Finnish (Suomi) | 100% | `th_TH` | Thai (ไทย) | 100% |
| `fil_PH` | Filipino (Filipino) | 100% | `tr_TR` | Turkish (Türkçe) | 100% |
| `fr_FR` | French (Français) | 100% | `uk_UA` | Ukrainian (Українська) | 100% |
| `hi_IN` | Hindi (हिन्दी) | 100% | `ur_PK` | Urdu (اردو) — *RTL* | 100% |
| `hr_HR` | Croatian (Hrvatski) | 100% | `uz_UZ` | Uzbek (Oʻzbekcha) | 100% |
| `hu_HU` | Hungarian (Magyar) | 100% | `vi_VN` | Vietnamese (Tiếng Việt) | 100% |
| `id_ID` | Indonesian (Bahasa Indonesia) | 100% | `zh_CN` | Chinese — Simplified (简体中文) | 100% |
| `it_IT` | Italian (Italiano) | 100% | `zh_TW` | Chinese — Traditional (繁體中文) | 100% |
| `ja_JP` | Japanese (日本語) | 100% | | | |
| `kk_KZ` | Kazakh (Қазақша) | 100% | | | |

---
*Developed for VAXP OS*
