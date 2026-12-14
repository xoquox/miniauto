package de.xoquox.miniauto

import android.Manifest
import android.app.Activity
import android.app.AlertDialog
import android.content.Intent
import android.content.pm.PackageManager
import android.graphics.Color
import android.graphics.Typeface
import android.graphics.drawable.ColorDrawable
import android.location.Location
import android.location.LocationListener
import android.location.LocationManager
import android.os.Build
import android.os.Bundle
import android.os.Handler
import android.os.Looper
import android.os.SystemClock
import android.view.Gravity
import android.view.View
import android.view.WindowManager
import android.widget.*
import java.text.SimpleDateFormat
import java.util.Date
import java.util.Locale
import java.util.concurrent.Executors

class MainActivity : Activity(), LocationListener {
    private val main = Handler(Looper.getMainLooper())
    private val worker = Executors.newSingleThreadExecutor()
    private val prefs by lazy { getSharedPreferences("settings",MODE_PRIVATE) }
    private val api by lazy { VehicleApi(this) }
    private val secretStore by lazy { DeviceSecret(this) }
    private var radioPassword: String?=null
    private var radioState="Fahrtübertragung ausgeschaltet"
    private var radioRetryAt=0L
    private var radioFailures=0
    private lateinit var store: TripStore
    private lateinit var model: DriveModel
    private lateinit var root: LinearLayout
    private lateinit var values: List<TextView>
    private lateinit var extra: TextView
    private lateinit var status: TextView
    private lateinit var badge: TextView
    private lateinit var reset: Button
    private var active = false
    private var generation = 0
    private var fetching = false
    private var retryAt = 0L
    private var failures = 0
    private var telemetry: Telemetry? = null
    private var sampleObservedAt = 0L
    private var errorText = "Noch keine Verbindung"
    private var lastNetworkError = "Keiner"
    private var savedAt = 0L
    private var telemetryAt=0L
    private var tileMetrics=DashboardMetric.defaults
    private val accent = Color.rgb(69,217,186)
    private val muted = Color.rgb(163,180,190)
    private val ticker = object : Runnable {
        override fun run() {
            if (!active) return
            poll()
            render()
            val now = SystemClock.elapsedRealtime()
            if (now-savedAt >= 5000) { store.save(model.trip); savedAt = now }
            main.postDelayed(this,1000)
        }
    }

    override fun onCreate(state: Bundle?) {
        super.onCreate(state)
        prefs.edit().remove("demo").remove("usable_wh").remove("reserve_wh").remove("start_wh_km").apply()
        radioPassword=secretStore.load()
        store = TripStore(this,false)
        model = DriveModel(store.load())
        createDashboard()
    }

    private fun dp(value: Int) = (value*resources.displayMetrics.density).toInt()
    private fun isDebugBuild() = (applicationInfo.flags and android.content.pm.ApplicationInfo.FLAG_DEBUGGABLE)!=0
    private fun text(label: String, size: Float, color: Int = Color.WHITE) = TextView(this).apply {
        text=label; textSize=size; setTextColor(color); gravity=Gravity.CENTER_VERTICAL
        setPadding(dp(8),dp(4),dp(8),dp(4))
    }
    private fun button(label: String, action: () -> Unit) = Button(this).apply {
        text=label; textSize=16f; isAllCaps=false; setTextColor(Color.WHITE)
        background=ColorDrawable(Color.rgb(31,46,54)); minHeight=dp(56)
        setPadding(dp(16),dp(6),dp(16),dp(6)); setOnClickListener { action() }
    }

    private fun createDashboard() {
        root = LinearLayout(this).apply {
            orientation=LinearLayout.VERTICAL; setBackgroundColor(Color.rgb(8,12,16))
            setPadding(dp(16),dp(8),dp(16),dp(8))
        }
        // Insets auch unter targetSdk 36 beachten, keine verdeckten Werte hinter Systemleisten.
        root.setOnApplyWindowInsetsListener { view, insets ->
            view.setPadding(dp(16)+insets.systemWindowInsetLeft,dp(8)+insets.systemWindowInsetTop,
                dp(16)+insets.systemWindowInsetRight,dp(8)+insets.systemWindowInsetBottom)
            insets
        }
        badge=text("MINI AUTO",16f,accent)
        root.addView(badge,LinearLayout.LayoutParams(-1,dp(36)))
        val count=prefs.getInt("tile_count",5).coerceIn(4,5)
        tileMetrics=(0 until count).map {DashboardMetric.from(prefs.getString("tile_$it",null),it)}
        val wide=resources.configuration.orientation==android.content.res.Configuration.ORIENTATION_LANDSCAPE
        val columns=if(wide)count else 2
        val tiles=GridLayout(this).apply {columnCount=columns;rowCount=(count+columns-1)/columns}
        values=tileMetrics.mapIndexed {index,metric ->
            val tile=LinearLayout(this).apply {
                orientation=LinearLayout.VERTICAL;setPadding(dp(8),dp(8),dp(8),dp(8))
                setBackgroundColor(Color.rgb(17,26,32))
            }
            tile.addView(text(metric.title,16f,muted).apply {maxLines=2;setAutoSizeTextTypeUniformWithConfiguration(11,16,1,android.util.TypedValue.COMPLEX_UNIT_SP)},LinearLayout.LayoutParams(-1,dp(52)))
            val value=text("—",64f).apply {typeface=Typeface.create("sans-serif-light",Typeface.NORMAL);maxLines=2;setAutoSizeTextTypeUniformWithConfiguration(18,64,1,android.util.TypedValue.COMPLEX_UNIT_SP);contentDescription=metric.title}
            tile.addView(value,LinearLayout.LayoutParams(-1,0,1f))
            tiles.addView(tile,GridLayout.LayoutParams(GridLayout.spec(index/columns,1f),GridLayout.spec(index%columns,1f)).apply {width=0;height=0;setMargins(dp(3),dp(3),dp(3),dp(3))})
            value
        }
        root.addView(tiles,LinearLayout.LayoutParams(-1,0,1f))
        extra=text("Spannung —    Temperatur —    Verbrauch —",17f,muted)
        extra.minHeight=dp(48)
        root.addView(extra,LinearLayout.LayoutParams(-1,-2))
        status=text("Keine Verbindung · GPS unbekannt",14f,muted)
        status.minHeight=dp(42)
        root.addView(status,LinearLayout.LayoutParams(-1,-2))
        reset=button("Fahrt zurücksetzen") { confirmReset() }
        val bottom=LinearLayout(this).apply {gravity=Gravity.END or Gravity.BOTTOM}
        bottom.addView(reset,LinearLayout.LayoutParams(0,dp(56),1f))
        bottom.addView(button("⚙ Einstellungen") { settings() },LinearLayout.LayoutParams(dp(190),dp(56)))
        root.addView(bottom,LinearLayout.LayoutParams(-1,dp(56)))
        setContentView(root)
        render()
    }

    override fun onResume() {
        super.onResume(); active=true; generation++; retryAt=0
        window.addFlags(WindowManager.LayoutParams.FLAG_KEEP_SCREEN_ON)
        startGps(); main.post(ticker)
    }
    override fun onPause() {
        active=false; generation++; main.removeCallbacks(ticker)
        getSystemService(LocationManager::class.java).removeUpdates(this)
        model.pause(); store.save(model.trip)
        window.clearFlags(WindowManager.LayoutParams.FLAG_KEEP_SCREEN_ON)
        super.onPause()
    }
    override fun onDestroy() { worker.shutdownNow(); store.close(); super.onDestroy() }

    private fun startGps() {
        if (checkSelfPermission(Manifest.permission.ACCESS_FINE_LOCATION)!=PackageManager.PERMISSION_GRANTED) return
        val lm=getSystemService(LocationManager::class.java)
        try {
            if (lm.isProviderEnabled(LocationManager.GPS_PROVIDER)) lm.requestLocationUpdates(LocationManager.GPS_PROVIDER,1000,0f,this)
        } catch (_: SecurityException) { model.invalidateGps() }
    }
    override fun onLocationChanged(location: Location) {
        if (!active) return
        if (!location.hasAccuracy() || !location.hasSpeed()) { model.invalidateGps(); return }
        model.gps(GpsFix(location.elapsedRealtimeNanos/1000000,location.latitude,location.longitude,
            location.accuracy.toDouble(),location.speed.toDouble()),SystemClock.elapsedRealtime())
    }
    override fun onProviderDisabled(provider: String) { model.invalidateGps() }
    override fun onProviderEnabled(provider: String) {}
    @Deprecated("Plattformcallback")
    override fun onStatusChanged(provider: String?, status: Int, extras: Bundle?) {}

    private fun poll() {
        if (fetching || SystemClock.elapsedRealtime()<retryAt) return
        fetching=true
        val run=generation
        val requestedAddress=prefs.getString("device_address","192.168.50.1") ?: "192.168.50.1"
        val now=SystemClock.elapsedRealtime();val fix=model.lastGps
        val radioSample=RadioUpload(model.trip.id,model.trip.distanceM,model.gpsFresh(now),fix?.let { now-it.timeMs },fix?.speedMps,fix?.accuracyM,now)
        val radioEnabled= prefs.getBoolean("radio_enabled",false)
        val password=radioPassword;val username=prefs.getString("radio_username","wartung") ?: "wartung"
        val transfer=radioEnabled && password!=null && now>=radioRetryAt
        if(!radioEnabled)radioState="Fahrtübertragung ausgeschaltet"
        else if(password==null)radioState="Fahrtübertragung: Web-Anmeldung fehlt"
        worker.execute {
            val result=runCatching { api.read(requestedAddress) }
            main.post {
                fetching=false
                if (!active || run!=generation) return@post
                result.onSuccess { next ->
                    val now=SystemClock.elapsedRealtime()
                    val old=telemetry
                    if (old!=null && next.bootId==old.bootId && next.sequence<old.sequence) {
                        errorText="Rückläufige Messsequenz"; return@onSuccess
                    }
                    if (old==null || next.bootId!=old.bootId || next.sequence!=old.sequence) sampleObservedAt=now-(next.ageMs ?: 15000)
                    else sampleObservedAt=minOf(sampleObservedAt,now-(next.ageMs ?: 15000))
                    telemetry=next; errorText=""; failures=0; retryAt=0
                    telemetryAt=now
                    render()
                }.onFailure {
                    lastNetworkError="${it.javaClass.simpleName}: ${it.message.orEmpty()}".replace('\n',' ').take(200)
                    errorText=when(it) {
                        is java.io.IOException -> "Verbindung zum Fahrzeug unterbrochen"
                        is SecurityException -> "Netzzugriff nicht freigegeben"
                        is IllegalStateException -> it.message ?: "Datenabfrage fehlgeschlagen"
                        else -> "Ungültige Fahrzeugantwort"
                    }
                    failures=minOf(failures+1,5)
                    retryAt=SystemClock.elapsedRealtime()+minOf(30000L,1000L shl (failures-1))
                    render()
                }
            }
            if(transfer && result.isSuccess && password!=null) {
                val sent=runCatching { api.sendRadio(requestedAddress,result.getOrThrow().bootId,username,password,radioSample) }
                main.post {
                    if(!active || run!=generation)return@post
                    sent.onSuccess {radioState="Fahrtübertragung aktiv";radioRetryAt=0;radioFailures=0}
                        .onFailure {radioState="Fahrtübertragung: ${it.message ?: it.javaClass.simpleName}";radioFailures=minOf(5,radioFailures+1);radioRetryAt=SystemClock.elapsedRealtime()+minOf(30000L,1000L shl (radioFailures-1))}
                }
            }
        }
    }

    private fun fmt(value: Double?, decimals: Int=1, unit: String=""): String = if(value==null || !value.isFinite()) "—" else String.format(Locale.GERMANY,"%.${decimals}f%s",value,unit)
    private fun render() {
        val now=SystemClock.elapsedRealtime()
        val data=telemetry
        val age=now-sampleObservedAt
        val fresh=data!=null && data.state=="fresh" && age in 0..4999 && errorText.isEmpty()
        val soc=if(fresh) data?.soc else null
        badge.text="MINI AUTO"
        val server=data?.computer?.takeIf {errorText.isEmpty() && now-telemetryAt in 0..4999}
        val trip=server?.optJSONObject("trip")
        fun n(obj: org.json.JSONObject?,key: String): Double? = obj?.let {if(it.isNull(key))null else it.optDouble(key).takeIf(Double::isFinite)}
        val power=if(fresh)data?.powerW else null
        fun consumption(v: Double?): String = if(prefs.getBoolean("consumption_kwh",false))fmt(v?.div(10),1," kWh/100 km") else fmt(v,0," Wh/km")
        values.forEachIndexed {i,view ->
            view.text=when(tileMetrics[i]) {
                DashboardMetric.SOC -> fmt(soc,0," %")
                DashboardMetric.RANGE -> fmt(if(fresh && data?.rangeValid==true)data.rangeKm else null,0," km")
                DashboardMetric.CURRENT -> if(power!=null && power<0)"Laden\n${fmt(-power,0," W")}" else if(model.stationary(now) && power!=null)fmt(power,0," W") else consumption(if(fresh)n(server,"current_wh_km")else null)
                DashboardMetric.DISTANCE -> fmt(n(trip,"distance_m")?.div(1000),1," km")
                DashboardMetric.TRIP_AVERAGE -> consumption(n(trip,"average_wh_km"))
                DashboardMetric.TOTAL_AVERAGE -> consumption(n(server,"total_average_wh_km"))
                DashboardMetric.DURATION -> n(trip,"duration_s")?.let {"${it.toInt()/3600}:%02d:%02d".format(it.toInt()/60%60,it.toInt()%60)} ?: "—"
                DashboardMetric.SPEED_AVERAGE -> fmt(n(trip,"average_kmh"),1," km/h")
                DashboardMetric.ENERGY -> fmt(n(trip,"discharge_wh"),0," Wh")
                DashboardMetric.POWER -> if(power!=null && power<0)"Laden\n${fmt(-power/1000,1," kW")}" else fmt(power?.div(1000),1," kW")
                DashboardMetric.VOLTAGE -> fmt(if(fresh)data?.voltageV else null,1," V")
                DashboardMetric.CURRENT_A -> fmt(if(fresh)data?.currentA else null,1," A")
                DashboardMetric.TEMPERATURE -> fmt(if(fresh)data?.temperatureC else null,0," °C")
            }
        }
        val tripNote=when(server?.optString("state")){"provisional_end"->"Letzte Fahrt · vorläufig beendet";"interrupted"->"Fahrt unterbrochen";"active"->"Aktuelle Fahrt";else->"Noch keine Fahrtübertragung"}
        val incomplete=trip?.optBoolean("incomplete",false)==true
        extra.text="$tripNote${if(incomplete)" · Daten unvollständig" else ""} · Ø ${consumption(n(trip,"average_wh_km"))}"
        val connection=if(errorText.isNotEmpty()) errorText else if(fresh) "Live · Messung aktuell" else if(data?.state=="unavailable") "Waveshare verbunden · keine gültige KG-Messung" else if(data==null) "Verbindung wird aufgebaut" else "Messung veraltet (${age.coerceAtLeast(0)/1000} s)"
        val gps=if(model.gpsFresh(now)) "GPS"+" ±${fmt(model.lastGps?.accuracyM,0," m")}" else if(checkSelfPermission(Manifest.permission.ACCESS_FINE_LOCATION)!=PackageManager.PERMISSION_GRANTED) "GPS-Berechtigung fehlt" else "GPS ohne gültigen Fix"
        val rangeHint=if(data?.rangeValid==true) when(data.rangeBasis){"learned"->" · Reichweite angelernt";"learning"->" · Reichweite Anlernphase";else->" · Reichweite Startwert"} else ""
        val transferHint=if(radioFailures>0) " · Fahrtübertragung gestört" else ""
        status.text="$connection · $gps$rangeHint$transferHint · ${SimpleDateFormat("HH:mm",Locale.GERMANY).format(Date())}"
        reset.visibility=if(prefs.getBoolean("reset_enabled",false)) View.VISIBLE else View.GONE
        reset.isEnabled=model.stationary(now)
    }

    private fun showDialog(dialog: AlertDialog) {
        dialog.show(); dialog.window?.setBackgroundDrawable(ColorDrawable(Color.rgb(24,33,40)))
    }
    private fun confirmReset() {
        if(!model.stationary(SystemClock.elapsedRealtime())) return
        showDialog(AlertDialog.Builder(this).setTitle("Aktuelle Fahrt abschließen?")
            .setMessage("Die Fahrt bleibt in der Historie. Anschließend beginnt ein neuer GPS-Fahrtzähler.")
            .setNegativeButton("Abbrechen",null).setPositiveButton("Fahrt abschließen") { _,_ ->
                if(model.stationary(SystemClock.elapsedRealtime())) {
                    runCatching { model=DriveModel(store.closeTrip(model.trip)) }.onFailure {
                        Toast.makeText(this,"Fahrthistorie voll. Export erforderlich; Fahrt bleibt erhalten.",Toast.LENGTH_LONG).show()
                    }
                }
                render()
            }.create())
    }

    private fun settings() {
        val panel=LinearLayout(this).apply { orientation=LinearLayout.VERTICAL; setPadding(dp(16),dp(8),dp(16),dp(8)) }
        val resetBox=CheckBox(this).apply { text="Taste Fahrt zurücksetzen anzeigen (nur bei GPS-Stillstand)"; isChecked=prefs.getBoolean("reset_enabled",false) }
        panel.addView(resetBox)
        panel.addView(text("Waveshare-Adresse: Hotspot 192.168.50.1 oder Heimnetz-IP aus der Weboberfläche.",16f))
        val deviceAddress=EditText(this).apply {
            setText(prefs.getString("device_address","192.168.50.1"));setTextColor(Color.WHITE)
            inputType=android.text.InputType.TYPE_CLASS_PHONE;minHeight=dp(48);isEnabled=isDebugBuild();panel.addView(this)
        }
        panel.addView(button("Android-WLAN-Einstellungen öffnen") { startActivity(Intent(android.provider.Settings.ACTION_WIFI_SETTINGS)) })
        panel.addView(text("Die Live-Reichweite berechnet der Waveshare auch bei ausgeschaltetem Radio. Referenz, Reserve und Lernen werden auf seiner Wartungsseite eingerichtet.",16f))
        panel.addView(button("Reichweitenmodell im Waveshare öffnen") {
            val address=deviceAddress.text.toString().trim()
            if(!VehicleApi.validAddress(address))deviceAddress.error="Lokale IPv4-Adresse eingeben"
            else runCatching {startActivity(Intent(Intent.ACTION_VIEW,android.net.Uri.parse("http://$address/#range")))}
                .onFailure {Toast.makeText(this,"Kein Browser für die Wartungsseite verfügbar",Toast.LENGTH_LONG).show()}
        })
        val radioBox=CheckBox(this).apply {text="GPS-Fahrtstrecke an den Waveshare übertragen";isChecked=prefs.getBoolean("radio_enabled",false);panel.addView(this)}
        panel.addView(text("Dafür einmal die Web-Anmeldung des Waveshare eingeben. Das Kennwort wird mit dem Android-Keystore verschlüsselt gespeichert. Übertragen werden Fahrt-ID, Weg, Geschwindigkeit und GPS-Gültigkeit, keine Koordinaten.",14f,muted))
        val radioUser=EditText(this).apply {setText(prefs.getString("radio_username","wartung"));hint="Web-Benutzer";minHeight=dp(48);setTextColor(Color.WHITE);panel.addView(this)}
        val radioPass=EditText(this).apply {hint=if(radioPassword==null)"Web-Kennwort eingeben" else "Kennwort gespeichert; leer = behalten";inputType=android.text.InputType.TYPE_CLASS_TEXT or android.text.InputType.TYPE_TEXT_VARIATION_PASSWORD;minHeight=dp(48);setTextColor(Color.WHITE);panel.addView(this)}
        panel.addView(text("Hauptkacheln",20f,accent))
        val countChoice=Spinner(this).apply {adapter=ArrayAdapter(this@MainActivity,android.R.layout.simple_spinner_dropdown_item,listOf("4 Kacheln","5 Kacheln"));setSelection(prefs.getInt("tile_count",5).coerceIn(4,5)-4);minimumHeight=dp(48);panel.addView(this)}
        val tileSelectors=(0..4).map {i ->
            panel.addView(text("Kachel ${i+1} · von links nach rechts",16f))
            Spinner(this).apply {adapter=ArrayAdapter(this@MainActivity,android.R.layout.simple_spinner_dropdown_item,DashboardMetric.entries.map {it.title});setSelection(DashboardMetric.from(prefs.getString("tile_$i",null),i).ordinal);minimumHeight=dp(48);panel.addView(this)}
        }
        val unitChoice=CheckBox(this).apply {text="Verbrauch in kWh/100 km statt Wh/km";isChecked=prefs.getBoolean("consumption_kwh",false);panel.addView(this)}
        panel.addView(button("GPS erlauben") {
            requestPermissions(arrayOf(Manifest.permission.ACCESS_FINE_LOCATION,Manifest.permission.ACCESS_COARSE_LOCATION),10)
        })
        panel.addView(button("Diagnose anzeigen") { diagnosis() })
        panel.addView(button("Fahrten als JSON exportieren") {
            store.save(model.trip)
            startActivityForResult(Intent(Intent.ACTION_CREATE_DOCUMENT).apply {
                addCategory(Intent.CATEGORY_OPENABLE); type="application/json"; putExtra(Intent.EXTRA_TITLE,"mini-auto-fahrten.json")
            },20)
        })
        panel.addView(text("Heckklappe gesperrt. Die Fahrtanmeldung erlaubt keine Fahrzeugsteuerung.\nVerbrauch und Reichweite berechnet der Waveshare.\nFahrtabschluss derzeit manuell; ACC ist noch nicht angebunden.",14f,muted))
        val dialog=AlertDialog.Builder(this).setTitle("Einstellungen · 0.4.0").setView(ScrollView(this).apply { addView(panel) })
            .setNegativeButton("Abbrechen",null).setPositiveButton("Speichern",null).create()
        showDialog(dialog)
        dialog.getButton(AlertDialog.BUTTON_POSITIVE).setOnClickListener {
            val address=deviceAddress.text.toString().trim()
            if(!VehicleApi.validAddress(address)) {deviceAddress.error="Lokale IPv4-Adresse ohne http:// und ohne Port eingeben";return@setOnClickListener}
            val addressChanged=address!=(prefs.getString("device_address","192.168.50.1") ?: "192.168.50.1")
            val user=radioUser.text.toString().trim();val password=radioPass.text.toString()
            if(!user.matches(Regex("[A-Za-z0-9._-]{1,32}"))) {radioUser.error="Web-Benutzer prüfen";return@setOnClickListener}
            if(password.isNotEmpty() && (password.toByteArray(Charsets.UTF_8).size !in 8..64 || password.any {it.code<32||it.code==127})) {radioPass.error="Web-Kennwort: 8–64 Byte ohne Steuerzeichen";return@setOnClickListener}
            if(radioBox.isChecked && radioPassword==null && password.isEmpty()) {radioPass.error="Für die Fahrtübertragung die Web-Anmeldung eingeben";return@setOnClickListener}
            if(password.isNotEmpty()) {
                if(runCatching {secretStore.save(password)}.isFailure) {Toast.makeText(this,"Kennwort konnte nicht sicher gespeichert werden",Toast.LENGTH_LONG).show();return@setOnClickListener}
                radioPassword=password
            }
            val edit=prefs.edit().putBoolean("reset_enabled",resetBox.isChecked)
                .putBoolean("radio_enabled",radioBox.isChecked).putString("radio_username",user)
                .putString("device_address",address).putInt("tile_count",countChoice.selectedItemPosition+4)
                .putBoolean("consumption_kwh",unitChoice.isChecked)
            tileSelectors.forEachIndexed {i,choice -> edit.putString("tile_$i",DashboardMetric.entries[choice.selectedItemPosition].name)}
            edit.apply()
            if(addressChanged){generation++;telemetry=null;errorText="Verbindung wird aufgebaut";retryAt=0;failures=0;model.pause()}
            createDashboard()
            dialog.dismiss(); render()
            radioRetryAt=0;radioFailures=0
        }
    }
    private fun diagnosis() {
        val lm=getSystemService(LocationManager::class.java)
        val d=resources.displayMetrics
        val text="Android SDK ${Build.VERSION.SDK_INT}\nModell ${Build.MODEL}\nABI ${Build.SUPPORTED_ABIS.joinToString()}\nDisplay ${d.widthPixels} × ${d.heightPixels}\nSchriftskalierung ${resources.configuration.fontScale}\nGPS-Provider ${lm.allProviders.joinToString()}\nGPS aktiviert ${runCatching { lm.isProviderEnabled(LocationManager.GPS_PROVIDER) }.getOrDefault(false)}\nDatenquelle Fahrzeug\nLetzte Messsequenz ${telemetry?.sequence ?: "—"}\n${errorText}\nVersion 0.4.0 · API 1\nKeine Hardwareabnahme erfolgt."
        val endpoint=prefs.getString("device_address","192.168.50.1") ?: "192.168.50.1"
        showDialog(AlertDialog.Builder(this).setTitle("Diagnose").setMessage(text+"\nWaveshare-Adresse $endpoint\nLetzter Netzwerkfehler: $lastNetworkError\n$radioState\nReichweite: ${telemetry?.rangeState ?: "—"} · ${telemetry?.rangeBasis ?: "—"}").setPositiveButton("Schließen",null).create())
    }
    @Deprecated("Plattformcallback")
    override fun onActivityResult(requestCode: Int,resultCode: Int,data: Intent?) {
        super.onActivityResult(requestCode,resultCode,data)
        if(requestCode==20 && resultCode==RESULT_OK) data?.data?.let { uri ->
            runCatching { contentResolver.openOutputStream(uri)?.bufferedWriter()?.use {
                it.write(org.json.JSONObject(store.export()).put("demo",false).put("bordcomputer_waveshare",telemetry?.computer ?: org.json.JSONObject.NULL).toString(2))
            } }.onFailure { Toast.makeText(this,"Export fehlgeschlagen",Toast.LENGTH_LONG).show() }
        }
    }
    override fun onRequestPermissionsResult(requestCode: Int, permissions: Array<out String>, results: IntArray) {
        super.onRequestPermissionsResult(requestCode,permissions,results)
        if(requestCode==10) { startGps(); render() }
    }
}
