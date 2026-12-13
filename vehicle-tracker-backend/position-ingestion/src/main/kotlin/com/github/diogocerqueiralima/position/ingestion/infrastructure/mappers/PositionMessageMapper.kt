package com.github.diogocerqueiralima.position.ingestion.infrastructure.mappers

import com.github.diogocerqueiralima.position.ingestion.domain.model.FixType
import com.github.diogocerqueiralima.position.ingestion.domain.model.Position
import java.time.Instant
import com.github.diogocerqueiralima.schema.proto.FixType as FixTypeMessage
import com.github.diogocerqueiralima.schema.proto.Position as PositionMessage

/**
 * This object is responsible for mapping a position to the protobuf message a device publishes.
 */
object PositionMessageMapper {

    /**
     * Converts a [Position] to the message to publish.
     *
     * @param position the position
     * @param timestamp the time of the position
     * @return the protobuf message
     */
    fun toMessage(position: Position, timestamp: Instant): PositionMessage =
        PositionMessage.newBuilder()
            .setTimestamp(timestamp.toEpochMilli())
            .setLatitude(position.latitude)
            .setLongitude(position.longitude)
            .setAltitude(position.altitude.toFloat())
            .setSpeed(position.speed.toFloat())
            .setHeading(position.heading.toFloat())
            .setSatelliteCount(position.satelliteCount)
            .setHdop(position.hdop.toFloat())
            .setVdop(position.vdop.toFloat())
            .setPdop(position.pdop.toFloat())
            .setFixType(toFixTypeMessage(position.fixType))
            .build()

    /**
     * Converts a [FixType] to its protobuf value.
     */
    private fun toFixTypeMessage(fixType: FixType): FixTypeMessage = when (fixType) {
        FixType.NO_FIX -> FixTypeMessage.NO_FIX
        FixType.FIX_2D -> FixTypeMessage.FIX_2D
        FixType.FIX_3D -> FixTypeMessage.FIX_3D
    }

}
