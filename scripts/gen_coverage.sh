#!/bin/bash
set -e

BUILD_DIR="build"

mkdir -p $BUILD_DIR
cd $BUILD_DIR

echo '== Running tests =='
ctest

echo '== Generating coverage =='
gcovr -r .. --txt -o coverage.txt
gcovr -r .. --xml -o coverage.xml
gcovr -r .. --html --html-details -o coverage.html

echo '== Generating badge =='
gcovr --json-summary coverage_summary.json -r .. --print-summary
gcovr --badge coverage_badge.svg --json-summary coverage_summary.json

echo '== Coverage complete =='
