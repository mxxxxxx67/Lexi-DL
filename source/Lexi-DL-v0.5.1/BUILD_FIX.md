# Hunspell linker fix

CMake now chooses configuration-specific Hunspell libraries under vcpkg's lib and debug/lib directories. Both variants must be installed. Delete the old build-native directory before configuring. Windows build not verified. No changes to gameplay features or client fingerprint.
