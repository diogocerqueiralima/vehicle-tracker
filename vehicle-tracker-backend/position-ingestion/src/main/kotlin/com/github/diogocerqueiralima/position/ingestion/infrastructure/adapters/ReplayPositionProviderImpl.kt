package com.github.diogocerqueiralima.position.ingestion.infrastructure.adapters

import com.github.diogocerqueiralima.position.ingestion.domain.model.Position
import com.github.diogocerqueiralima.position.ingestion.domain.ports.outbound.ReplayPositionProvider
import com.github.diogocerqueiralima.position.ingestion.infrastructure.dto.PositionDto
import com.github.diogocerqueiralima.position.ingestion.infrastructure.mappers.PositionMapper
import org.springframework.core.io.Resource
import tools.jackson.databind.ObjectMapper
import tools.jackson.module.kotlin.readValue

/**
 * This class implements the [ReplayPositionProvider] interface and provides a way to load a list of positions
 * for replaying a vehicle's path.
 */
class ReplayPositionProviderImpl(
    private val objectMapper: ObjectMapper,
    private val resource: Resource
) : ReplayPositionProvider {

    override fun load(): List<Position> =
        resource.inputStream.use { inputStream ->
            objectMapper.readValue<List<PositionDto>>(inputStream)
                .map(PositionMapper::toDomain)
        }

}
