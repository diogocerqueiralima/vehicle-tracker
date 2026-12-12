package com.github.diogocerqueiralima.position.ingestion.domain.model

import kotlin.time.Duration

/**
 * A location to publish and the time to wait before publishing it.
 *
 * @property location the location to publish
 * @property delay the time to wait since the previous report
 */
data class Report(
    val location: Location,
    val delay: Duration
)
