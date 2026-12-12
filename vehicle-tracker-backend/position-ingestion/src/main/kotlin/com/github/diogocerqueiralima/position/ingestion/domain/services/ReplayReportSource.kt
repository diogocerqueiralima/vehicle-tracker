package com.github.diogocerqueiralima.position.ingestion.domain.services

import com.github.diogocerqueiralima.position.ingestion.domain.model.Report
import com.github.diogocerqueiralima.position.ingestion.domain.ports.outbound.ReplayLocationProvider
import kotlin.time.Duration

/**
 * The [ReportSource] of the replay mode. It reports the locations of the provider in order, one per interval.
 *
 * @property provider the provider of the locations to replay
 * @property interval the time between two reports
 * @property loop whether to start again after the last location
 */
class ReplayReportSource(
    private val provider: ReplayLocationProvider,
    private val interval: Duration,
    private val loop: Boolean
) : ReportSource {

    init {
        require(interval.isPositive()) { "The report interval must be positive, but was $interval" }
    }

    override fun reports(): Sequence<Report> {

        val locations = provider.load()

        if (locations.isEmpty()) return emptySequence()

        val ordered = if (loop) generateSequence { locations }.flatten() else locations.asSequence()

        // The first report has no previous one, so it is not delayed
        return ordered.mapIndexed { index, location ->
            Report(location, if (index == 0) Duration.ZERO else interval)
        }
    }

}
