# Radar native module

A GPL-2.0 port of `apps/radar/radar.c`, using the existing ABI2 native loader.
The geometry and Wi-Fi FTM map remain in the module. The OS owns ranging,
persistent policy and display access; the module receives bounded copies.

Build with the standard Xtensa GCC and the App Manager API directory:

```sh
python3 build.py --cc /path/to/xtensa-esp32s3-elf-gcc --api-dir ../.. --output OUT
```

Output is an unsigned ELF and manifest for the existing P-256 package workflow.
No channel or signing key is embedded. Only `badge_app_get_api` is imported.
Always on continues even if Radar is removed; choose Only in Radar to stop it
outside the app. Updates and removal preserve that independent preference.
The original source is from prepared Clock base `b4e72a1` and retains its credit.
