#!/bin/sh
# Builds Output/ManaLife_<version>.uapp in Docker, with the una-sdk clone that
# sits beside this repository. Usage: Tools/build-uapp.sh [version]
set -e
here=$(cd "$(dirname "$0")/.." && pwd)
sdk=$(cd "$here/../una-sdk" && pwd)
version=${1:-1.0.0}
docker image inspect una-uapp-build >/dev/null 2>&1 \
    || docker build -t una-uapp-build -f "$here/Tools/docker/Dockerfile.uapp" "$here/Tools/docker"
MSYS_NO_PATHCONV=1 docker run --rm \
    -v "$sdk:/work/una-sdk:ro" -v "$here:/work/app" -e UNA_SDK=/work/una-sdk \
    una-uapp-build sh -c "
        cmake -G Ninja -S /work/app/Software/Apps/ManaLife-CMake -B /tmp/build -DBUILD_VERSION=$version >/dev/null &&
        cmake --build /tmp/build"
