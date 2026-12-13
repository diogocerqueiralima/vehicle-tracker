package com.github.diogocerqueiralima.position.ingestion.infrastructure.mappers

import com.github.diogocerqueiralima.position.ingestion.domain.model.Position
import com.github.diogocerqueiralima.position.ingestion.infrastructure.dto.PositionDto

/**
 * This object is responsible for mapping between Position domain objects and their DTOs.
 */
object PositionMapper {

    /**
     * Converts a [PositionDto] to a [Position] domain object.
     *
     * @param dto the DTO read from the replay file
     * @return the corresponding domain object
     * @throws IllegalArgumentException if the latitude or the longitude is out of range
     */
    fun toDomain(dto: PositionDto): Position =
        Position(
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
