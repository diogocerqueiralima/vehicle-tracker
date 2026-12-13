package com.github.diogocerqueiralima.ingestion.service.presentation.mqtt.config

import com.hivemq.client.mqtt.datatypes.MqttQos
import com.hivemq.client.mqtt.lifecycle.MqttDisconnectSource
import com.hivemq.client.mqtt.mqtt5.Mqtt5Client
import org.slf4j.LoggerFactory
import org.springframework.beans.factory.annotation.Value
import org.springframework.context.annotation.Bean
import org.springframework.context.annotation.Configuration
import org.springframework.integration.channel.PublishSubscribeChannel
import org.springframework.integration.core.MessageProducer
import org.springframework.integration.mqtt.client.core.Mqtt5ClientManager
import org.springframework.integration.mqtt.client.inbound.Mqtt5MessageDrivenChannelAdapter
import org.springframework.messaging.MessageChannel
import java.io.FileInputStream
import java.net.URI
import java.security.KeyStore
import java.util.UUID
import javax.net.ssl.KeyManagerFactory

private val log = LoggerFactory.getLogger(MQTTConfig::class.java)

/**
 * Configuration class for MQTT integration.
 * This class sets up the MQTT client manager, message channel, and message producer.
 */
@Configuration
class MQTTConfig(
    @Value("\${mqtt.url}") private val mqttUrl: String,
    @Value("\${mqtt.certificate}") private val certificate: String,
    @Value("\${mqtt.certificate-password}") private val certificatePassword: String,
    @Value("\${mqtt.topic}") private val mqttTopic: String
) {

    /**
     * The owner of the MQTT client. It connects when the application starts and disconnects when it stops,
     * and the client reconnects by itself if the connection is lost.
     *
     * @return the client manager
     */
    @Bean
    fun mqttClientManager(): Mqtt5ClientManager {

        val url = URI(mqttUrl)

        require(url.host != null && url.port > 0) { "MQTT_URL must have a host and a port, but was '$mqttUrl'" }

        val builder = Mqtt5Client.builder()
            .identifier("ingestion-${UUID.randomUUID()}")
            .serverHost(url.host)
            .serverPort(url.port)
            .automaticReconnectWithDefaultConfig()
            .addDisconnectedListener { context ->
                // Disconnecting on shutdown is not an error
                if (context.source != MqttDisconnectSource.USER) {
                    log.error("Not connected to the broker", context.cause)
                }
            }

        if (url.scheme == "ssl") {
            builder.sslConfig().keyManagerFactory(keyManagerFactory()).applySslConfig()
        }

        return Mqtt5ClientManager(builder.buildBlocking().config)
    }

    /**
     * The channel on which the messages will be sent.
     *
     * @return the message channel
     */
    @Bean
    fun mqttInputChannel(): MessageChannel = PublishSubscribeChannel()

    /**
     * The message producer that subscribes to the topic once the client is connected.
     * This is called a producer because it produces messages to the MessageChannel.
     *
     * @param mqttClientManager the owner of the MQTT client
     * @param mqttInputChannel the channel on which the messages will be sent
     * @return the message producer
     */
    @Bean
    fun inbound(mqttClientManager: Mqtt5ClientManager, mqttInputChannel: MessageChannel): MessageProducer =
        Mqtt5MessageDrivenChannelAdapter(mqttClientManager, mqttTopic).apply {
            setPayloadType(ByteArray::class.java)
            setQos(MqttQos.AT_MOST_ONCE)
            setOutputChannel(mqttInputChannel)
        }

    /**
     * The key manager that presents the client certificate.
     */
    private fun keyManagerFactory(): KeyManagerFactory {

        val password = certificatePassword.toCharArray()

        val keyStore = KeyStore.getInstance("PKCS12")
        FileInputStream(certificate).use { keyStore.load(it, password) }

        return KeyManagerFactory.getInstance(KeyManagerFactory.getDefaultAlgorithm())
            .apply { init(keyStore, password) }
    }

}
