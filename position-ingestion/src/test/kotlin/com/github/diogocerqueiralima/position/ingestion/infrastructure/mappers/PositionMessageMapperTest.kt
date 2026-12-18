package com.github.diogocerqueiralima.position.ingestion.infrastructure.mappers

import com.github.diogocerqueiralima.position.ingestion.domain.model.FixType
import com.github.diogocerqueiralima.position.ingestion.domain.model.Position
import java.time.Instant
import kotlin.test.Test
import kotlin.test.assertEquals
import com.github.diogocerqueiralima.schema.proto.FixType as FixTypeMessage

class PositionMessageMapperTest {

    private val position = Position(38.7223, -9.1393, 12.5, 18.0, 90.0, 8, 0.9, 1.3, 1.6, FixType.FIX_3D)

    @Test
    fun `writes the position data and its metadata`() {

        val message = PositionMessageMapper.toMessage(position, Instant.parse("2026-03-05T07:08:09.250Z"))

        assertEquals(1772694489250, message.timestamp)
        assertEquals(38.7223, message.latitude)
        assertEquals(-9.1393, message.longitude)
        assertEquals(12.5f, message.altitude)
        assertEquals(18.0f, message.speed)
        assertEquals(90.0f, message.heading)
        assertEquals(8, message.satelliteCount)
        assertEquals(0.9f, message.hdop)
        assertEquals(1.3f, message.vdop)
        assertEquals(1.6f, message.pdop)
        assertEquals(FixTypeMessage.FIX_3D, message.fixType)
    }

    @Test
    fun `writes every fix type`() {

        val fixTypes = FixType.entries.map {
            PositionMessageMapper.toMessage(position.copy(fixType = it), Instant.EPOCH).fixType.name
        }

        assertEquals(FixType.entries.map { it.name }, fixTypes)
    }

}
