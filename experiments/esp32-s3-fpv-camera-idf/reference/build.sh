#!/usr/bin/env bash
set -eo pipefail
umask 077
cd "$(dirname "$0")/.."
source scripts/use-local-idf.sh
cd reference
if (( $# == 0 )); then set -- ap http camera; fi
for stage in "$@"; do
    case "$stage" in
        ap) number=1 ;;
        http) number=2 ;;
        camera) number=3 ;;
        fixed) number=4 ;;
        clock) number=5 ;;
        *) exit 2 ;;
    esac
    out=build
    if [[ "$stage" == clock ]]; then out=build-clock; fi
    idf.py -B "$out" -DSDKCONFIG="$PWD/$out/sdkconfig.ref" -DREFERENCE_STAGE="$number" build
    python verify.py "$stage"
    if [[ "$out" != "build-$stage" ]]; then
        mkdir -p "build-$stage"
        (cd "$out" && cp --parents bootloader/bootloader.bin partition_table/partition-table.bin ota_data_initial.bin rover_reference.{bin,elf} flash_args "../build-$stage/")
    fi
    sha256sum "build-$stage/rover_reference.bin"
done
