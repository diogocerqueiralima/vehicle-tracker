package com.github.diogocerqueiralima.position.ingestion.domain.services

import com.github.diogocerqueiralima.position.ingestion.domain.model.Report
import com.github.diogocerqueiralima.position.ingestion.domain.ports.outbound.ReplayPositionProvider
import kotlin.time.Duration

/**
 * The [ReportSource] of the replay mode. It reports the positions of the provider in order, one per interval.
 *
 * @property provider the provider of the positions to replay
 * @property interval the time between two reports
 * @property loop whether to start again after the last position
 */
class ReplayReportSource(
    private val provider: ReplayPositionProvider,
    private val interval: Duration,
    private val loop: Boolean
) : ReportSource {

    init {
        require(interval.isPositive()) { "The report interval must be positive, but was $interval" }
    }

    override fun reports(): Sequence<Report> {

        val positions = provider.load()

        if (positions.isEmpty()) return emptySequence()

        val ordered = if (loop) generateSequence { positions }.flatten() else positions.asSequence()

        // The first report has no previous one, so it is not delayed
        return ordered.mapIndexed { index, position ->
            Report(position, if (index == 0) Duration.ZERO else interval)
        }
    }

}
