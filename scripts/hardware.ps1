# Local inventory without serials, UDIDs, IPs or pairing data.
$cpu = Get-CimInstance Win32_Processor | Select-Object Name, NumberOfCores, NumberOfLogicalProcessors
$board = Get-CimInstance Win32_BaseBoard | Select-Object Manufacturer, Product
$gpu = Get-CimInstance Win32_VideoController | Select-Object Name, DriverVersion
$os = Get-CimInstance Win32_OperatingSystem | Select-Object Caption, Version, BuildNumber
$ram = [math]::Round((Get-CimInstance Win32_ComputerSystem).TotalPhysicalMemory / 1GB, 2)
[ordered]@{ cpu=@($cpu); motherboard=@($board); gpu=@($gpu); os=$os; ram_gib=$ram } | ConvertTo-Json -Depth 5
