package de.xoquox.miniauto

data class RadioUpload(val tripId: String,val distanceM: Double,val gpsValid: Boolean,
    val gpsAgeMs: Long?,val speedMps: Double?,val accuracyM: Double?,val capturedAtMs: Long)
