# Publishing

The module publishes exactly what a real device publishes. It must stay consistent with [Reported Data](https://github.com/diogocerqueiralima/vehicle-tracker-firmware/blob/main/docs/data/overview.md) and [Position Data](https://github.com/diogocerqueiralima/vehicle-tracker-firmware/blob/main/docs/data/position-data.md).

## Topic

The simulated device publishes its position to:

```
/devices/{device_id}/data/position
```

`{device_id}` is the id of the simulated device. The topic is set with `MQTT_TOPIC`. See [Configuration](configuration.md).

## Data format

Reports are serialized in Protocol Buffers, as on a real device. The attributes are the ones in [Position Data](https://github.com/diogocerqueiralima/vehicle-tracker-firmware/blob/main/docs/data/position-data.md): `latitude`, `longitude`, `altitude`, `speed` (knots), `heading`, `satellite_count`, `hdop`, `vdop`, `pdop`, `fix_type` and `timestamp`. The values follow the NMEA fields in [NMEA Sentences](https://github.com/diogocerqueiralima/vehicle-tracker-firmware/blob/main/docs/nmea/sentences.md).

## Metadata

Each report carries the metadata described in [Reported Data](https://github.com/diogocerqueiralima/vehicle-tracker-firmware/blob/main/docs/data/overview.md#metadata):

| Attribute | How the module sets it |
|---|---|
| `timestamp` | Milliseconds since the epoch. It is the simulated clock, so it advances by the reporting interval between two reports. |
