# Neon City

A compact 3D open-city action game built with C++ and raylib 5.5.

## Windows release

Download the latest Windows x64 executable from the [GitHub Releases](https://github.com/siddop422/RANDOM/releases) page. The release includes `NeonCity.exe` and a portable ZIP.

## Controls

- Mouse: rotate the third-person camera
- Left mouse button: fire
- Right mouse button: aim / zoom
- WASD: move
- Shift: sprint (uses stamina)
- E: enter / exit a car
- A / D: move sideways on foot or steer in a car
- Arrow keys: rotate the camera
- Space: brake while driving; also fires while on foot
- 1 / 2 / 3: select pistol, SMG, or shotgun
- R: reload
- B: buy ammunition at the safehouse
- H: buy a medkit at the safehouse
- J: restore armor at the safehouse
- K: repair the current vehicle at the safehouse
- U: refuel the current vehicle at the safehouse
- [ / ]: decrease / increase mouse sensitivity
- M: toggle minimap
- F3: toggle FPS counter
- F5: save
- F9: load
- Escape: release / recapture the mouse

## Gameplay systems

- Third-person mouse-look camera, centered crosshair, zoom aiming, and 3D crosshair-aligned hitscan fire.
- Bullets are blocked by building walls; the crosshair highlights visible pedestrian targets.
- Three weapons with individual magazine sizes, reload times, and reserve ammunition.
- Sprint stamina, regenerating armor, health progression, XP, and level rewards.
- A safehouse shop for ammo, healing, armor, vehicle repair, and fuel.
- Vehicle fuel, engine condition, collisions, and visible damage.
- Police pursuit, wanted levels, traffic, pedestrians with varied walking paths, story missions, and save files.
- Adjustable mouse sensitivity, minimap toggle, FPS display, and camera collision handling.
- Distant pedestrians are simulated less frequently to reduce CPU load.

## Build from source

```sh
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build --config Release
```

CMake downloads raylib 5.5 through FetchContent when it is not already installed.
