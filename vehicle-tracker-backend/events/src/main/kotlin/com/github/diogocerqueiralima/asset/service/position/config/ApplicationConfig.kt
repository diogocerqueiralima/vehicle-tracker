package com.github.diogocerqueiralima.asset.service.position.config

import org.springframework.beans.factory.annotation.Value
import org.springframework.context.annotation.Configuration

@Configuration
class ApplicationConfig(@Value("\${queues.position.name}") val positionQueueName: String)
