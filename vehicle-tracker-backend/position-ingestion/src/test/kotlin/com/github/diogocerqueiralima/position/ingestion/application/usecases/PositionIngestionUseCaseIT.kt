package com.github.diogocerqueiralima.position.ingestion.application.usecases

import com.github.diogocerqueiralima.position.ingestion.PositionIngestionApplication
import com.github.diogocerqueiralima.schema.proto.FixType
import com.hivemq.client.mqtt.MqttGlobalPublishFilter
import com.hivemq.client.mqtt.datatypes.MqttQos
import com.hivemq.client.mqtt.mqtt5.Mqtt5Client
import org.springframework.boot.runApplication
import org.springframework.core.io.ClassPathResource
import org.testcontainers.containers.GenericContainer
import org.testcontainers.junit.jupiter.Container
import org.testcontainers.junit.jupiter.Testcontainers
import org.testcontainers.utility.DockerImageName
import java.util.concurrent.TimeUnit
import kotlin.test.Test
import kotlin.test.assertEquals
import kotlin.test.assertNotNull
import com.github.diogocerqueiralima.schema.proto.Position as PositionMessage

private const val MQTT_PORT = 1883
private const val TOPIC = "devices/integration-test/position"

/**
 * Runs the whole application in replay mode against a real MQTT broker.
 */
@Testcontainers
class PositionIngestionUseCaseIT {

    companion object {

        @Container
        @JvmStatic
        val broker: GenericContainer<*> =
            GenericContainer(DockerImageName.parse("docker.io/library/eclipse-mosquitto:2.0.23"))
                .withCommand("mosquitto", "-c", "/mosquitto-no-auth.conf")
                .withExposedPorts(MQTT_PORT)

    }

    @Test
    fun `publishes every position of the replay file to the broker`() {

        val subscriber = Mqtt5Client.builder()
            .serverHost(broker.host)
            .serverPort(broker.getMappedPort(MQTT_PORT))
            .buildBlocking()

        subscriber.connect()

        try {
            subscriber.publishes(MqttGlobalPublishFilter.ALL).use { publishes ->

                // 1. Subscribe before starting, because the application publishes while it starts
                subscriber.subscribeWith().topicFilter(TOPIC).qos(MqttQos.AT_LEAST_ONCE).send()

                // 2. The application returns from starting after the last position, as the replay does not loop
                runApplication<PositionIngestionApplication>(
                    "--mqtt.url=tcp://${broker.host}:${broker.getMappedPort(MQTT_PORT)}",
                    "--mqtt.client-id=position-ingestion-integration-test",
                    "--mqtt.topic=$TOPIC",
                    "--ingestion.mode=replay",
                    "--ingestion.loop=false",
                    "--ingestion.report-interval=100ms",
                    "--ingestion.replay.file=${ClassPathResource("replay.json").file.absolutePath}"
                ).close()

                // 3. Read one message per position of the file, and nothing after them
                val messages = List(4) {
                    val publish = publishes.receive(5, TimeUnit.SECONDS)
                    assertNotNull(publish.orElse(null), "message ${it + 1} did not arrive")
                    PositionMessage.parseFrom(publish.get().payloadAsBytes)
                }

                assertEquals(false, publishes.receive(500, TimeUnit.MILLISECONDS).isPresent)

                // 4. The messages keep the order of the file, one report interval apart
                assertEquals(listOf(38.7075, 41.1579, 37.0194, 0.0), messages.map { it.latitude })
                assertEquals(listOf(-9.1364, -8.6291, -7.9304, 0.0), messages.map { it.longitude })
                assertEquals(listOf(9, 11, 4, 0), messages.map { it.satelliteCount })
                assertEquals(
                    listOf(FixType.FIX_3D, FixType.FIX_3D, FixType.FIX_2D, FixType.NO_FIX),
                    messages.map { it.fixType }
                )
                assertEquals(List(3) { 100L }, messages.zipWithNext { a, b -> b.timestamp - a.timestamp })
            }
        } finally {
            subscriber.disconnect()
        }
    }

}
