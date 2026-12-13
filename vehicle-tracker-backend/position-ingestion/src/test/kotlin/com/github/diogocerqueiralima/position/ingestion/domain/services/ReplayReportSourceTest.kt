package com.github.diogocerqueiralima.position.ingestion.domain.services

import com.github.diogocerqueiralima.position.ingestion.domain.model.Position
import com.github.diogocerqueiralima.position.ingestion.domain.ports.outbound.ReplayPositionProvider
import com.github.diogocerqueiralima.position.ingestion.infrastructure.adapters.ReplayPositionProviderImpl
import org.springframework.core.io.ClassPathResource
import tools.jackson.module.kotlin.jacksonObjectMapper
import kotlin.test.Test
import kotlin.test.assertEquals
import kotlin.test.assertFailsWith
import kotlin.time.Duration
import kotlin.time.Duration.Companion.seconds

class ReplayReportSourceTest {

    private val positions =
        ReplayPositionProviderImpl(jacksonObjectMapper(), ClassPathResource("replay.json")).load()

    private fun provider(values: List<Position>) = object : ReplayPositionProvider {
        override fun load() = values
    }

    @Test
    fun `reports every position once, one per interval`() {

        val reports = ReplayReportSource(provider(positions), 5.seconds, loop = false).reports().toList()

        assertEquals(positions, reports.map { it.position })
        assertEquals(listOf(Duration.ZERO) + List(positions.size - 1) { 5.seconds }, reports.map { it.delay })
    }

    @Test
    fun `starts again after the last position when looping`() {

        val reports = ReplayReportSource(provider(positions), 5.seconds, loop = true)
            .reports()
            .take(positions.size + 1)
            .toList()

        assertEquals(positions.first(), reports.last().position)
        assertEquals(5.seconds, reports.last().delay)
    }

    @Test
    fun `has no reports without positions, even when looping`() {

        val reports = ReplayReportSource(provider(emptyList()), 5.seconds, loop = true).reports()

        assertEquals(0, reports.count())
    }

    @Test
    fun `rejects an interval that is not positive`() {

        assertFailsWith<IllegalArgumentException> {
            ReplayReportSource(provider(positions), Duration.ZERO, loop = false)
        }
    }

}
