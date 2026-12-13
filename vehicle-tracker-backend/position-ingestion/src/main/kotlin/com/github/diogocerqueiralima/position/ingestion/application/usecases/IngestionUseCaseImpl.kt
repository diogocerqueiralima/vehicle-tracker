package com.github.diogocerqueiralima.position.ingestion.application.usecases

import com.github.diogocerqueiralima.error.common.exceptions.OperationFailedException
import com.github.diogocerqueiralima.position.ingestion.domain.model.Position
import com.github.diogocerqueiralima.position.ingestion.domain.ports.inbound.IngestionUseCase
import com.github.diogocerqueiralima.position.ingestion.domain.ports.outbound.PositionPublisher
import com.github.diogocerqueiralima.position.ingestion.domain.services.ReportSource
import kotlinx.coroutines.delay
import kotlinx.coroutines.runBlocking
import org.slf4j.LoggerFactory
import org.springframework.stereotype.Service
import java.time.Instant
import kotlin.time.toJavaDuration

private val log = LoggerFactory.getLogger(IngestionUseCaseImpl::class.java)

/**
 * The implementation of [IngestionUseCase].
 *
 * @property source the source of the reports to publish
 * @property publisher where the positions are published
 */
@Service
class IngestionUseCaseImpl(
    private val source: ReportSource,
    private val publisher: PositionPublisher
) : IngestionUseCase {

    /**
     * Publishes every report of the source after its delay, and returns after the last one.
     */
    override fun start() = runBlocking {

        // 1. The simulated clock starts now and advances by the delay of each report
        var timestamp = Instant.now()

        for ((position, delay) in source.reports()) {
            delay(delay)
            timestamp = timestamp.plus(delay.toJavaDuration())
            publish(position, timestamp)
        }

    }

    /**
     * Publishes one position. A failure is logged and does not stop the following ones.
     */
    private fun publish(position: Position, timestamp: Instant) {
        try {
            publisher.publish(position, timestamp)
        } catch (e: OperationFailedException) {
            log.error("Failed to publish position {} with timestamp {}", position, timestamp.toEpochMilli(), e)
        }
    }

}
