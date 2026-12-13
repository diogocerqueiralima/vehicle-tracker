package com.github.diogocerqueiralima.position.ingestion.infrastructure.mappers

import com.github.diogocerqueiralima.position.ingestion.domain.model.FixType
import com.github.diogocerqueiralima.position.ingestion.domain.model.Position
import com.github.diogocerqueiralima.schema.proto.Hemisphere
import java.time.Instant
import java.time.ZoneOffset
import java.util.Locale
import kotlin.math.abs
import kotlin.math.roundToLong
import com.github.diogocerqueiralima.schema.proto.Position as PositionMessage

/**
 * This object is responsible for mapping a position to the protobuf message a device publishes,
 * with coordinates, time and date in the NMEA format the ingestion service expects.
 */
object PositionMessageMapper {

    // Coordinates are written with 4 decimal places of a minute
    private const val UNITS_PER_MINUTE = 10_000L
    private const val UNITS_PER_DEGREE = 60 * UNITS_PER_MINUTE

    /**
     * Converts a [Position] to the message to publish.
     *
     * @param position the position
     * @param timestamp the time of the position
     * @return the protobuf message
     */
    fun toMessage(position: Position, timestamp: Instant): PositionMessage {

        val utc = timestamp.atZone(ZoneOffset.UTC)

        // 1. Time is hhmmss.ss and date is ddmmyy
        val time = utc.hour * 10_000 + utc.minute * 100 + utc.second + (utc.nano / 10_000_000) / 100.0
        val date = utc.dayOfMonth * 10_000 + utc.monthValue * 100 + utc.year % 100

        return PositionMessage.newBuilder()
            .setLatitude(toNmeaCoordinate(position.latitude, degreeDigits = 2))
            .setLatitudeHemisphere(if (position.latitude < 0) Hemisphere.SOUTH else Hemisphere.NORTH)
            .setLongitude(toNmeaCoordinate(position.longitude, degreeDigits = 3))
            .setLongitudeHemisphere(if (position.longitude < 0) Hemisphere.WEST else Hemisphere.EAST)
            .setAltitude(position.altitude.toFloat())
            .setSpeed(position.speed.toFloat())
            .setHeading(position.heading.toFloat())
            .setSatellitesUsed(position.satelliteCount)
            .setHdop(position.hdop.toFloat())
            .setVdop(position.vdop.toFloat())
            .setPdop(position.pdop.toFloat())
            .setFixStatus(toFixStatus(position.fixType))
            .setTime(time)
            .setDate(date)
            .build()
    }

    /**
     * Converts decimal degrees to the NMEA ddmm.mmmm format, without the sign, which the hemisphere carries.
     */
    private fun toNmeaCoordinate(decimalDegrees: Double, degreeDigits: Int): String {

        // Rounding the whole value first avoids writing 60.0000 minutes
        val units = (abs(decimalDegrees) * UNITS_PER_DEGREE).roundToLong()
        val degrees = units / UNITS_PER_DEGREE
        val minutes = (units % UNITS_PER_DEGREE).toDouble() / UNITS_PER_MINUTE

        return String.format(Locale.ROOT, "%0${degreeDigits}d%07.4f", degrees, minutes)
    }

    /**
     * The fix type as numbered by the NMEA GSA sentence.
     */
    private fun toFixStatus(fixType: FixType): Int = when (fixType) {
        FixType.NO_FIX -> 1
        FixType.FIX_2D -> 2
        FixType.FIX_3D -> 3
    }

}
