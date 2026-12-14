import de.xoquox.miniauto.DigestAuth

fun main() {
    val challenge=DigestAuth.parse("Digest realm=\"testrealm@host.com\", qop=\"auth,auth-int\", nonce=\"dcd98b7102dd2f0e8b11d0f600bfb0c093\", opaque=\"5ccc069c403ebaf9f0171e9517f40e41\"")
    val response=challenge.authorization("GET","/dir/index.html","Mufasa","Circle Of Life",1,"0a4f113b")
    check(response.contains("response=\"6629fae49393a05397450978507c4ef1\""))
    check(response.contains("nc=00000001") && response.contains("qop=auth"))
    check(runCatching { DigestAuth.parse("Basic realm=\"Test\"") }.isFailure)
    check(runCatching { DigestAuth.parse("Digest realm=\"Test\"") }.isFailure)
    check(runCatching { DigestAuth.parse("Digest realm=\"Test\",nonce=\"abcdef\",qop=\"auth\",algorithm=\"unbekannt\"").authorization("GET","/","x","y",1) }.isFailure)
    println("Tatsächliche Digest-Implementierung: Referenzantwort, Nonce-Zähler und Abweisung ungültiger Authentisierung geprüft")
}
