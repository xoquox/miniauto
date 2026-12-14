package de.xoquox.miniauto

import android.content.Context
import android.net.ConnectivityManager
import android.net.NetworkCapabilities
import android.os.SystemClock
import org.json.JSONObject
import java.net.HttpURLConnection
import java.net.URL
import java.util.UUID

data class Telemetry(val deviceId: String, val bootId: String, val sequence: Long,
    val demo: Boolean, val ageMs: Long?, val state: String, val voltageV: Double?,
    val currentA: Double?, val powerW: Double?, val soc: Double?, val temperatureC: Double?,
    val replayValid: Boolean, val replaySpeed: Double?, val rangeKm: Double?=null,
    val rangeValid: Boolean=false,val rangeState: String="unsupported",val rangeBasis: String="",val computer: JSONObject?=null)

class VehicleApi(private val context: Context) {
    private data class RadioSession(val bootId: String,val csrf: String,val token: String,var sequence: Long=0)
    private var radioSession: RadioSession?=null
    private var digest: DigestAuth?=null
    private var digestCount=0
    private var authAddress="";private var authUser="";private var authPassword=""
    private fun open(address: String,path: String): HttpURLConnection {
        require(validAddress(address))
        val debug=context.applicationInfo.flags and android.content.pm.ApplicationInfo.FLAG_DEBUGGABLE!=0
        require(debug || address=="192.168.50.1")
        val cm=context.getSystemService(ConnectivityManager::class.java)
        val network=cm.allNetworks.firstOrNull { cm.getNetworkCapabilities(it)?.let { c -> c.hasTransport(NetworkCapabilities.TRANSPORT_WIFI)||c.hasTransport(NetworkCapabilities.TRANSPORT_ETHERNET) }==true }
            ?: error("WLAN oder Ethernet zum Waveshare verbinden")
        return (network.openConnection(URL("http://$address$path")) as HttpURLConnection).apply {
            connectTimeout=1500;readTimeout=1500;instanceFollowRedirects=false
            setRequestProperty("Connection","close");setRequestProperty("Accept","application/json")
        }
    }
    private fun authenticated(address: String,path: String,user: String,password: String,body: JSONObject?=null,headers: Map<String,String> = emptyMap()): JSONObject {
        if (address!=authAddress || user!=authUser || password!=authPassword) {
            authAddress=address;authUser=user;authPassword=password;digest=null;digestCount=0;radioSession=null
        }
        repeat(2) { attempt ->
            val connection=open(address,path)
            try {
                connection.requestMethod=if(body==null) "GET" else "POST"
                digest?.let { connection.setRequestProperty("Authorization",it.authorization(connection.requestMethod,path,user,password,++digestCount)) }
                headers.forEach { (key,value) -> connection.setRequestProperty(key,value) }
                if(body!=null) {
                    val bytes=body.toString().toByteArray(Charsets.UTF_8);require(bytes.size<=1024)
                    connection.doOutput=true;connection.setRequestProperty("Content-Type","application/json");connection.setFixedLengthStreamingMode(bytes.size)
                    connection.outputStream.use { it.write(bytes) }
                }
                val code=connection.responseCode
                val bytes=(if(code<400) connection.inputStream else connection.errorStream)?.use { it.readBytesLimited(16384) } ?: ByteArray(0)
                if(code==401 && attempt==0) {
                    digest=DigestAuth.parse(connection.getHeaderField("WWW-Authenticate") ?: error("Wartungsanmeldung fehlt"));digestCount=0
                } else {
                    if(code==401) {radioSession=null;throw SecurityException("Web-Benutzer oder Kennwort falsch")}
                    if(code==403 || code==409) radioSession=null
                    check(code in 200..202) { "Fahrtübertragung: HTTP $code" }
                    return JSONObject(String(bytes,Charsets.UTF_8))
                }
            } finally { connection.disconnect() }
        }
        error("Wartungsanmeldung fehlgeschlagen")
    }
    fun sendRadio(address: String,bootId: String,user: String,password: String,sample: RadioUpload) {
        if(radioSession?.bootId!=bootId || address!=authAddress || user!=authUser || password!=authPassword) radioSession=null
        if(radioSession==null) {
            val status=authenticated(address,"/maintenance/v1/status",user,password)
            require(status.getString("boot_id")==bootId) { "Gerät wurde neu gestartet" }
            val csrf=status.getString("csrf_token")
            val opened=authenticated(address,"/api/v1/radio-session",user,password,JSONObject().put("schema_version",1).put("request_id",UUID.randomUUID().toString()),mapOf("X-MiniAuto-CSRF" to csrf))
            require(opened.getString("boot_id")==bootId)
            radioSession=RadioSession(bootId,csrf,opened.getString("session_id"))
        }
        val session=radioSession ?: error("Fahrtsitzung fehlt")
        val age=sample.gpsAgeMs?.plus((SystemClock.elapsedRealtime()-sample.capturedAtMs).coerceAtLeast(0))
        val valid=sample.gpsValid && age!=null && age in 0..3000
        val body=JSONObject().put("schema_version",1).put("server_boot_id",bootId).put("trip_id",sample.tripId)
            .put("sequence",++session.sequence).put("distance_m",sample.distanceM).put("gps_valid",valid)
            .put("gps_age_ms",if(valid) age else JSONObject.NULL).put("speed_mps",if(valid) sample.speedMps else JSONObject.NULL).put("accuracy_m",if(valid) sample.accuracyM else JSONObject.NULL)
        authenticated(address,"/api/v1/radio-telemetry",user,password,body,mapOf("X-MiniAuto-CSRF" to session.csrf,"X-MiniAuto-Radio-Session" to session.token))
    }
    private fun java.io.InputStream.readBytesLimited(maximum: Int): ByteArray {
        val result=java.io.ByteArrayOutputStream();val buffer=ByteArray(1024)
        while(result.size()<=maximum) {val count=read(buffer,0,minOf(buffer.size,maximum+1-result.size()));if(count<0)break;result.write(buffer,0,count)}
        check(result.size()<=maximum) { "Geräteantwort zu groß" };return result.toByteArray()
    }
    fun read(address: String = "192.168.50.1"): Telemetry {
        require(validAddress(address)) { "Bitte eine lokale IPv4-Adresse des Waveshare eingeben" }
        val debug = context.applicationInfo.flags and android.content.pm.ApplicationInfo.FLAG_DEBUGGABLE != 0
        require(debug || address == "192.168.50.1") { "Heimnetz-Testadresse benötigt die Debug-APK" }
        val host = address
        val url = URL("http://$host/api/v1/telemetry")
        val cm = context.getSystemService(ConnectivityManager::class.java)
        val network = cm.allNetworks.firstOrNull {
            cm.getNetworkCapabilities(it)?.let { caps -> caps.hasTransport(NetworkCapabilities.TRANSPORT_WIFI) || caps.hasTransport(NetworkCapabilities.TRANSPORT_ETHERNET) } == true
        } ?: throw IllegalStateException("WLAN oder Ethernet zum Waveshare verbinden")
        val connection = (network?.openConnection(url) ?: url.openConnection()) as HttpURLConnection
        try {
            connection.connectTimeout = 1500; connection.readTimeout = 1500
            connection.instanceFollowRedirects = false
            connection.setRequestProperty("Accept","application/json")
            // Bei 1-Hz-Abfragen keine ungenutzten TCP-Verbindungen in mehreren
            // netzgebundenen Android-Verbindungspools am ESP offen halten.
            connection.setRequestProperty("Connection","close")
            if (connection.responseCode != 200) error("Fahrzeug-API: HTTP ${connection.responseCode}")
            if (connection.contentLength > 4096) error("Antwort überschreitet 4096 Byte")
            val bytes = connection.inputStream.use { stream ->
                val out = java.io.ByteArrayOutputStream()
                val buffer = ByteArray(1024)
                while (out.size() <= 4096) {
                    val count = stream.read(buffer,0,minOf(buffer.size,4097-out.size()))
                    if (count < 0) break
                    out.write(buffer,0,count)
                }
                out.toByteArray()
            }
            if (bytes.size > 4096) error("Antwort überschreitet 4096 Byte")
            val obj = JSONObject(String(bytes, Charsets.UTF_8))
            fun integer(json: JSONObject, key: String): Long {
                val value=json.get(key)
                require(value is Int || value is Long)
                return (value as Number).toLong()
            }
            if (integer(obj,"schema_version") != 1L) error("API-Version nicht unterstützt")
            if (obj.getBoolean("demo")) error("Simulator-Daten sind in dieser App nicht zugelassen")
            fun id(key: String) = (obj.get(key) as String).also { require(it.length in 1..64) }
            val battery = obj.getJSONObject("battery")
            val source = battery.getString("source")
            require(source == "kg140f")
            fun number(json: JSONObject, key: String, min: Double, max: Double): Double? {
                if (json.isNull(key)) return null
                return (json.get(key) as Number).toDouble().also { require(it.isFinite() && it in min..max) }
            }
            val age = if (battery.isNull("age_ms")) null else integer(battery,"age_ms").also { require(it >= 0) }
            val sequence = integer(obj,"sequence").also { require(it in 0..9007199254740991L) }
            integer(obj,"uptime_ms").also { require(it>=0) }
            val state = battery.getString("state").also { require(it in listOf("fresh","stale","disconnected","unavailable")) }
            val range=obj.optJSONObject("range")
            val rangeKm=range?.let { number(it,"estimated_km",0.0,1000.0) }
            return Telemetry(id("device_id"),id("boot_id"),sequence,false,age,state,
                number(battery,"voltage_v",0.0,120.0),number(battery,"current_a",-400.0,400.0),
                number(battery,"power_w",-48000.0,48000.0),number(battery,"soc_percent",0.0,100.0),
                number(battery,"temperature_c",-100.0,150.0),
                false,null,
                rangeKm,range?.optBoolean("valid",false)==true && rangeKm!=null,
                range?.optString("state","unsupported") ?: "unsupported",range?.optString("basis","") ?: "",obj.optJSONObject("computer"))
        } finally { connection.disconnect() }
    }
    companion object {
        fun validAddress(value: String): Boolean {
            val parts=value.split('.')
            if(parts.size!=4 || parts.any { it.isEmpty() || it.length>3 || it.any { c -> c !in '0'..'9' } || (it.length>1 && it[0]=='0') }) return false
            val p=parts.map { it.toInt() }
            if(p.any { it !in 0..255 }) return false
            return p[0]==10 || (p[0]==172 && p[1] in 16..31) || (p[0]==192 && p[1]==168)
        }
    }
}
