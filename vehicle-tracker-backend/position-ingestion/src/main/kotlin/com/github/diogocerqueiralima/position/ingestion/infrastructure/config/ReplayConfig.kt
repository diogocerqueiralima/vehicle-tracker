package com.github.diogocerqueiralima.position.ingestion.infrastructure.config

import com.github.diogocerqueiralima.position.ingestion.domain.model.IngestionMode
import com.github.diogocerqueiralima.position.ingestion.domain.ports.outbound.ReplayPositionProvider
import com.github.diogocerqueiralima.position.ingestion.domain.services.ReplayReportSource
import com.github.diogocerqueiralima.position.ingestion.domain.services.ReportSource
import com.github.diogocerqueiralima.position.ingestion.infrastructure.adapters.ReplayPositionProviderImpl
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
     * The provider of the positions to replay.
     *
     * @param objectMapper the mapper used to read the file
     * @param properties the configuration with the path to the file
     * @throws IllegalArgumentException if the path is not set or does not point to a readable file
     */
    @Bean
    fun replayPositionProvider(
        objectMapper: ObjectMapper,
        properties: IngestionProperties
    ): ReplayPositionProvider {

        val positionsFile = requireNotNull(properties.replay?.file) {
            "INGESTION_REPLAY_FILE is required in replay mode"
        }

        require(Files.isRegularFile(positionsFile) && Files.isReadable(positionsFile)) {
            "INGESTION_REPLAY_FILE must be the path to a readable file, but was '$positionsFile'"
        }

        val resource = FileSystemResource(positionsFile)

        return ReplayPositionProviderImpl(objectMapper, resource)
    }

    /**
     * The source of the reports in replay mode.
     *
     * @param provider the provider of the positions to replay
     * @param properties the configuration with the interval and the loop option
     */
    @Bean
    fun replayReportSource(provider: ReplayPositionProvider, properties: IngestionProperties): ReportSource =
        ReplayReportSource(provider, properties.reportInterval.toKotlinDuration(), properties.loop)

}
