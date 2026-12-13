package com.github.diogocerqueiralima.position.ingestion.infrastructure.mappers

import com.github.diogocerqueiralima.position.ingestion.domain.model.FixType
import com.github.diogocerqueiralima.position.ingestion.domain.model.Position
import com.github.diogocerqueiralima.schema.proto.Hemisphere
import java.time.Instant
import kotlin.test.Test
import kotlin.test.assertEquals

class PositionMessageMapperTest {

    private val position = Position(38.7223, -9.1393, 12.5, 18.0, 90.0, 8, 0.9, 1.3, 1.6, FixType.FIX_3D)

    @Test
    fun `writes coordinates, time and date in NMEA format`() {

        val message = PositionMessageMapper.toMessage(position, Instant.parse("2026-03-05T07:08:09.250Z"))

        assertEquals("3843.3380", message.latitude)
        assertEquals(Hemisphere.NORTH, message.latitudeHemisphere)
        assertEquals("00908.3580", message.longitude)
        assertEquals(Hemisphere.WEST, message.longitudeHemisphere)
        assertEquals(70809.25, message.time)
        assertEquals(50326, message.date)
        assertEquals(8, message.satellitesUsed)
        assertEquals(3, message.fixStatus)
    }

    @Test
    fun `carries rounded minutes over to the degrees`() {

        val message = PositionMessageMapper.toMessage(
            position.copy(latitude = -10.9999999, longitude = 179.9999999),
            Instant.EPOCH
        )

        assertEquals("1100.0000", message.latitude)
        assertEquals(Hemisphere.SOUTH, message.latitudeHemisphere)
        assertEquals("18000.0000", message.longitude)
        assertEquals(Hemisphere.EAST, message.longitudeHemisphere)
    }

}
