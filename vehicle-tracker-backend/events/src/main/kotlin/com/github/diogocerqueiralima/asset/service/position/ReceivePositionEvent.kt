package com.github.diogocerqueiralima.asset.service.position

import java.time.Instant
import java.util.UUID

data class ReceivePositionEvent(
    val timestamp: Instant,
    val latitude: Double,
    val longitude: Double,
    val altitude: Double,
    val speed: Double,
    val course: Double,
    val deviceId: UUID
)
