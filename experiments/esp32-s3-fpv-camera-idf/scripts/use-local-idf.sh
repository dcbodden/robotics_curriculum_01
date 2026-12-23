# Source from the experiment directory in Bash after creating .venv.
# Only the SDK, compiler and host tools are reused from the package cache.
export IDF_PATH="$HOME/.platformio/packages/framework-espidf"
export IDF_TOOLS_PATH="$PWD/.tools"
export IDF_PYTHON_ENV_PATH="$PWD/.venv"
export ESP_ROM_ELF_DIR="$HOME/.platformio/packages/tool-esp-rom-elfs"
export PATH="$IDF_PYTHON_ENV_PATH/bin:$IDF_PATH/tools:$HOME/.platformio/packages/toolchain-xtensa-esp-elf/bin:$HOME/.platformio/packages/tool-cmake/bin:$HOME/.platformio/packages/tool-ninja:$PATH"
