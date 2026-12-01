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

## Location Data Handling

For the location data format, see [location-data.md](../../vehicle-tracker-embedded/docs/data/location-data.md) in the embedded docs.

The devices report their location data in a Protobuf format over MQTT with mTLS for secure communication.
The backend receives this data through the Ingestion Service and publishes it to the Location Processor through Kafka.
The Location Processor processes the location data and publishes it to the Location Inserter, which inserts the processed data into the database.

```mermaid
flowchart LR
    D[Vehicle Device] -->|Protobuf location<br/>MQTT over mTLS| I[Ingestion Service]
    IS[Identity Service<br/>CA certificate] -.->|validates device certificate| I
    I -->|LocationEvent| LP[Location Processor]
    LP -->|Processed location| LI[Location Inserter]
```

### Topics

The backend uses the following Kafka topics for location data processing.


| Topic                        | Producer           | Consumer           | Description                                                                                                                                                             |
|------------------------------|--------------------|--------------------|-------------------------------------------------------------------------------------------------------------------------------------------------------------------------|
| devices/{deviceId}/locations | Device             | Ingestion Service  | The device publishes its location data to this topic.                                                                                                                   |
| vehicle_tracker.locations    | Ingestion Service  | Location Processor | The Ingestion Service publishes the location data to this topic for processing.                                                                                         |
| vehicle_tracker.quality      | Location Processor | Location Inserter  | A 0 to 100 quality score per position.                                                                                  |
| vehicle_tracker.position     | Location Processor | Location Inserter  | One event per position. Carries latitude and longitude (signed decimal degrees), speed, heading, and altitude when the fix has it (nullable, since 2D fixes have none). |
| vehicle_tracker.trips        | Location Processor | Location Inserter  | Journey events for each trip.                                                                                                                                           |

#### vehicle_tracker.position

One event per position. Published by the Location Processor.

| Field | Type | Description |
|---|---|---|
| `latitude` | double | Signed decimal degrees. |
| `longitude` | double | Signed decimal degrees. |
| `altitude` | double, nullable | Altitude in metres. Null for 2D fixes. |
| `speed` | double | Speed in m/s. |
| `heading` | double | Course in degrees. |

#### vehicle_tracker.quality

One event per position. Published by the Location Processor.

| Field | Type | Description |
|---|---|---|
| `score` | integer | Quality score from 0 to 100. |

#### vehicle_tracker.trips

Journey events. Published by the Location Processor.

| Field | Type | Description |
|---|---|---|
| `journey_id` | UUIDv7 | Id of the journey. |
| `start_event_id` | UUIDv7 | Event id of the first position of the journey. |
| `end_event_id` | UUIDv7 | Event id of the last position of the journey. |
| `status` | enum | `OPEN` or `CLOSED`. |

Positions of a journey can be retrieved by their event ids, since UUIDv7 values are ordered by time.

## Open points

- Retention period of the raw location messages.