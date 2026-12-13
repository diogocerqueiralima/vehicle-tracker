package com.github.diogocerqueiralima.position.ingestion.domain.ports.outbound

import com.github.diogocerqueiralima.position.ingestion.domain.model.Position

/**
 * This interface defines the contract for a provider that supplies a list of positions for
 * replaying a vehicle's path.
 */
interface ReplayPositionProvider {

    /**
     * Loads a list of positions for replaying the vehicle's path.
     *
     * @return a list of [Position] objects representing the vehicle's path
     */
    fun load(): List<Position>

}