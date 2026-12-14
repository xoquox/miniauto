package de.xoquox.miniauto

enum class DashboardMetric(val title: String) {
    SOC("Ladezustand"), RANGE("Restreichweite · Schätzung"), CURRENT("Verbrauch aktuell"),
    DISTANCE("Fahrtstrecke"), TRIP_AVERAGE("Ø seit Fahrtbeginn"), TOTAL_AVERAGE("Ø gesamt"),
    DURATION("Fahrtdauer"), SPEED_AVERAGE("Ø Geschwindigkeit"), ENERGY("Fahrtenergie"),
    POWER("Leistung"), VOLTAGE("Batteriespannung"), CURRENT_A("Batteriestrom"), TEMPERATURE("Temperatur");
    companion object {
        val defaults=listOf(SOC,RANGE,CURRENT,DISTANCE,TRIP_AVERAGE)
        fun from(value: String?,position: Int)=entries.firstOrNull { it.name==value } ?: defaults[position]
    }
}
