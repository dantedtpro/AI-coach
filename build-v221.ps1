# Step 1: Add assembly
Add-Type -AssemblyName System.IO.Compression.FileSystem

# Step 2: Setup paths
$proj = 'C:\Users\calif\Documents\Proyecto predeterminado\gd-coach'
$root = Join-Path $proj 'src'
$out = Join-Path $proj 'gd-coach-v2_2_1.zip'

# Step 3: Remove existing zip if present
if (Test-Path $out) { Remove-Item $out }

# Step 4: Create zip
Write-Host "Creating v2.2.1 zip..."
$zip = [IO.Compression.ZipFile]::Open($out, 'Create')

# Step 5: Add files from project root recursively
$files = Get-ChildItem -LiteralPath $proj -Recurse -File | Sort-Object FullName
foreach ($f in $files) {
    $rel = $f.FullName.Substring($proj.Length + 1).Replace('\', '/')
    [IO.Compression.ZipFileExtensions]::CreateEntryFromFile($zip, $f.FullName, 'gd-coach/' + $rel, 'Optimal') | Out-Null
}

# Step 6: Close and dispose
$zip.Dispose()

# Step 7: Write success
$size = (Get-Item $out).Length
Write-Host "OK: v2.2.1 zip created, size: $size bytes"