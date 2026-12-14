package de.xoquox.miniauto

import java.security.MessageDigest
import java.security.SecureRandom

class DigestAuth private constructor(private val fields: Map<String,String>) {
    fun authorization(method: String, uri: String, username: String, password: String, count: Int,
                      cnonce: String = ByteArray(16).also { SecureRandom().nextBytes(it) }.joinToString("") { "%02x".format(it) }): String {
        val algorithm=fields["algorithm"] ?: "MD5"
        require(algorithm in listOf("MD5","SHA-256")) { "Nicht unterstützte Digest-Anmeldung" }
        require(fields["qop"]?.split(',')?.any { it.trim()=="auth" }==true) { "Digest auth erforderlich" }
        fun hash(value: String)=MessageDigest.getInstance(algorithm).digest(value.toByteArray(Charsets.UTF_8)).joinToString("") { "%02x".format(it) }
        fun quoted(value: String)="\""+value.replace("\\","\\\\").replace("\"","\\\"")+"\""
        val realm=fields.getValue("realm");val nonce=fields.getValue("nonce");val nc="%08x".format(count)
        val response=hash("${hash("$username:$realm:$password")}:$nonce:$nc:$cnonce:auth:${hash("$method:$uri")}")
        val items=mutableListOf("username=${quoted(username)}","realm=${quoted(realm)}","nonce=${quoted(nonce)}","uri=${quoted(uri)}","algorithm=$algorithm","response=${quoted(response)}","qop=auth","nc=$nc","cnonce=${quoted(cnonce)}")
        fields["opaque"]?.let { items.add("opaque=${quoted(it)}") }
        return "Digest "+items.joinToString(", ")
    }
    companion object {
        fun parse(header: String): DigestAuth {
            require(header.startsWith("Digest ",true) && header.length<=2048) { "Digest-Anmeldung nicht verfügbar" }
            val fields=Regex("(?:^|,)\\s*([A-Za-z0-9_-]+)\\s*=\\s*(?:\"([^\"]*)\"|([^,\\s]+))").findAll(header.substringAfter(' ')).associate { it.groupValues[1].lowercase() to it.groupValues[2].ifEmpty { it.groupValues[3] } }
            require(!fields["nonce"].isNullOrEmpty() && fields["realm"]!=null)
            return DigestAuth(fields)
        }
    }
}
