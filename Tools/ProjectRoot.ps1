# Give MSVC an ASCII-only route to the same directory if one is configured.
# Only accept a junction if its target is this exact project checkout.
$root = Split-Path -Parent $PSScriptRoot
$link = 'E:\DevTools\Shanghai'
if ($env:SHANGHAI_PROJECT_LINK) { $link = $env:SHANGHAI_PROJECT_LINK }
if (Test-Path -LiteralPath $link -PathType Container) {
    $item = Get-Item -LiteralPath $link
    if ($item.LinkType -eq 'Junction' -and $item.Target -eq $root) {
        $root = $item.FullName
    }
}
$root
