# OpenFormula

![Version](https://img.shields.io/badge/version-0.3.0--alpha-red)
![License](https://img.shields.io/badge/license-MIT-blue)
![C++](https://img.shields.io/badge/C%2B%2B-20-blue)
![Native build](https://github.com/roxas458/OpenFormula/actions/workflows/native.yml/badge.svg)

An independent, open-source Formula racing simulator in active development, with a playable WebGL 2.0 edition and a standalone native engine built with C++20, SDL3 and bgfx.

**[Play the web edition](https://openformula-5f8r.onrender.com)** · **[Windows build status](https://github.com/roxas458/OpenFormula/actions/workflows/native.yml)**

## Editions

| | Web | Native |
|---|---|---|
| Runtime | JavaScript / WebGL 2.0 | C++20 / SDL3 / bgfx |
| Platform | Web browser | Windows x64 (initial target) |
| Status | Playable alpha | Experimental native driving prototype |
| Multiplayer | Local split-screen and online | Planned |

The native client is designed to run without Chromium, Electron, WebView2 or a browser.

## Web edition features

- 22 drivers, 11 teams and ten circuits inspired by Formula racing.
- Monza, Red Bull Ring, Spa, Las Vegas, Monaco, Silverstone, Suzuka, Interlagos, Bahrain and Yas Marina.
- AI opponents, championships, cockpit cameras and race timing.
- Experimental hybrid powertrain, tyre wear, suspension, damage and dynamic weather.
- Pit stops, race control and strategy.
- Local two-player and online WebSocket multiplayer with session reconnection.

Circuit layouts and physics are approximate and remain under development.

## Native engine

The initial Windows prototype includes SDL3 window management, a bgfx Direct3D 11 rendering path, CMake shader compilation, camera and mesh code, sampled road geometry for all ten circuits and a simplified car mesh. The native driving prototype adds a 120 Hz fixed-step simulation derived from the web physics, hybrid engine and eight-speed gearbox, dry tyre grip, load transfer, suspension, track-boundary collisions, keyboard/gamepad input and a chase camera. Windows compilation and visual validation are ongoing; race opponents, full race rules, track surroundings, weather, online play and web feature parity are not yet implemented.

### Build on Windows

Install Git, CMake 3.22+ and Visual Studio with Desktop development with C++ and a Windows SDK. CMake downloads SDL3 and bgfx dependencies.

```sh
cmake -S native -B build/native -A x64
cmake --build build/native --config Release --parallel
cmake --install build/native --config Release --prefix dist/native
```

Once a build succeeds, run OpenFormula.exe from dist/native with its shaders directory. Successful CI builds publish a Windows x64 artifact.

### Native prototype controls

| Action | Keyboard | Gamepad |
|---|---|---|
| Accelerate / brake (hold brake at rest for reverse) | W / S or up/down arrows | RT / LT |
| Steer | A / D or left/right arrows | Left stick |
| ERS boost | Left Shift | South face button |
| Shift down/up (manual) | Q / E | LB / RB |
| Toggle manual gearbox | M | |
| Change camera | C | |
| Switch circuit / reset / quit | Tab / R / Esc | |

The current dry-weather model uses the road edges as collision boundaries until runoff and walls are migrated. It retains the original ten centreline datasets. The simplified bolid mesh is not the final model.
For a brief graphics/physics startup check on a Windows PC with Direct3D 11, run `OpenFormula.exe --smoke-test`.

### Headless native tests

```sh
cmake -S native -B build/physics -DOPENFORMULA_BUILD_CLIENT=OFF
cmake --build build/physics --config Release
ctest --test-dir build/physics -C Release --output-on-failure
```

These tests require no GPU, SDL or bgfx and cover all imported circuits, steering, braking, gearbox, hybrid energy, tyre state, boundary impacts and fixed-step simulation.

## Repository layout

```text
OpenFormula/
  index.html          Web client
  server.js           WebSocket multiplayer server
  native/
    CMakeLists.txt    Native build configuration
    src/              Native runtime, scene and circuit data
    shaders/          Native shader sources
  test/               Web and multiplayer regression tests
  .github/workflows/  CI pipelines
```

## Web development

```sh
python -m http.server 8080
```

Open http://localhost:8080. The browser uses the hosted multiplayer endpoint by default.

To run the multiplayer server locally (Node.js 22 recommended):

```sh
npm install
npm start
```

Change the WebSocket endpoint in index.html to ws://localhost:3000 for local testing.

## Tests

```sh
npm install
node --test test/*.test.js
```

## Roadmap

- Native rendering and circuit environment migration.
- Vehicle models, input, physics and race simulation.
- Native UI, audio, AI and multiplayer.
- Cross-platform builds and performance validation.

See [CHANGELOG.md](CHANGELOG.md) and [CONTRIBUTING.md](CONTRIBUTING.md).

## License

Original project code is available under the [MIT License](LICENSE), to the extent contributors have rights to license it. Third-party dependencies retain their respective licenses. Third-party assets, trademarks and names are not covered by this grant. This is an unofficial fan project, not affiliated with or endorsed by Formula 1, the FIA or any racing team.
