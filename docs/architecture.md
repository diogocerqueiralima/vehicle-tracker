# Backend architecture

This document describes the architecture of the backend system for the vehicle tracker application.
The backend is responsible for receiving, processing, and storing data from the vehicle tracker devices, as well as providing APIs for clients to access this data.

## Processing Flow

1. **Data Ingestion**: Vehicle tracker devices send data to the backend via a secure communication channel.
2. **Data Processing**: The backend processes the incoming data, performing validation, transformation, and enrichment as needed.
3. **Data Storage**: Processed data is stored in a database for future retrieval and analysis.
4. **API Exposure**: The backend exposes RESTful APIs that allow clients to query and interact with the stored data.

## Dead-letter handling

Every message the Ingestion Service cannot decode is published to `vehicle_tracker.dlq` with these fields:

- `type`: the message type, if it can be determined
- `data`: the raw payload
- `deviceId`: the device the message came from
- `timestamp`: when the message was received

## Device data pattern

This pattern applies to all data published by a device:

- The Kafka key of every event is the `deviceId`. Kafka keeps the order of events within a partition, and events with the same key always go to the same partition. Keying by `deviceId` therefore keeps each device's events in the order they were produced.
- The `eventId` (UUIDv7) is sent in a Kafka header. It correlates all the messages of the same event across the different topics.

## Position Data Handling

For the position data format, see [position-data.md](https://github.com/diogocerqueiralima/vehicle-tracker-firmware/blob/main/docs/data/position-data.md) in the embedded docs.

The devices report their position data in a Protobuf format over MQTT with mTLS for secure communication.
The backend receives this data through the Ingestion Service and publishes it to the Position Processor through Kafka.
The Position Processor processes the position data and publishes it to the Position Inserter, which inserts the processed data into the database.

```mermaid
flowchart LR
    D[Vehicle Device] -->|Protobuf position<br/>MQTT over mTLS| I[Ingestion Service]
    IS[Identity Service<br/>CA certificate] -.->|validates device certificate| I
    I -->|PositionEvent| LP[Position Processor]
    LP -->|Processed position| LI[Position Inserter]
```

### Topics

The backend uses the following Kafka topics for position data processing.


| Topic                               | Producer           | Consumer           | Description                                                                                                                                                             |
|-------------------------------------|--------------------|--------------------|-------------------------------------------------------------------------------------------------------------------------------------------------------------------------|
| /devices/{deviceId}/data/position   | Device             | Ingestion Service  | The device publishes its position data to this topic.                                                                                                                   |
| vehicle_tracker.raw_positions       | Ingestion Service  | Position Processor | The Ingestion Service publishes the position data to this topic for processing.                                                                                         |
| vehicle_tracker.quality             | Position Processor | Position Inserter  | A 0 to 100 quality score per position.                                                                                                                                  |
| vehicle_tracker.processed_positions | Position Processor | Position Inserter  | One event per position. Carries latitude and longitude (signed decimal degrees), speed, heading, and altitude when the fix has it (nullable, since 2D fixes have none). |
| vehicle_tracker.trips               | Position Processor | Position Inserter  | Journey events for each trip.                                                                                                                                           |

#### vehicle_tracker.processed_positions

One event per position. Published by the Position Processor.

| Field | Type | Description |
|---|---|---|
| `latitude` | double | Signed decimal degrees. |
| `longitude` | double | Signed decimal degrees. |
| `altitude` | double, nullable | Altitude in metres. Null for 2D fixes. |
| `speed` | double | Speed in m/s. |
| `heading` | double | Course in degrees. |

#### vehicle_tracker.quality

One event per position. Published by the Position Processor.

| Field | Type | Description |
|---|---|---|
| `score` | integer | Quality score from 0 to 100. |

#### vehicle_tracker.trips

Journey events. Published by the Position Processor.

| Field | Type | Description |
|---|---|---|
| `journey_id` | UUIDv7 | Id of the journey. |
| `start_event_id` | UUIDv7 | Event id of the first position of the journey. |
| `end_event_id` | UUIDv7 | Event id of the last position of the journey. |
| `status` | enum | `OPEN` or `CLOSED`. |

Positions of a journey can be retrieved by their event ids, since UUIDv7 values are ordered by time.

## Open points

- Retention period of the raw position messages.