package de.xoquox.miniauto

import kotlin.math.*

data class GpsFix(val timeMs: Long, val latitude: Double, val longitude: Double,
                  val accuracyM: Double, val speedMps: Double)
data class BatterySample(val bootId: String, val sequence: Long, val ageMs: Long,
                         val powerW: Double?, val socPercent: Double?)
data class TripState(val id: String, var distanceM: Double = 0.0,
                     var dischargeWh: Double = 0.0, var chargeWh: Double = 0.0,
                     var standingWh: Double = 0.0, var matchedM: Double = 0.0,
                     var matchedWh: Double = 0.0, var incomplete: Boolean = false)

class DriveModel(val trip: TripState) {
    private var anchor: GpsFix? = null
    private var power: BatterySample? = null
    private var powerAt = 0L
    private var powerDistance = trip.distanceM
    private var movingAtPower = false
    private var stillSince: Long? = null
    var lastGps: GpsFix? = null; private set
    var lastGpsAccepted = false; private set

    fun gps(fix: GpsFix, nowMs: Long): Boolean {
        val valid = listOf(fix.latitude, fix.longitude, fix.accuracyM, fix.speedMps).all { it.isFinite() } &&
            fix.latitude in -90.0..90.0 && fix.longitude in -180.0..180.0 &&
            fix.accuracyM in 0.0..25.0 && fix.speedMps in 0.0..30.0 && nowMs-fix.timeMs in 0..3000
        if (!valid) { invalidateGps(); return false }
        val before = anchor
        if (before != null && fix.timeMs <= before.timeMs) { invalidateGps(); return false }
        lastGps = fix
        lastGpsAccepted = true
        val dt = if (before == null) 0.0 else (fix.timeMs-before.timeMs)/1000.0
        if (fix.speedMps < 1.0/3.6) {
            if (stillSince == null || dt > 3.0) stillSince = fix.timeMs
        } else stillSince = null
        anchor = fix
        if (before == null || dt > 5.0) { if (before != null) trip.incomplete = true; return true }
        val distance = haversine(before, fix)
        val plausible = abs(fix.speedMps-before.speedMps)/dt <= 5.0 &&
            distance <= max(before.speedMps, fix.speedMps)*dt + max(before.accuracyM, fix.accuracyM)*2 &&
            distance/dt <= 30.0
        if (!plausible) { invalidateGps(); return false }
        // Positionsdrift im Stand nie zählen; keine Luftlinie über GPS-Lücken.
        if (fix.speedMps >= 0.8 && before.speedMps >= 0.8 && distance >= 0.5) trip.distanceM += distance
        return true
    }

    fun invalidateGps() {
        anchor = null
        lastGpsAccepted = false
        stillSince = null
        trip.incomplete = true
        movingAtPower = false
    }

    fun gpsFresh(nowMs: Long): Boolean = lastGpsAccepted && lastGps?.let { nowMs-it.timeMs in 0..3000 } == true
    fun stationary(nowMs: Long): Boolean = gpsFresh(nowMs) && stillSince?.let { nowMs-it >= 3000 } == true

    fun battery(sample: BatterySample, nowMs: Long) {
        val watts = sample.powerW
        if (watts == null || !watts.isFinite() || abs(watts) > 48000 || sample.ageMs !in 0..4999) {
            power = null
            return
        }
        val previous = power
        // Gleiche Messung nie zweimal integrieren. Rückläufige Sequenz ohne Bootwechsel verwerfen.
        if (previous != null && previous.bootId == sample.bootId && sample.sequence <= previous.sequence) return
        val effectiveTime = nowMs-sample.ageMs
        val dt = (effectiveTime-powerAt)/1000.0
        val moving = sample.ageMs<=1000 && gpsFresh(nowMs) && (lastGps?.speedMps ?: 0.0) >= 0.8
        if (previous != null && previous.bootId == sample.bootId && dt > 0 && dt <= 2.5) {
            val a = previous.powerW!!
            val b = watts
            // Bei Vorzeichenwechsel linearen Nulldurchgang getrennt integrieren.
            val discharge: Double
            val charge: Double
            if (a*b < 0) {
                val ratio = abs(a)/(abs(a)+abs(b))
                discharge = (max(0.0,a)*ratio + max(0.0,b)*(1-ratio))*dt/7200
                charge = (max(0.0,-a)*ratio + max(0.0,-b)*(1-ratio))*dt/7200
            } else {
                discharge = (max(0.0,a)+max(0.0,b))*dt/7200
                charge = (max(0.0,-a)+max(0.0,-b))*dt/7200
            }
            trip.dischargeWh += discharge
            trip.chargeWh += charge
            val distance = trip.distanceM-powerDistance
            if (moving && movingAtPower && distance > 0.0 && distance <= 75.0) {
                trip.matchedM += distance
                trip.matchedWh += discharge // konservativ: Laden nicht als bestätigte Rekuperation abziehen
            } else if (stationary(nowMs)) trip.standingWh += discharge
        } else if (previous != null) trip.incomplete = true
        power = sample
        powerAt = effectiveTime
        powerDistance = trip.distanceM
        movingAtPower = moving
    }

    fun pause() { power = null; invalidateGps() }
    fun consumptionWhKm(): Double? = if (trip.matchedM >= 500 && trip.matchedWh > 0) trip.matchedWh*1000/trip.matchedM else null

    fun rangeKm(soc: Double?, usableWh: Double?, reserveWh: Double, startWhKm: Double?): Double? {
        if (soc == null || !soc.isFinite() || soc !in 0.0..100.0 || usableWh == null || !usableWh.isFinite() || usableWh <= 0 || !reserveWh.isFinite() || reserveWh < 0 || reserveWh >= usableWh) return null
        // Kein Lernmodell aus einer kurzen Fahrt: zunächst ausdrücklich konfigurierter Startwert.
        val consumption = startWhKm ?: return null
        if (!consumption.isFinite() || consumption <= 0) return null
        return max(0.0, usableWh*soc/100-reserveWh)/consumption
    }

    private fun haversine(a: GpsFix, b: GpsFix): Double {
        val lat1 = Math.toRadians(a.latitude); val lat2 = Math.toRadians(b.latitude)
        val x = sin((lat2-lat1)/2).pow(2) + cos(lat1)*cos(lat2)*sin(Math.toRadians(b.longitude-a.longitude)/2).pow(2)
        return 6371000*2*asin(sqrt(x.coerceIn(0.0,1.0)))
    }
}
