#!/bin/sh
# strip.sh supersampling : three 512x1024 panels, light gutters at x 512-515 and 1028-1031
cd "$(dirname "$0")"; for i in 1 2 3; do ./go.sh $i 512 1024 ${1:-3} p$i || exit 1; done; ./join.sh
