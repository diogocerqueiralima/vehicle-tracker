package com.github.diogocerqueiralima.position.ingestion.infrastructure.config

import org.springframework.boot.context.properties.ConfigurationProperties

/**
 * The connection to the MQTT broker, read from the `mqtt` properties.
 *
 * @property url URL of the broker, such as `tcp://localhost:1883` or `ssl://localhost:8883`
 * @property clientId id of this client on the broker, unique among the connected clients
 * @property topic topic the positions are published to
 * @property certificate path to the PKCS12 client certificate, without password, only needed for `ssl` URLs
 */
@ConfigurationProperties("mqtt")
data class MqttProperties(
    val url: String,
    val clientId: String,
    val topic: String,
    val certificate: String = ""
) {

    init {
        require(clientId.isNotBlank()) { "MQTT_CLIENT_ID is required" }
        require(topic.isNotBlank()) { "MQTT_TOPIC is required" }
    }

}
