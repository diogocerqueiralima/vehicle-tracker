package com.github.diogocerqueiralima.position.ingestion.application.usecases

import com.github.diogocerqueiralima.position.ingestion.domain.ports.inbound.IngestionUseCase
import com.github.diogocerqueiralima.position.ingestion.domain.services.ReportSource
import org.springframework.stereotype.Service

/**
 * The implementation of [IngestionUseCase].
 *
 * @property source the source of the reports to publish
 */
@Service
class IngestionUseCaseImpl(private val source: ReportSource) : IngestionUseCase {

    override fun start() {


    }

}
