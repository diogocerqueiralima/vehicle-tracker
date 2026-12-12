package com.github.diogocerqueiralima.position.ingestion.domain.services

import com.github.diogocerqueiralima.position.ingestion.domain.model.Location
import com.github.diogocerqueiralima.position.ingestion.domain.ports.outbound.ReplayLocationProvider
import com.github.diogocerqueiralima.position.ingestion.infrastructure.adapters.ReplayLocationProviderImpl
import org.springframework.core.io.ClassPathResource
import tools.jackson.module.kotlin.jacksonObjectMapper
import kotlin.test.Test
import kotlin.test.assertEquals
import kotlin.test.assertFailsWith
import kotlin.time.Duration
import kotlin.time.Duration.Companion.seconds

class ReplayReportSourceTest {

    private val locations =
        ReplayLocationProviderImpl(jacksonObjectMapper(), ClassPathResource("replay.json")).load()

    private fun provider(values: List<Location>) = object : ReplayLocationProvider {
        override fun load() = values
    }

    @Test
    fun `reports every location once, one per interval`() {

        val reports = ReplayReportSource(provider(locations), 5.seconds, loop = false).reports().toList()

        assertEquals(locations, reports.map { it.location })
        assertEquals(listOf(Duration.ZERO) + List(locations.size - 1) { 5.seconds }, reports.map { it.delay })
    }

    @Test
    fun `starts again after the last location when looping`() {

        val reports = ReplayReportSource(provider(locations), 5.seconds, loop = true)
            .reports()
            .take(locations.size + 1)
            .toList()

        assertEquals(locations.first(), reports.last().location)
        assertEquals(5.seconds, reports.last().delay)
    }

    @Test
    fun `has no reports without locations, even when looping`() {

        val reports = ReplayReportSource(provider(emptyList()), 5.seconds, loop = true).reports()

        assertEquals(0, reports.count())
    }

    @Test
    fun `rejects an interval that is not positive`() {

        assertFailsWith<IllegalArgumentException> {
            ReplayReportSource(provider(locations), Duration.ZERO, loop = false)
        }
    }

}
