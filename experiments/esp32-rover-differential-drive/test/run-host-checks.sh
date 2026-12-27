#!/usr/bin/env bash
set -euo pipefail
script_dir="$(cd -- "$(dirname -- "${BASH_SOURCE[0]}")" && pwd)"
project_dir="$(cd -- "${script_dir}/.." && pwd)"
check_dir="$(mktemp -d)"
trap 'rm -rf -- "${check_dir:?}"' EXIT
g++ -std=c++11 -Wall -Wextra -Werror -I"${project_dir}/main" \
    "${script_dir}/test_rover.cpp" -o "${check_dir}/rover-check"
"${check_dir}/rover-check"

g++ -std=c++11 -Wall -Wextra -Werror -I"${project_dir}/test/fakes" -I"${project_dir}/main" \
    "${script_dir}/test_actuator_output.cpp" "${project_dir}/main/actuator_output.cpp" \
    -o "${check_dir}/actuator-check"
"${check_dir}/actuator-check"
