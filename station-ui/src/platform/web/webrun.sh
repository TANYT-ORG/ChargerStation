#!/usr/bin/env bash

./build.sh
pushd ../../..
python3 -m http.server
popd
