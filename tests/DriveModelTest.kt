import de.xoquox.miniauto.*
import kotlin.math.abs

fun near(actual: Double, expected: Double, delta: Double=0.00001) { check(abs(actual-expected)<delta) { "$actual statt $expected" } }
fun main() {
    fun battery(n: Long, watts: Double, boot: String="b") = BatterySample(boot,n,0,watts,50.0)
    val model=DriveModel(TripState("test"))
    for(i in 0L..3600) model.battery(battery(i,1000.0),i*1000)
    near(model.trip.dischargeWh,1000.0)
    near(model.trip.chargeWh,0.0)
    model.battery(battery(3600,1000.0),3601000) // identische Sequenz
    near(model.trip.dischargeWh,1000.0)
    model.battery(battery(3601,1000.0),3700000) // Lücke: keine Energie erfinden
    near(model.trip.dischargeWh,1000.0)
    model.battery(battery(1,1000.0,"reboot"),3701000)
    near(model.trip.dischargeWh,1000.0)
    model.battery(battery(2,1000.0,"reboot"),3702000)
    near(model.trip.dischargeWh,1000.0+1000.0/3600)
    val charge=DriveModel(TripState("charge"))
    for(i in 0L..3600) charge.battery(battery(i,-1000.0),i*1000)
    near(charge.trip.chargeWh,1000.0)
    val crossing=DriveModel(TripState("cross"))
    crossing.battery(battery(0,1000.0),0); crossing.battery(battery(1,-1000.0),1000)
    near(crossing.trip.chargeWh,1000.0/14400); near(crossing.trip.dischargeWh,1000.0/14400)
    val gps=DriveModel(TripState("gps"))
    for(i in 0L..20) gps.gps(GpsFix(i*1000,48.0+i*0.000001,9.0,5.0,0.0),i*1000)
    near(gps.trip.distanceM,0.0); check(gps.stationary(20000)); check(!gps.stationary(24000))
    val driving=DriveModel(TripState("driving"))
    for(i in 0L..100) {
        check(driving.gps(GpsFix(i*1000,48.0+i*8/111194.9,9.0,3.0,8.0),i*1000))
        driving.battery(battery(i,1600.0),i*1000)
    }
    near(driving.trip.distanceM,800.0,0.1)
    near(driving.consumptionWhKm()!!,1600.0/8/3.6,0.01)
    val before=driving.trip.distanceM
    driving.gps(GpsFix(110000,49.0,9.0,3.0,8.0),110000) // keine Luftlinie über Lücke
    near(driving.trip.distanceM,before)
    check(!driving.gps(GpsFix(111000,52.0,9.0,3.0,8.0),111000))
    near(driving.trip.distanceM,before)
    check(!driving.gps(GpsFix(111000,52.0,9.0,3.0,8.0),120000))
    check(!driving.gps(GpsFix(121000,Double.NaN,9.0,3.0,8.0),121000))
    check(driving.rangeKm(50.0,null,0.0,100.0)==null)
    near(driving.rangeKm(50.0,4000.0,200.0,100.0)!!,18.0)
    check(driving.rangeKm(50.0,4000.0,4000.0,100.0)==null)
    check(driving.rangeKm(50.0,4000.0,0.0,0.0)==null)
    println("Fahrmodell: Energie, Laden, Vorzeichenwechsel, Duplikat, Lücke, Reboot, GPS-Drift, Ausreißer und Reichweite geprüft")
}
