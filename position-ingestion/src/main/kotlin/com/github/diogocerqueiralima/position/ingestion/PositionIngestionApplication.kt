package com.github.diogocerqueiralima.position.ingestion

import org.springframework.boot.autoconfigure.SpringBootApplication
import org.springframework.boot.context.properties.ConfigurationPropertiesScan
import org.springframework.boot.runApplication

@SpringBootApplication
@ConfigurationPropertiesScan
class PositionIngestionApplication

fun main(args: Array<String>) {
    runApplication<PositionIngestionApplication>(*args).close()
}