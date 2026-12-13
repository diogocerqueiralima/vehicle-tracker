package com.github.diogocerqueiralima.ingestion.service.infrastructure.publishers

import com.github.diogocerqueiralima.asset.service.position.ReceivePositionEvent
import com.github.diogocerqueiralima.asset.service.position.config.ApplicationConfig
import com.github.diogocerqueiralima.ingestion.service.domain.model.Position
import com.github.diogocerqueiralima.ingestion.service.domain.ports.outbound.PositionPublisher
import org.slf4j.LoggerFactory
import org.springframework.amqp.rabbit.core.RabbitTemplate
import org.springframework.context.annotation.Import
import org.springframework.stereotype.Component

private val LOGGER = LoggerFactory.getLogger(PositionPublisherImpl::class.java)

@Import(ApplicationConfig::class)
@Component
class PositionPublisherImpl(
    private val applicationConfig: ApplicationConfig,
    private val rabbitTemplate: RabbitTemplate
) : PositionPublisher {

    override fun publish(position: Position) {

        LOGGER.info("Publishing position from device with id: {}", position.deviceId)

        val event = ReceivePositionEvent(
            timestamp = position.timestamp,
            latitude = position.latitude,
            longitude = position.longitude,
            altitude = position.altitude,
            speed = position.speed,
            course = position.course,
            deviceId = position.deviceId
        )

        rabbitTemplate.convertAndSend("", applicationConfig.positionQueueName, event)
    }

}
