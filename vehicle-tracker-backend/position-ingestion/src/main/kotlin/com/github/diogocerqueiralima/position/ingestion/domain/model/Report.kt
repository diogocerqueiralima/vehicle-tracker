package com.github.diogocerqueiralima.position.ingestion.domain.model

import kotlin.time.Duration

/**
 * A position to publish and the time to wait before publishing it.
 *
 * @property position the position to publish
 * @property delay the time to wait since the previous report
 */
data class Report(
    val position: Position,
    val delay: Duration
)
