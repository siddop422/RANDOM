# Neon City

A small 3D open-world city game built with C++ and raylib 5.5.

## Windows build

A Windows x64 executable is published automatically as a GitHub Release when the `main` branch is updated. The release includes `NeonCity.exe` and a ZIP containing the executable and this readme.

## Controls

- WASD: move / drive
- Arrow keys: look
- E: enter / exit a car
- Space: shoot
- 1–3: select weapon
- B: buy at the safehouse
- F5: save
- F9: load

## Build from source

```sh
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build --config Release
```

The build downloads raylib 5.5 through CMake FetchContent.
