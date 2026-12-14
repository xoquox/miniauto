import de.xoquox.miniauto.DigestAuth

// Host-Gerätetest: Geheimnisse ausschließlich über stdin, nie als Prozessargument.
fun main() {
    val challenge=readln();val method=readln();val path=readln();val user=readln();val password=readln()
    print(DigestAuth.parse(challenge).authorization(method,path,user,password,1))
}
