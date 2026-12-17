#!/bin/bash
set -eu
cd "$(dirname "$0")"
mkdir -p .build
xcrun swiftc -module-cache-path .build/modules Sources/Model.swift Tests/main.swift -o .build/tests
.build/tests
