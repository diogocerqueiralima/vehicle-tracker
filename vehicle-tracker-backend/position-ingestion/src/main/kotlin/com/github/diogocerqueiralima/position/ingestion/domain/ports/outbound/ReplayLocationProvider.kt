package com.github.diogocerqueiralima.position.ingestion.domain.ports.outbound

import com.github.diogocerqueiralima.position.ingestion.domain.model.Location

/**
 * This interface defines the contract for a provider that supplies a list of locations for
 * replaying a vehicle's path.
 */
interface ReplayLocationProvider {

    /**
     * Loads a list of locations for replaying the vehicle's path.
     *
     * @return a list of [Location] objects representing the vehicle's path
     */
    fun load(): List<Location>

}