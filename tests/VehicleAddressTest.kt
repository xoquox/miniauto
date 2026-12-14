import de.xoquox.miniauto.VehicleApi

fun main() {
    for (value in listOf("192.168.50.1","192.168.1.10","10.0.0.1","172.16.0.1","172.31.255.254")) check(VehicleApi.validAddress(value))
    for (value in listOf("8.8.8.8","127.0.0.1","172.15.0.1","172.32.0.1","192.168.256.1","192.168.01.1","192.168.1","192.168.1.1:80","http://192.168.1.1","192.168.1.1@beispiel.de","192.168.1.1/path","beispiel.de","::1","")) check(!VehicleApi.validAddress(value))
    println("Tatsächliche VehicleApi-Adressprüfung: private IPv4-Ziele, Grenzwerte und Abweisung fremder/mehrdeutiger Ziele bestanden")
}
