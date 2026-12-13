# Configuration

The module is configured through environment variables, like the ingestion service. The names below for the broker settings are the same ones the ingestion service uses, except `MQTT_CLIENT_ID`, which only this module has. `MQTT_TOPIC` is the topic to publish to here, and the topic to subscribe to in the ingestion service.

## Broker

| Variable | Description |
|---|---|
| `MQTT_URL` | URL of the MQTT broker, such as `tcp://localhost:1883` or `ssl://localhost:8883`. |
| `MQTT_CLIENT_ID` | Id of the module on the broker. Required. It must be unique, since the broker disconnects the client already using it. |
| `MQTT_TOPIC` | Topic to publish to, such as `/devices/{device_id}/data/position`. Required. |
| `MQTT_CERTIFICATE_PATH` | Path to the client certificate (PKCS12, without password). Required for `ssl://` URLs. |

## Simulated device

The module simulates a single device, identified by the topic in `MQTT_TOPIC`. Over `ssl://`, the broker takes the common name (CN) of the client certificate as the username and only allows the topic of that device, so the id in the topic must be the CN.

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
