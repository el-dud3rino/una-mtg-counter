#!/bin/sh
# Builds and runs the unit tests in Docker (gcc:13), with the una-sdk clone
# beside this repository.
set -e
here=$(cd "$(dirname "$0")/.." && pwd)
sdk=$(cd "$here/../una-sdk" && pwd)
MSYS_NO_PATHCONV=1 docker run --rm \
    -v "$sdk:/work/una-sdk:ro" -v "$here:/work/app:ro" -e UNA_SDK=/work/una-sdk \
    -v una-mana-tests:/build gcc:13 sh -c "
        (command -v cmake >/dev/null || (apt-get update -qq && apt-get install -y -qq cmake >/dev/null)) &&
        cmake -S /work/app/Tests -B /build -DCMAKE_BUILD_TYPE=Debug >/dev/null &&
        cmake --build /build -j8 2>&1 | grep -E 'error|warning' ;
        /build/app-tests"
