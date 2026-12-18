package com.github.diogocerqueiralima.position.ingestion.infrastructure.adapters

import com.github.diogocerqueiralima.error.common.exceptions.OperationFailedException
import com.github.diogocerqueiralima.position.ingestion.domain.model.Position
import com.github.diogocerqueiralima.position.ingestion.domain.ports.outbound.PositionPublisher
import com.github.diogocerqueiralima.position.ingestion.infrastructure.config.MqttProperties
import com.github.diogocerqueiralima.position.ingestion.infrastructure.mappers.PositionMessageMapper
import org.springframework.beans.factory.annotation.Qualifier
import org.springframework.messaging.MessageChannel
import org.springframework.messaging.MessagingException
import org.springframework.messaging.support.MessageBuilder
import org.springframework.stereotype.Component
import java.time.Instant

/**
 * This class is an implementation of the [PositionPublisher] interface that publishes vehicle positions to the
 * MQTT broker.
 *
 * @property channel the channel to the outbound MQTT adapter
 * @property mqtt the connection to the broker, whose topic identifies the device in errors
 */
@Component
class PositionPublisherImpl(
    @Qualifier("mqttOutboundChannel") private val channel: MessageChannel,
    private val mqtt: MqttProperties
) : PositionPublisher {

    override fun publish(position: Position, timestamp: Instant) {

        val payload = PositionMessageMapper.toMessage(position, timestamp).toByteArray()

        try {
            channel.send(MessageBuilder.withPayload(payload).build())
        } catch (e: MessagingException) {
            throw OperationFailedException(
                "Failed to publish position $position with timestamp ${timestamp.toEpochMilli()} " +
                "to MQTT topic ${mqtt.topic}", e
            )
        }

    }

}
