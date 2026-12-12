package com.github.diogocerqueiralima.fake.position.ingestion

import org.springframework.boot.autoconfigure.SpringBootApplication
import org.springframework.boot.runApplication

@SpringBootApplication
class FakePositionIngestionApplication

fun main(args: Array<String>) {
    runApplication<FakePositionIngestionApplication>(*args)
}