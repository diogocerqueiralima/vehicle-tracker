package com.github.diogocerqueiralima.position.ingestion.domain.model

/**
 * This enum represents the ingestion mode for the position ingestion application.
 * It can be either REPLAY or ROUTE, depending on the desired behavior of the application.
 */
enum class IngestionMode {

    REPLAY,
    ROUTE;

}