package com.github.diogocerqueiralima.fake.position.ingestion.domain.model

/**
 * A location reported by the simulated device.
 * It has no timestamp, because that is set from the simulated clock when the location is published.
 *
 * @property latitude latitude in decimal degrees, between -90 and 90
 * @property longitude longitude in decimal degrees, between -180 and 180
 * @property altitude altitude in meters
 * @property speed speed over ground in knots
 * @property heading course over ground in degrees
 * @property satelliteCount number of satellites used for the fix
 * @property hdop horizontal dilution of precision
 * @property vdop vertical dilution of precision
 * @property pdop position dilution of precision
 * @property fixType type of GPS fix
 * @throws IllegalArgumentException if the latitude or the longitude is out of range
 */
data class Location(
    val latitude: Double,
    val longitude: Double,
    val altitude: Double,
    val speed: Double,
    val heading: Double,
    val satelliteCount: Int,
    val hdop: Double,
    val vdop: Double,
    val pdop: Double,
    val fixType: FixType
) {

    init {
        require(latitude in -90.0..90.0) { "latitude must be between -90 and 90, but was $latitude" }
        require(longitude in -180.0..180.0) { "longitude must be between -180 and 180, but was $longitude" }
    }

}
