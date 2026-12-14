# SDK-Auswahl; SDK-Lizenzannahme gilt ausschließlich für diesen Build.
let
  pkgs = import <nixpkgs> { config = { allowUnfree = true; android_sdk.accept_license = true; }; };
in (pkgs.androidenv.composeAndroidPackages {
  buildToolsVersions = [ "35.0.0" ];
  platformVersions = [ "36" ];
  includeEmulator = false;
  includeSystemImages = false;
  cmakeVersions = [];
  includeNDK = false;
}).androidsdk
