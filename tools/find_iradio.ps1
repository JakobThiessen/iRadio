# iRadio Discovery-Client (PowerShell, Windows – kein Python noetig)
#
# Sendet einen UDP-Broadcast mit dem Discovery-Magic-String und zeigt alle
# antwortenden iRadio-Geraete (IP, Name, Version, MAC) an. Nuetzlich, wenn
# http://iradio.local nicht aufgeloest werden kann und kein Router-Zugriff
# besteht.
#
# Nutzung:
#   .\find_iradio.ps1

$Port    = 4210
$Magic   = "IRADIO_DISCOVER"
$Timeout = 3000  # ms

$udp = New-Object System.Net.Sockets.UdpClient
$udp.EnableBroadcast = $true
$udp.Client.SetSocketOption(
    [System.Net.Sockets.SocketOptionLevel]::Socket,
    [System.Net.Sockets.SocketOptionName]::ReuseAddress,
    $true)
$udp.Client.ReceiveTimeout = $Timeout

$bytes = [System.Text.Encoding]::ASCII.GetBytes($Magic)
$udp.Send($bytes, $bytes.Length, "255.255.255.255", $Port) | Out-Null

Write-Host "Suche iRadio-Geraete (Broadcast auf Port $Port, $($Timeout / 1000)s)...`n"

$found     = @{}
$endpoint  = New-Object System.Net.IPEndPoint([System.Net.IPAddress]::Any, 0)
$stopwatch = [System.Diagnostics.Stopwatch]::StartNew()

while ($stopwatch.ElapsedMilliseconds -lt $Timeout) {
    try {
        $data = $udp.Receive([ref]$endpoint)
    } catch {
        break  # Timeout erreicht
    }

    $ip = $endpoint.Address.ToString()
    if ($found.ContainsKey($ip)) { continue }
    $found[$ip] = $true

    $json = [System.Text.Encoding]::UTF8.GetString($data)
    try {
        $info = $json | ConvertFrom-Json
        Write-Host ("  {0,-15}  {1}  v{2}  MAC {3}  -> http://{4}.local" -f `
            $ip, $info.name, $info.version, $info.mac, $info.host)
    } catch {
        Write-Host ("  {0,-15}  (Antwort nicht lesbar: {1})" -f $ip, $json)
    }
}

$udp.Close()

if ($found.Count -eq 0) {
    Write-Host "Kein iRadio gefunden. Pruefe, ob du im selben WLAN/Subnetz bist"
    Write-Host "(Broadcast wird von den meisten Routern nicht ueber Subnetz-/"
    Write-Host "Guest-WLAN-Grenzen hinweg weitergeleitet)."
    exit 1
}
