# 自动拍照脚本 (PowerShell)
# 用法：右键 → 用 PowerShell 运行

$esp32_ip = "192.168.4.1"
$save_dir = "dataset/auto"
New-Item -ItemType Directory -Force -Path $save_dir | Out-Null

Write-Host "连接到 ESP32: $esp32_ip ..."
try {
    $test = Invoke-WebRequest -Uri "http://$esp32_ip/capture" -TimeoutSec 5 -UseBasicParsing
    Write-Host "连接成功！"
} catch {
    Write-Host "连接失败：$_"
    Write-Host "请确认连了 ESP32-Car WiFi"
    exit
}

Write-Host "开始自动拍照，按 Ctrl+C 停止`n"
$count = 0
while ($true) {
    $ts = Get-Date -Format "yyyyMMdd_HHmmss_fff"
    $filename = "$save_dir/capture_$ts.jpg"
    try {
        $resp = Invoke-WebRequest -Uri "http://$esp32_ip/capture" -TimeoutSec 3 -UseBasicParsing
        [io.file]::WriteAllBytes((Resolve-Path $save_dir).Path + "\capture_$ts.jpg", $resp.Content)
        $count++
        Write-Host "[$count] OK"
    } catch {
        Write-Host "[$count] 失败: $_"
    }
    Start-Sleep -Seconds 1
}
