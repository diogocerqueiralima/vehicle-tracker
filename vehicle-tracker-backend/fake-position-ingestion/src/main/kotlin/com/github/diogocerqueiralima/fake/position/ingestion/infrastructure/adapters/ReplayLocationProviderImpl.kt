package com.github.diogocerqueiralima.fake.position.ingestion.infrastructure.adapters

import com.github.diogocerqueiralima.fake.position.ingestion.domain.model.Location
import com.github.diogocerqueiralima.fake.position.ingestion.domain.ports.outbound.ReplayLocationProvider
import com.github.diogocerqueiralima.fake.position.ingestion.infrastructure.dto.LocationDto
import com.github.diogocerqueiralima.fake.position.ingestion.infrastructure.mappers.LocationMapper
import org.springframework.core.io.Resource
import tools.jackson.databind.ObjectMapper
import tools.jackson.module.kotlin.readValue

/**
 * This class implements the [ReplayLocationProvider] interface and provides a way to load a list of locations
 * for replaying a vehicle's path.
 */
class ReplayLocationProviderImpl(
    private val objectMapper: ObjectMapper,
    private val resource: Resource
) : ReplayLocationProvider {

    override fun load(): List<Location> =
        resource.inputStream.use { inputStream ->
            objectMapper.readValue<List<LocationDto>>(inputStream)
                .map(LocationMapper::toDomain)
        }

}
