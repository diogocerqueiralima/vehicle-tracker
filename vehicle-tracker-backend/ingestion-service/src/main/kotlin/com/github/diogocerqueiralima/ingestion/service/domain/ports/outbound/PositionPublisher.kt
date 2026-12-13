package com.github.diogocerqueiralima.ingestion.service.domain.ports.outbound

import com.github.diogocerqueiralima.ingestion.service.domain.model.Position

/**
 * Port interface for publishing position data to external services.
 */
interface PositionPublisher {

    /**
     * Publishes the given position to an external service.
     * The other components system should consume this data.
     *
     * @param position the position data to be published
     */
    fun publish(position: Position)

}
