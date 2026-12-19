# Step 1: Add assembly
Add-Type -AssemblyName System.IO.Compression.FileSystem

# Step 2: Setup paths - gd-coach is directly under the project dir
$proj = 'C:\Users\calif\Documents\Proyecto predeterminado\gd-coach'
$root = Join-Path $proj 'src'
# Actually the zip should include all files from the project root
# Let's use the project dir directly
$projRoot = $proj

# Step 3: Remove existing zip
$out = Join-Path $projRoot 'gd-coach-v2_2_0.zip'
if (Test-Path $out) { Remove-Item $out }

# Step 4: Create zip
$zip = [IO.Compression.ZipFile]::Open($out, 'Create')

# Step 5: Add files from project root recursively
$files = Get-ChildItem -LiteralPath $projRoot -Recurse -File | Sort-Object FullName
foreach ($f in $files) {
    # Get relative path from project root
    $rel = $f.FullName.Substring($projRoot.Length + 1).Replace('\', '/')
    # Add as gd-coach/... inside the zip
    [IO.Compression.ZipFileExtensions]::CreateEntryFromFile($zip, $f.FullName, 'gd-coach/' + $rel, 'Optimal') | Out-Null
}

# Step 6: Close zip
$zip.Dispose()

Write-Host "OK: v2.2.0 zip created, size: " + (Get-Item $out).Length + " bytes"