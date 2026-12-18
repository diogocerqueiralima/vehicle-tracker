package com.github.diogocerqueiralima.position.ingestion.application.usecases

import com.github.diogocerqueiralima.error.common.exceptions.OperationFailedException
import com.github.diogocerqueiralima.position.ingestion.domain.model.Position
import com.github.diogocerqueiralima.position.ingestion.domain.model.Report
import com.github.diogocerqueiralima.position.ingestion.domain.ports.outbound.PositionPublisher
import com.github.diogocerqueiralima.position.ingestion.domain.services.ReportSource
import com.github.diogocerqueiralima.position.ingestion.infrastructure.adapters.ReplayPositionProviderImpl
import org.springframework.core.io.ClassPathResource
import java.time.Instant
import tools.jackson.module.kotlin.jacksonObjectMapper
import kotlin.test.Test
import kotlin.test.assertEquals
import kotlin.test.assertFails
import kotlin.test.assertTrue
import kotlin.time.Duration
import kotlin.time.Duration.Companion.milliseconds
import kotlin.time.measureTime

class PositionIngestionUseCaseImplTest {

    private val positions =
        ReplayPositionProviderImpl(jacksonObjectMapper(), ClassPathResource("replay.json")).load()

    private val published = mutableListOf<Position>()
    private val timestamps = mutableListOf<Instant>()

    private fun source(values: Sequence<Report>) = object : ReportSource {
        override fun reports() = values
    }

    private fun publisher(onPublish: (Position) -> Unit) = object : PositionPublisher {
        override fun publish(position: Position, timestamp: Instant) {
            timestamps += timestamp
            onPublish(position)
        }
    }

    private fun reports(delay: Duration = Duration.ZERO) = positions.asSequence().map { Report(it, delay) }

    @Test
    fun `publishes every report in order and returns after the last one`() {

        val useCase = PositionIngestionUseCaseImpl(source(reports(50.milliseconds)), publisher { published += it })

        val elapsed = measureTime { useCase.start() }

        assertEquals(positions, published)
        assertTrue(timestamps.zipWithNext().all { (a, b) -> b == a.plusMillis(50) }, "timestamps $timestamps")
        assertTrue(elapsed >= 50.milliseconds * positions.size - 10.milliseconds, "took $elapsed")
    }

    @Test
    fun `continues with the next report when publishing fails`() {

        var attempts = 0

        val useCase = PositionIngestionUseCaseImpl(
            source(reports()),
            publisher { if (attempts++ == 0) throw OperationFailedException("broker down") else published += it }
        )

        useCase.start()

        assertEquals(positions.drop(1), published)
    }

    @Test
    fun `fails when the source fails`() {

        val failing = sequence<Report> { error("broken source") }

        val useCase = PositionIngestionUseCaseImpl(source(failing), publisher { published += it })

        assertFails { useCase.start() }
    }

}
