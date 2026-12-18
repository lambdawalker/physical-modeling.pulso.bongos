#!/usr/bin/env bash
set -eu
cd "$(dirname "$0")/.."
exec Source/vendor/pulso/common/tools/build/all.sh Dueto music.dueto.bongos
