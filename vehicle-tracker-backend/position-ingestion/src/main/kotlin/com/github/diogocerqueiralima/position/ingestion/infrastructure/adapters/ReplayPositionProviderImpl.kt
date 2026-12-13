package com.github.diogocerqueiralima.position.ingestion.infrastructure.adapters

import com.github.diogocerqueiralima.position.ingestion.domain.model.Position
import com.github.diogocerqueiralima.position.ingestion.domain.ports.outbound.ReplayPositionProvider
import com.github.diogocerqueiralima.position.ingestion.infrastructure.dto.PositionDto
import com.github.diogocerqueiralima.position.ingestion.infrastructure.mappers.PositionMapper
import org.springframework.core.io.Resource
import tools.jackson.core.JacksonException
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

    /**
     * Reads the positions of the file.
     *
     * @return the positions, in the order of the file
     * @throws IllegalArgumentException if the file is not a valid list of positions, naming the setting of the file
     */
    override fun load(): List<Position> =
        try {
            resource.inputStream.use { inputStream ->
                objectMapper.readValue<List<PositionDto>>(inputStream)
                    .map(PositionMapper::toDomain)
            }
        } catch (e: JacksonException) {
            throw invalidFile(e)
        } catch (e: IllegalArgumentException) {
            throw invalidFile(e)
        }

    /**
     * The error for a file whose content cannot be used.
     */
    private fun invalidFile(cause: Exception) = IllegalArgumentException(
        "INGESTION_REPLAY_FILE has invalid content, ${resource.description}: ${cause.message}", cause
    )

}
