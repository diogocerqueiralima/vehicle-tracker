package com.github.diogocerqueiralima.fake.position.ingestion.infrastructure.dto

import com.github.diogocerqueiralima.fake.position.ingestion.domain.model.FixType
import tools.jackson.databind.PropertyNamingStrategies
import tools.jackson.databind.annotation.JsonNaming

/**
 * A location as written in the replay file, with attribute names in snake case.
 */
@JsonNaming(PropertyNamingStrategies.SnakeCaseStrategy::class)
data class LocationDto(
    val latitude: Double,
    val longitude: Double,
    val altitude: Double,
    val speed: Double,
    val heading: Double,
    val satelliteCount: Int,
    val hdop: Double,
    val vdop: Double,
    val pdop: Double,
    val fixType: FixType
)
