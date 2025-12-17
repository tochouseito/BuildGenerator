# tinyxml2 ダウンロードスクリプト
# PowerShell で実行してください

$baseUrl = "https://raw.githubusercontent.com/leethomason/tinyxml2/master"
$outputDir = $PSScriptRoot

Write-Host "tinyxml2 をダウンロード中..."

# tinyxml2.h
$headerUrl = "$baseUrl/tinyxml2.h"
$headerPath = Join-Path $outputDir "tinyxml2.h"
Invoke-WebRequest -Uri $headerUrl -OutFile $headerPath
Write-Host "  tinyxml2.h - 完了"

# tinyxml2.cpp
$sourceUrl = "$baseUrl/tinyxml2.cpp"
$sourcePath = Join-Path $outputDir "tinyxml2.cpp"
Invoke-WebRequest -Uri $sourceUrl -OutFile $sourcePath
Write-Host "  tinyxml2.cpp - 完了"

Write-Host ""
Write-Host "ダウンロード完了！"
