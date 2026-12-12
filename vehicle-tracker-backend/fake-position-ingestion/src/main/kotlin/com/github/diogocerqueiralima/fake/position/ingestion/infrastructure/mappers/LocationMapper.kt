package com.github.diogocerqueiralima.fake.position.ingestion.infrastructure.mappers

import com.github.diogocerqueiralima.fake.position.ingestion.domain.model.Location
import com.github.diogocerqueiralima.fake.position.ingestion.infrastructure.dto.LocationDto

/**
 * This object is responsible for mapping between Location domain objects and their DTOs.
 */
object LocationMapper {

    /**
     * Converts a [LocationDto] to a [Location] domain object.
     *
     * @param dto the DTO read from the replay file
     * @return the corresponding domain object
     * @throws IllegalArgumentException if the latitude or the longitude is out of range
     */
    fun toDomain(dto: LocationDto): Location =
        Location(
            dto.latitude,
            dto.longitude,
            dto.altitude,
            dto.speed,
            dto.heading,
            dto.satelliteCount,
            dto.hdop,
            dto.vdop,
            dto.pdop,
            dto.fixType
        )

}
