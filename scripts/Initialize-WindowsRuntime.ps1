param([string]$Source = 'C:\mosquitto\config')
$ErrorActionPreference = 'Stop'
$target = Join-Path $env:LOCALAPPDATA 'Projet11-MQTT\runtime'
if (Test-Path -LiteralPath $target) { throw "Runtime déjà présent : $target. Aucun fichier privé remplacé." }
$sourceConfig = Join-Path $Source 'mosquitto-test.conf'
$required = @('acl.txt','password.txt','server.crt','server.key','ca.crt','amazon-root-ca-1.pem')
foreach ($name in $required) {
    if (!(Test-Path -LiteralPath (Join-Path $Source $name) -PathType Leaf)) {
        throw "Fichier local manquant : $name"
    }
}
$raw = [IO.File]::ReadAllText($sourceConfig)
if ($raw -notmatch '(?m)^notifications_local_only\s+true\s*$' -or $raw -notmatch '(?m)^bridge_insecure\s+false\s*$' -or $raw -notmatch '(?m)^allow_anonymous\s+false\s*$') {
    throw 'La configuration Windows doit déjà contenir le correctif du bridge, TLS et l authentification.'
}
$matches = [regex]::Matches($raw,'(?m)^remote_clientid\s+(\S+)\s*$')
if ($matches.Count -ne 1) { throw 'Identifiant unique du bridge introuvable.' }
if ($raw -match '(?m)^\s*(include_dir|log_dest\s+file)') { throw 'Configuration personnalisée non prise en charge.' }
$config = $raw -replace 'C:/mosquitto/config/', '/mosquitto/config/' -replace 'C:/mosquitto/data/', '/mosquitto/data/'
$config = $config -replace '(?m)^listener 1884 127\.0\.0\.1[ \t]*\r?\n',''
$config = $config -replace '(?m)^listener 8884 127\.0\.0\.1[ \t]*\r?$','listener 8884 0.0.0.0'
$config = $config -replace '(?m)^remote_clientid\s+(\S+)[ \t]*\r?$','remote_clientid $1-docker'
if ($config -notmatch '(?m)^listener 8884 0\.0\.0\.0\s*$' -or $config -match '(?m)^listener 1884\s') { throw 'Listeners Docker inattendus.' }
[void](New-Item -Path $target -ItemType Directory)
foreach ($name in $required) {
    Copy-Item -LiteralPath (Join-Path $Source $name) -Destination (Join-Path $target $name)
}
[IO.File]::WriteAllText((Join-Path $target 'mosquitto.conf'),$config,[Text.UTF8Encoding]::new($false))
Write-Output 'Runtime privé prêt. Les secrets ne sont pas dans le dépôt.'
