package com.github.diogocerqueiralima.fake.position.ingestion.infrastructure.config

import com.github.diogocerqueiralima.fake.position.ingestion.domain.model.IngestionMode
import com.github.diogocerqueiralima.fake.position.ingestion.domain.ports.outbound.ReplayLocationProvider
import com.github.diogocerqueiralima.fake.position.ingestion.infrastructure.adapters.ReplayLocationProviderImpl
import org.springframework.beans.factory.annotation.Value
import org.springframework.context.annotation.Bean
import org.springframework.context.annotation.Configuration
import org.springframework.core.io.FileSystemResource
import tools.jackson.databind.ObjectMapper
import tools.jackson.module.kotlin.jacksonObjectMapper
import java.nio.file.Files
import java.nio.file.Path

/**
 * Creates the beans needed by the replay mode. They only exist when that mode is selected.
 */
@Configuration
@ConditionalOnIngestionMode(IngestionMode.REPLAY)
class ReplayConfig {

    /**
     * The mapper used to read the replay file.
     */
    @Bean
    fun objectMapper(): ObjectMapper = jacksonObjectMapper()

    /**
     * The provider of the locations to replay.
     *
     * @param objectMapper the mapper used to read the file
     * @param locationsFile path to the file with the locations
     * @throws IllegalArgumentException if the path is not set or does not point to a readable file
     */
    @Bean
    fun replayLocationProvider(
        objectMapper: ObjectMapper,
        @Value($$"${ingestion.replay.file}") locationsFile: Path
    ): ReplayLocationProvider {

        require(Files.isRegularFile(locationsFile) && Files.isReadable(locationsFile)) {
            "INGESTION_REPLAY_FILE must be the path to a readable file, but was '$locationsFile'"
        }

        return ReplayLocationProviderImpl(objectMapper, FileSystemResource(locationsFile))
    }

}
