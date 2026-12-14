#!/usr/bin/env bash
set -euo pipefail
cd "$(dirname "$0")/.."
mkdir -p .build/tests
python3 -m unittest discover -s tests -p 'test_*.py' -v
g++ -std=c++17 -Wall -Wextra -Werror -pedantic -I. tests/kg_protocol_test.cpp -o .build/tests/kg_protocol_test
.build/tests/kg_protocol_test
g++ -std=c++17 -Wall -Wextra -Werror -pedantic -I. tests/ignition_policy_test.cpp -o .build/tests/ignition_policy_test
.build/tests/ignition_policy_test
g++ -std=c++17 -Wall -Wextra -Werror -pedantic -I. tests/range_model_test.cpp -o .build/tests/range_model_test
.build/tests/range_model_test
g++ -std=c++17 -Wall -Wextra -Werror -pedantic -I. tests/trip_computer_test.cpp -o .build/tests/trip_computer_test
.build/tests/trip_computer_test
kotlinc android/app/src/main/java/de/xoquox/miniauto/DriveModel.kt tests/DriveModelTest.kt -include-runtime -d .build/tests/drive-tests.jar
java -jar .build/tests/drive-tests.jar
