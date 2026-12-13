package com.github.diogocerqueiralima.ingestion.service.domain.ports.inbound

import com.github.diogocerqueiralima.ingestion.service.application.commands.ReceivePositionCommand
import jakarta.validation.Valid
import org.springframework.validation.annotation.Validated

/**
 * Use case interface for handling position data.
 */
@Validated
interface PositionUseCase {

    /**
     * Receives a position command and forwards it for further handling.
     * This should convert the NMEA formatted data into a Position model
     *
     * @param command the position data to be forwarded
     */
    fun receive(@Valid command: ReceivePositionCommand)

}
