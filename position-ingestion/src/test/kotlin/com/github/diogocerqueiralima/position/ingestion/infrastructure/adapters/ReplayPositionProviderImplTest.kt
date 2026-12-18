package com.github.diogocerqueiralima.position.ingestion.infrastructure.adapters

import org.springframework.core.io.ByteArrayResource
import tools.jackson.module.kotlin.jacksonObjectMapper
import kotlin.test.Test
import kotlin.test.assertContains
import kotlin.test.assertFailsWith

class ReplayPositionProviderImplTest {

    private fun errorFor(content: String): String {

        val provider = ReplayPositionProviderImpl(jacksonObjectMapper(), ByteArrayResource(content.toByteArray()))

        return assertFailsWith<IllegalArgumentException> { provider.load() }.message.orEmpty()
    }

    @Test
    fun `names the setting when the file is malformed`() {

        assertContains(errorFor("""[{"latitude": 1"""), "INGESTION_REPLAY_FILE")
    }

    @Test
    fun `names the setting and the value when a position is out of range`() {

        val message = errorFor(
            """
            [{"latitude": 91.0, "longitude": 0.0, "altitude": 0.0, "speed": 0.0, "heading": 0.0,
              "satellite_count": 0, "hdop": 1.0, "vdop": 1.0, "pdop": 1.0, "fix_type": "NO_FIX"}]
            """
        )

        assertContains(message, "INGESTION_REPLAY_FILE")
        assertContains(message, "latitude must be between -90 and 90")
    }

}
