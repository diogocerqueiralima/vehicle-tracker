package com.github.diogocerqueiralima.position.ingestion.domain.services

import com.github.diogocerqueiralima.position.ingestion.domain.model.Report

/**
 * The source of the reports to publish. There is one implementation per ingestion mode.
 */
interface ReportSource {

    /**
     * The reports to publish, in order.
     *
     * @return a lazy sequence of [Report] objects
     */
    fun reports(): Sequence<Report>

}
