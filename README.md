# The Last Train - Programming Fundamentals Project (Procedural / No Structs)

CS-1002: Programming Fundamentals (AI & DS)

## Architecture Overview
This project strictly follows primitive procedural programming concepts:
- **No Structs / No OOP**: All variables, game statuses, inventory, and building rooms are stored in primitive types (`int`, `char`, `bool`) and multi-dimensional parallel arrays.
- `include/`: Modular C++ header definitions (`config.h`, `state.h`, `level.h`, `simulator.h`, `physics.h`, `switches.h`, `logger.h`, `util.h`, `viewer_iface.h`).
- `src/core/`: Modular implementation files.
- `data/`: Building map (`building.txt`) and configuration (`initial-state.txt`).
- `out/`: Runtime save states (`savegame.txt`) and session summary reports (`game_summary.txt`).
- `docs/`: Blueprint diagrams (`Project_Diagram.jpg`) and documentation.

## Build Instructions (g++ C++17)
```bash
g++ -std=c++17 -Wall -Wextra -Iinclude src/core/*.cpp -o last_train
./last_train
```

## Replay the determinism check on Windows (PowerShell)
From the repository root, build the game first:

```powershell
g++ -std=c++17 -Wall -Wextra -Iinclude src/core/*.cpp -o last_train.exe
```

Run this block in the same terminal. It creates two fresh folders under Windows Temp, copies the same starting data into each, and uses the same commands. Existing saves in the project folder are preserved.

```powershell
$project = (Get-Location).Path
$replay = Join-Path ([IO.Path]::GetTempPath()) ([guid]::NewGuid().ToString())
foreach ($n in 1,2) {
    $run = New-Item -ItemType Directory -Path (Join-Path $replay "run$n") -Force
    Copy-Item -LiteralPath (Join-Path $project 'data') -Destination $run.FullName -Recurse
    New-Item -ItemType Directory -Path (Join-Path $run.FullName 'out') | Out-Null
    Push-Location $run.FullName
    try {
        Get-Content data/determinism-commands.txt | & (Join-Path $project 'last_train.exe') | Set-Content console.txt
        if ($LASTEXITCODE -ne 0) { throw 'Replay failed' }
    } finally { Pop-Location }
}
foreach ($file in 'console.txt','out/savegame.txt','out/game_summary.txt') {
    $first = (Get-FileHash (Join-Path $replay "run1/$file")).Hash
    $second = (Get-FileHash (Join-Path $replay "run2/$file")).Hash
    "$file matched: $($first -eq $second)"
}
```

All three comparisons should print True. The recorded replay ends in defeat with score 10, Energy 49 and Time 0.
