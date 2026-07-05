# Contributing to Smart Water Softener IoT Controller MVP

Thank you for your interest in contributing! We welcome contributions from developers, hobbyists, and engineers to make water softeners smarter and safer.

## Code of Conduct

Please maintain a respectful, inclusive, and professional environment when collaborating.

## How Can I Contribute?

### 1. Reporting Bugs
- Search existing issues or discussion threads before opening a new bug report.
- Describe the bug clearly: steps to reproduce, expected behavior, and actual behavior.
- Include logs from the `logs/` directory or serial monitor captures.

### 2. Suggesting Enhancements
- Clearly explain how the feature works and why it would be valuable.
- Keep in mind our "safety-first" design philosophy: any remote command must undergo rigorous safety checks (e.g., pressure, salt, power source validations).

### 3. Pull Requests
- Fork the repository and create your branch from `main`.
- Write clean, modular C++ code (following the `include/` and `src/` split).
- Update the documentation (specifically `README.md` and `docs/`) if your changes introduce new virtual pins, hardware configurations, or operating states.
- Ensure your changes do not break the existing Wokwi simulation connections.

## Directory Structure Guidelines

- **`firmware/include/`**: Put all public headers and class declarations here.
- **`firmware/src/`**: Put all C++ class implementations here.
- **`docs/`**: Put updated architecture diagrams and regenerated `Report.pdf` here. Use vector graphics or high-resolution PNGs (300 DPI minimum).
- **`demo/`**: Keep `Demo_Steps.md` updated to reflect any new test scenarios or simulation changes.

Thank you for building with Ecowell!
