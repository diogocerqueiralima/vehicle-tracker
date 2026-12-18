package com.github.diogocerqueiralima.position.ingestion.infrastructure.config

import com.hivemq.client.mqtt.datatypes.MqttQos
import com.hivemq.client.mqtt.lifecycle.MqttDisconnectSource
import com.hivemq.client.mqtt.mqtt5.Mqtt5Client
import org.slf4j.LoggerFactory
import org.springframework.context.annotation.Bean
import org.springframework.context.annotation.Configuration
import org.springframework.integration.annotation.ServiceActivator
import org.springframework.integration.channel.DirectChannel
import org.springframework.integration.config.EnableIntegration
import org.springframework.integration.mqtt.client.core.Mqtt5ClientManager
import org.springframework.integration.mqtt.client.outbound.Mqtt5MessageHandler
import org.springframework.messaging.MessageChannel
import java.io.FileInputStream
import java.net.URI
import java.security.KeyStore
import javax.net.ssl.KeyManagerFactory

private val log = LoggerFactory.getLogger(PublisherConfig::class.java)
private const val OUTBOUND_CHANNEL = "mqttOutboundChannel"

/**
 * Creates the publisher of the positions and its connection to the MQTT broker.
 */
@Configuration
@EnableIntegration
class PublisherConfig {

    /**
     * The owner of the MQTT client. It connects when the application starts and disconnects when it stops,
     * and the client reconnects by itself if the connection is lost.
     *
     * @param mqtt the connection to the broker
     * @return the client manager
     */
    @Bean
    fun mqttClientManager(mqtt: MqttProperties): Mqtt5ClientManager {

        val url = URI(mqtt.url)

        require(url.host != null && url.port > 0) { "MQTT_URL must have a host and a port, but was '${mqtt.url}'" }

        val builder = Mqtt5Client.builder()
            .identifier(mqtt.clientId)
            .serverHost(url.host)
            .serverPort(url.port)
            .automaticReconnectWithDefaultConfig()
            .addDisconnectedListener { context ->
                if (context.source != MqttDisconnectSource.USER) {
                    log.error("Not connected to the broker, topic {}", mqtt.topic, context.cause)
                }
            }

        if (url.scheme == "ssl") {
            builder.sslConfig().keyManagerFactory(keyManagerFactory(mqtt)).applySslConfig()
        }

        return Mqtt5ClientManager(builder.buildBlocking().config)
    }

    /**
     * The channel of the messages to publish. It is direct, so sending publishes on the calling thread
     * and a failure reaches the sender.
     *
     * @return the message channel
     */
    @Bean(OUTBOUND_CHANNEL)
    fun mqttOutboundChannel(): MessageChannel = DirectChannel()

    /**
     * The outbound adapter that publishes to the configured topic.
     *
     * @param clientManager the owner of the MQTT client
     * @param mqtt the connection to the broker, with the topic
     * @return the outbound adapter
     */
    @Bean
    @ServiceActivator(inputChannel = OUTBOUND_CHANNEL)
    fun mqttOutboundHandler(clientManager: Mqtt5ClientManager, mqtt: MqttProperties): Mqtt5MessageHandler {
        return Mqtt5MessageHandler(clientManager).apply {
            setDefaultTopic(mqtt.topic)
            setDefaultQos(MqttQos.AT_LEAST_ONCE)
        }
    }

    /**
     * The key manager that presents the client certificate.
     */
    private fun keyManagerFactory(mqtt: MqttProperties): KeyManagerFactory {

        require(mqtt.certificate.isNotBlank()) { "MQTT_CERTIFICATE_PATH is required for an ssl:// broker" }

        val password = CharArray(0)
        val keyStore = KeyStore.getInstance("PKCS12")
        FileInputStream(mqtt.certificate).use { keyStore.load(it, password) }

        return KeyManagerFactory.getInstance(KeyManagerFactory.getDefaultAlgorithm())
            .apply { init(keyStore, password) }
    }

}
