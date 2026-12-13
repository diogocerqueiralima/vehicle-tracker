# Configuration

The module is configured through environment variables, like the ingestion service. The names below for the broker settings are the same ones the ingestion service uses.

## Broker

| Variable | Description |
|---|---|
| `MQTT_URL` | URL of the MQTT broker. |
| `MQTT_CERTIFICATE_PATH` | Path to the client certificate (PKCS12). |
| `MQTT_CERTIFICATE_PASSWORD` | Password of the client certificate. |

## Simulated device

The module simulates a single device.

| Variable | Description |
|---|---|
| `INGESTION_DEVICE_ID` | Id of the simulated device. It is used in the topic the module publishes to. See [Publishing](publishing.md). |

## Mode and frequency

| Variable | Description | Default |
|---|---|---|
| `INGESTION_MODE` | `replay` or `route`, in lower or upper case. It sets the `ingestion.mode` property. Any other value stops the module at startup. See [Modes](modes.md). | `replay` |
| `INGESTION_REPORT_INTERVAL_SECONDS` | Interval between two reports. | `30` |
| `INGESTION_MAX_REPORTS` | Number of reports before the module stops. Empty means no limit. | empty |

The default interval matches the default reporting interval of a moving device. See [Position Data](../../../vehicle-tracker-embedded/docs/data/position-data.md#position-data-reporting-frequency).

## Replay mode

| Variable | Description | Default |
|---|---|---|
| `INGESTION_REPLAY_FILE` | Path to the file with the positions to publish. It sets the `ingestion.replay.file` property. Required in replay mode. See [Modes](modes.md). | none |
| `INGESTION_LOOP` | `true` to start again after the last position, `false` to stop. | `false` |

## Route mode

| Variable | Description | Default |
|---|---|---|
| `INGESTION_ROUTE_FILE` | Path to the file with the ordered waypoints. | none |
| `INGESTION_LOOP` | `true` to start again after the last waypoint, `false` to stop. Same variable as in replay mode. | `false` |

The speed and the events are not environment variables. They are defined in the route file, so each part of the route can be different:

- **Speed**: every waypoint except the first has a `speed_knots`, which is the speed on the segment from the previous waypoint to that one. It is required.
- **Events**: the route file can contain the events `stop`, `no_fix` and `silence`. The fields of an event are listed in [Event fields](modes.md#event-fields).

See [Modes](modes.md#route-events).
