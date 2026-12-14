package de.xoquox.miniauto

import android.content.ContentValues
import android.content.Context
import android.database.sqlite.SQLiteDatabase
import android.database.sqlite.SQLiteOpenHelper
import java.util.UUID

// App-private SQLite mit Transaktionen; keine Koordinaten speichern.
class TripStore(context: Context, demo: Boolean) : SQLiteOpenHelper(context, if (demo) "demo-trips.db" else "trips.db", null, 1) {
    override fun onConfigure(db: SQLiteDatabase) { db.enableWriteAheadLogging() }
    override fun onCreate(db: SQLiteDatabase) {
        db.execSQL("CREATE TABLE trips (id TEXT PRIMARY KEY, distance REAL NOT NULL, discharge REAL NOT NULL, charge REAL NOT NULL, standing REAL NOT NULL, matched_m REAL NOT NULL, matched_wh REAL NOT NULL, incomplete INTEGER NOT NULL, closed INTEGER NOT NULL DEFAULT 0)")
    }
    override fun onUpgrade(db: SQLiteDatabase, oldVersion: Int, newVersion: Int) { error("Explizite Datenmigration erforderlich") }
    fun load(): TripState {
        readableDatabase.rawQuery("SELECT * FROM trips WHERE closed=0 LIMIT 1", null).use { c ->
            if (c.moveToFirst()) return TripState(c.getString(0), c.getDouble(1), c.getDouble(2), c.getDouble(3), c.getDouble(4), c.getDouble(5), c.getDouble(6), c.getInt(7)!=0)
        }
        return TripState(UUID.randomUUID().toString()).also { save(it) }
    }
    private fun values(t: TripState, closed: Boolean): ContentValues = ContentValues().apply {
        put("id", t.id); put("distance", t.distanceM); put("discharge", t.dischargeWh)
        put("charge", t.chargeWh); put("standing", t.standingWh); put("matched_m", t.matchedM)
        put("matched_wh", t.matchedWh); put("incomplete", if (t.incomplete) 1 else 0); put("closed", if (closed) 1 else 0)
    }
    fun save(t: TripState) { writableDatabase.insertWithOnConflict("trips", null, values(t,false), SQLiteDatabase.CONFLICT_REPLACE) }
    fun closeTrip(t: TripState): TripState {
        val db = writableDatabase
        db.rawQuery("SELECT count(*) FROM trips",null).use { c ->
            c.moveToFirst(); check(c.getInt(0)<1000) { "Fahrtpuffer voll" }
        }
        val next = TripState(UUID.randomUUID().toString())
        db.beginTransaction()
        try {
            db.insertWithOnConflict("trips", null, values(t,true), SQLiteDatabase.CONFLICT_REPLACE)
            db.insertOrThrow("trips", null, values(next,false))
            db.setTransactionSuccessful()
        } finally { db.endTransaction() }
        return next
    }
    fun export(): String {
        val out = org.json.JSONArray()
        readableDatabase.rawQuery("SELECT * FROM trips ORDER BY rowid", null).use { c ->
            while (c.moveToNext()) out.put(org.json.JSONObject().apply {
                put("trip_id",c.getString(0)); put("distance_m",c.getDouble(1)); put("discharge_wh",c.getDouble(2))
                put("charge_wh",c.getDouble(3)); put("standing_wh",c.getDouble(4)); put("incomplete",c.getInt(7)!=0); put("closed",c.getInt(8)!=0)
            })
        }
        return org.json.JSONObject().put("schema_version",1).put("trips",out).toString(2)
    }
}
