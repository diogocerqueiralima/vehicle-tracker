package com.github.diogocerqueiralima.position.ingestion

import org.springframework.boot.autoconfigure.SpringBootApplication
import org.springframework.boot.runApplication

@SpringBootApplication
class PositionIngestionApplication

fun main(args: Array<String>) {
    runApplication<PositionIngestionApplication>(*args)
}