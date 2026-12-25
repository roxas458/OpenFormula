# OpenFormula

![Version](https://img.shields.io/badge/version-0.3.0--alpha-red)
![License](https://img.shields.io/badge/license-MIT-blue)
![WebGL](https://img.shields.io/badge/renderer-WebGL%202.0-orange)

An independent, browser-based Formula racing game with a custom WebGL 2.0 renderer.

**[Play OpenFormula](https://openformula-5f8r.onrender.com)**

## Features

- 22 drivers, 11 teams and four circuits inspired by the 2026 season.
- First-person racing, AI opponents and championships.
- Local two-player and online multiplayer.
- WebSocket rooms and session reconnection.
- Experimental tyre temperature, wear, suspension and component damage simulation.

## Getting started

Open the hosted game in a WebGL 2.0 capable browser. For local development, serve the repository directory using a static HTTP server, for example:

```sh
python -m http.server 8080
```

Open http://localhost:8080. The browser currently uses the hosted multiplayer endpoint.

To run the multiplayer server locally (Node.js 22 recommended):

```sh
npm install
npm start
```

To connect the client to a local server, change its WebSocket endpoint in index.html to ws://localhost:3000.

## Tests

```sh
npm install
node --test test/multiplayer.test.js
```

## Development status

0.3.0 Alpha is under active development. Vehicle physics and multiplayer are experimental; browser gameplay validation is ongoing.

See [CHANGELOG.md](CHANGELOG.md) and [CONTRIBUTING.md](CONTRIBUTING.md).

## License

Original project code is available under the [MIT License](LICENSE), to the extent the contributors have rights to license it. Third-party assets, trademarks and names are not covered by this grant. This is an unofficial fan project, not affiliated with or endorsed by Formula 1, the FIA or any racing team.
