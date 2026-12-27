#!/bin/sh
# go.sh scene width height ss out
gcc -O3 -march=native -ffast-math -fopenmp main.c -o rm -lm 2>&1 | grep -i "error" ; ./rm $1 $2 $3 $4 $5.ppm && convert $5.ppm $5.png && rm -f $5.ppm
