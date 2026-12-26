# Changelog

## 0.3.0 Alpha — In development

- Renamed Five Lights to OpenFormula.
- Experimental thermal tyre and brake models.
- Independent wheel suspension state, wear and temperature.
- Expanded multiplayer vehicle snapshots.

### Native vehicle physics & driving mechanics

- Port dry single-player longitudinal and yaw dynamics, hybrid powertrain, automatic/manual eight-speed gearbox, tyres and suspension from the web prototype.
- Run physics at 120 Hz, interpolate the rendered vehicle, follow it with chase/cockpit cameras, and accept keyboard and gamepad input.
- Constrain the vehicle to the existing ten circuit road ribbons; add edge markers, telemetry and headless regression tests.
- Resolve the bgfx shader include from the fetched dependency and pin the wrapper revision.
- Web gameplay and multiplayer sources remain unchanged. Native Windows build and GPU validation are tracked separately.

## 0.2.0 — Previous development milestone

- Standalone WebSocket multiplayer and room codes.
- Session reconnection and vehicle replication.
- Initial damage and tyre wear models.
- Two-client network regression test.
