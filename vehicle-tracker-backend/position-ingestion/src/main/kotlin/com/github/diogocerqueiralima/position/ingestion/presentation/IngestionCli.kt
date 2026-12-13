package com.github.diogocerqueiralima.position.ingestion.presentation

import com.github.diogocerqueiralima.position.ingestion.domain.ports.inbound.IngestionUseCase
import org.springframework.boot.CommandLineRunner
import org.springframework.stereotype.Component

/**
 * This class implements the [CommandLineRunner] interface to provide a command-line interface (CLI)
 * for the position ingestion application.
 */
@Component
class IngestionCli(private val ingestionUseCase: IngestionUseCase) : CommandLineRunner {

    override fun run(vararg args: String) {
        ingestionUseCase.start()
    }

}