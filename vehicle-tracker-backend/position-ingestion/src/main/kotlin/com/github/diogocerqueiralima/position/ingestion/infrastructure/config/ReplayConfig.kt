package com.github.diogocerqueiralima.position.ingestion.infrastructure.config

import com.github.diogocerqueiralima.position.ingestion.domain.model.IngestionMode
import com.github.diogocerqueiralima.position.ingestion.domain.ports.outbound.ReplayLocationProvider
import com.github.diogocerqueiralima.position.ingestion.domain.services.ReplayReportSource
import com.github.diogocerqueiralima.position.ingestion.domain.services.ReportSource
import com.github.diogocerqueiralima.position.ingestion.infrastructure.adapters.ReplayLocationProviderImpl
import org.springframework.context.annotation.Bean
import org.springframework.context.annotation.Configuration
import org.springframework.core.io.FileSystemResource
import tools.jackson.databind.ObjectMapper
import tools.jackson.module.kotlin.jacksonObjectMapper
import java.nio.file.Files
import kotlin.time.toKotlinDuration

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
     * @param properties the configuration with the path to the file
     * @throws IllegalArgumentException if the path is not set or does not point to a readable file
     */
    @Bean
    fun replayLocationProvider(
        objectMapper: ObjectMapper,
        properties: IngestionProperties
    ): ReplayLocationProvider {

        val locationsFile = requireNotNull(properties.replay?.file) {
            "INGESTION_REPLAY_FILE is required in replay mode"
        }

        require(Files.isRegularFile(locationsFile) && Files.isReadable(locationsFile)) {
            "INGESTION_REPLAY_FILE must be the path to a readable file, but was '$locationsFile'"
        }

        val resource = FileSystemResource(locationsFile)

        return ReplayLocationProviderImpl(objectMapper, resource)
    }

    /**
     * The source of the reports in replay mode.
     *
     * @param provider the provider of the locations to replay
     * @param properties the configuration with the interval and the loop option
     */
    @Bean
    fun replayReportSource(provider: ReplayLocationProvider, properties: IngestionProperties): ReportSource =
        ReplayReportSource(provider, properties.reportInterval.toKotlinDuration(), properties.loop)

}
