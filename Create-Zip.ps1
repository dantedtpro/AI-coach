$p = 'C:\Users\calif\Documents\Proyecto predeterminado\gd-coach'
$root = Join-Path $p 'gd-coach'
$out = Join-Path $p 'gd-coach-v2_2_0.zip'

# Remove existing zip if present
if (Test-Path $out) { Remove-Item $out }

# Create new zip
$zip = [IO.Compression.ZipFile]::Open($out, 'Create')

# Add all files from the root directory recursively
Get-ChildItem -Path $root -Recurse -File | Sort-Object FullName | ForEach-Object {
    $rel = $_.FullName.Substring($root.Length + 1).Replace('\', '/')
    [IO.Compression.ZipFileExtensions]::CreateEntryFromFile($zip, $_.FullName, 'gd-coach/$rel', 'Optimal') | Out-Null
}

# Close and dispose
$zip.Dispose()

# Write success message
Write-Host "v2.2.0 creado con " + (Get-Item $out).Length + " bytes"