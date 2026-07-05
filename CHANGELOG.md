# Changelog

All notable changes to the **Smart Water Softener IoT Controller MVP** project will be documented in this file.

The format is based on [Keep a Changelog](https://keepachangelog.com/en/1.0.0/),
and this project adheres to [Semantic Versioning](https://semver.org/spec/v2.0.0.html).

## [1.2.0] - 2026-07-05

### Added
- Comprehensive PDF technical report (`docs/Report.pdf`) with Table of Contents, hardware rationale, code snippets, 18-test validation table, performance metrics, limitations, and interview Q&A section.
- Annotated screenshots for Blynk dashboard, Wokwi circuit, FAULT state, and Regeneration cycle views (`screenshots/`).
- `demo/Demo_Steps.md` — step-by-step 6-scene recording script for the demo video submission.

### Fixed
- `sensors.cpp`: Replaced integer `map()` with float-safe linear interpolation for salt level calculation.
- `state_machine.cpp`: `saltHistory[]` filter buffer is now reset alongside `tdsHistory[]` after successful regeneration.
- `SmartWaterSoftener.ino`: WiFi credentials now read from `config.h` defines (`WIFI_SSID`, `WIFI_PASSWORD`).
- `.github/workflows/build.yml`: Fixed `python-level` typo to `python-version`; corrected directory check list to match actual repo structure; added key deliverable file existence check.
- `CONTRIBUTING.md`: Fixed stale directory references (`architecture/`, `logs/`) to actual directories (`docs/`, `demo/`).

---

## [1.1.0] - 2026-07-05

### Added
- Refactored firmware into clean, modular C++ directories (`include/` and `src/`).
- Added Device Health Score computation (0-100%) dynamically based on sensor thresholds.
- Added non-volatile memory (NVS) recovery with ESP32 `Preferences` to safeguard state across unexpected reboots or power outages.
- Enhanced safety pre-checks before executing mechanical regeneration (flows, pressures, battery constraints).
- Implemented audible alarms using buzzer frequency patterns for system status warnings.

## [1.0.0] - 2026-07-03

### Added
- Initial working prototype design for ESP32.
- Integrated basic Blynk IoT dashboard monitoring flow rate, TDS, salt, and pressure.
- Set up Wokwi simulation circuit layout.
