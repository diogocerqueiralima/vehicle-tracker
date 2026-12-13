package com.github.diogocerqueiralima.position.ingestion.domain.ports.inbound

/**
 * This interface defines the contract for the use case of ingesting vehicle positions.
 * It provides a method to start the ingestion process.
 */
interface PositionIngestionUseCase {

    /**
     * Starts the ingestion process of vehicle positions.
     */
    fun start()

}