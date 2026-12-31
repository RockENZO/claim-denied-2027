#!/bin/bash
set -eu
cd "$(dirname "$0")"
mkdir -p .build
clang++ -O2 -std=c++17 Tests/golf.cpp -o .build/golf
.build/golf
clang++ -O2 -std=c++17 Tests/roof.cpp -o .build/check
.build/check
clang++ -O2 -std=c++17 Tests/duel.cpp -o .build/duel
.build/duel
clang++ -O2 -std=c++17 Tests/canyon.cpp -o .build/canyon
.build/canyon
clang++ -O2 -std=c++17 Tests/tow.cpp -o .build/tow
.build/tow
clang++ -O2 -std=c++17 Tests/career.cpp -o .build/career
.build/career

clang++ -O2 -std=c++17 Tests/motion.cpp -o .build/motion
.build/motion

clang++ -O2 -std=c++17 Tests/bumper.cpp -o .build/bumper
.build/bumper

clang++ -O2 -std=c++17 Tests/face.cpp -o .build/face
.build/face

clang++ -O2 -std=c++17 Tests/performer.cpp -o .build/performer
.build/performer

clang++ -O2 -std=c++17 Tests/stature.cpp -o .build/stature
.build/stature

clang++ -O2 -std=c++17 Tests/ride.cpp -o .build/ride
.build/ride

clang++ -O2 -std=c++17 Tests/commentary.cpp -o .build/commentary
.build/commentary

clang++ -O2 -std=c++17 Tests/rest.cpp -o .build/rest
.build/rest

clang++ -O2 -std=c++17 Tests/gait.cpp -o .build/gait
.build/gait

clang++ -O2 -std=c++17 Tests/schedule.cpp -o .build/schedule
.build/schedule

clang++ -O2 -std=c++17 Tests/passers.cpp -o .build/passers
.build/passers

clang++ -O2 -std=c++17 Tests/kickoff.cpp -o .build/kickoff
.build/kickoff

clang++ -O2 -std=c++17 Tests/sidestep.cpp -o .build/sidestep
.build/sidestep

clang++ -O2 -std=c++17 Tests/bridge.cpp -o .build/bridge
.build/bridge
