#!/usr/bin/env bash

./build-rel.sh
pushd ../../..
python3 -m http.server
popd
