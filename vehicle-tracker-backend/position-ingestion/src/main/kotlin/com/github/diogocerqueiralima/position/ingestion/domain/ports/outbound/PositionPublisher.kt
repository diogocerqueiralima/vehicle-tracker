package com.github.diogocerqueiralima.position.ingestion.domain.ports.outbound

import com.github.diogocerqueiralima.position.ingestion.domain.model.Position
import com.github.diogocerqueiralima.error.common.exceptions.OperationFailedException
import java.time.Instant

/**
 * This interface defines the contract for a publisher that sends vehicle positions to an external system.
 */
interface PositionPublisher {

    /**
     * Publishes a vehicle position to an external system.
     *
     * @param position the [Position] object to publish
     * @param timestamp the simulated time of the position
     * @throws OperationFailedException if the publishing operation fails
     */
    fun publish(position: Position, timestamp: Instant)

}