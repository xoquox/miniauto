#!/usr/bin/env bash
set -euo pipefail
cd "$(dirname "$0")/.."
: "${ANDROID_HOME:?ANDROID_HOME auf das verwendete Android-SDK setzen}"
mkdir -p .build/tests
kotlinc android/app/src/main/java/de/xoquox/miniauto/VehicleApi.kt \
  android/app/src/main/java/de/xoquox/miniauto/RadioUpload.kt \
  android/app/src/main/java/de/xoquox/miniauto/DigestAuth.kt tests/VehicleAddressTest.kt \
  -classpath "$ANDROID_HOME/platforms/android-36/android.jar" -include-runtime -d .build/tests/vehicle-api.jar
java -cp ".build/tests/vehicle-api.jar:$ANDROID_HOME/platforms/android-36/android.jar" VehicleAddressTestKt
kotlinc android/app/src/main/java/de/xoquox/miniauto/DigestAuth.kt tests/DigestAuthTest.kt tests/DigestAuthClient.kt \
  -include-runtime -d .build/tests/digest-auth.jar
java -cp .build/tests/digest-auth.jar DigestAuthTestKt
