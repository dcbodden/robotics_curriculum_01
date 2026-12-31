# Source from this experiment directory in Bash.
# Reuse the pinned native tool environment, never the S3 firmware sources.
export IDF_PATH="$HOME/.platformio/packages/framework-espidf"
export IDF_TOOLS_PATH="$(realpath ../esp32-s3-fpv-camera-idf/.tools)"
export IDF_PYTHON_ENV_PATH="$(realpath ../esp32-s3-fpv-camera-idf/.venv)"
export ESP_ROM_ELF_DIR="$HOME/.platformio/packages/tool-esp-rom-elfs"
export PATH="$IDF_PYTHON_ENV_PATH/bin:$IDF_PATH/tools:$HOME/.platformio/packages/toolchain-xtensa-esp-elf/bin:$HOME/.platformio/packages/tool-cmake/bin:$HOME/.platformio/packages/tool-ninja:$PATH"
