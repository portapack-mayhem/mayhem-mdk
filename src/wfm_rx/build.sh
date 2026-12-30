#!/bin/bash
APP_NAME="$(basename "$PWD")"
docker run --rm -v "$PWD":"/work/$APP_NAME" -v "$PWD/../common/":"/work/$APP_NAME/common/" -w "/work/$APP_NAME" arm-docker-build bash -c "cmake -DCMAKE_TOOLCHAIN_FILE=common/config/arm-none-eabi-toolchain.cmake -B build -S."
docker run --rm -v "$PWD":"/work/$APP_NAME" -v "$PWD/../common/":"/work/$APP_NAME/common/" -w "/work/$APP_NAME" arm-docker-build bash -c "make -C build clean"
docker run --rm -v "$PWD":"/work/$APP_NAME" -v "$PWD/../common/":"/work/$APP_NAME/common/" -w "/work/$APP_NAME" arm-docker-build bash -c "make -C build -j3"
