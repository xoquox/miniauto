# ESP-IDF liefert generische Linux-Toolchains. Isolierte FHS-Umgebung für NixOS.
{ pkgs ? import <nixpkgs> {} }:
pkgs.buildFHSEnv {
  name = "mini-auto-firmware-env";
  targetPkgs = p: [ p.python313 p.cmake p.ninja p.gnumake p.git p.gcc
    p.zlib p.libffi p.openssl p.stdenv.cc.cc.lib ];
  runScript = "bash";
}
