package com.github.diogocerqueiralima.ingestion.service.presentation.mqtt.handlers

import com.github.diogocerqueiralima.ingestion.service.application.commands.ReceivePositionCommand
import com.github.diogocerqueiralima.ingestion.service.domain.ports.inbound.PositionUseCase
import com.github.diogocerqueiralima.schema.proto.Hemisphere
import com.github.diogocerqueiralima.schema.proto.Position
import com.google.protobuf.InvalidProtocolBufferException
import org.slf4j.LoggerFactory
import org.springframework.context.annotation.Bean
import org.springframework.integration.annotation.ServiceActivator
import org.springframework.messaging.MessageHandler
import org.springframework.stereotype.Component
import java.util.UUID

private val log = LoggerFactory.getLogger(PositionMessageHandler::class.java)

@Component
class PositionMessageHandler(private val positionUseCase: PositionUseCase) {

    /**
     * Handler for processing incoming position messages.
     * Converts the received protobuf message into a [ReceivePositionCommand] and delegates processing to the [PositionUseCase].
     *
     * @return a [MessageHandler] that processes the incoming messages
     */
    @Bean
    @ServiceActivator(inputChannel = "mqttInputChannel")
    fun handlePositionMessage(): MessageHandler = MessageHandler { message ->

        try {

            val deviceId = UUID.fromString("e29df66b-568e-47af-a866-fc1b6dc321f0")

            log.info("Received position message for device id: {}", deviceId)

            val position = Position.parseFrom(message.payload as ByteArray)
            val command = ReceivePositionCommand(
                time = position.time,
                date = position.date,
                latitude = position.latitude,
                latitudeDirection = getHemisphereChar(position.latitudeHemisphere),
                longitude = position.longitude,
                longitudeDirection = getHemisphereChar(position.longitudeHemisphere),
                altitude = position.altitude.toDouble(),
                speed = position.speed.toDouble(),
                course = position.heading.toDouble(),
                deviceId = deviceId
            )

            positionUseCase.receive(command)

        } catch (e: InvalidProtocolBufferException) {
            log.error("Failed to parse position message", e)
        }

    }

    private fun getHemisphereChar(hemisphere: Hemisphere): String = hemisphere.toString().take(1)

}
