## LOKI89/91 Windows build and CLI usage

Build:
- Open Developer PowerShell for VS (for cl) or MSYS2/MinGW shell (for gcc).
- In project root run:

```powershell
./build.ps1
```

This produces:
- cert89.exe, cert91.exe — certification tools (see `README`).
- loki89.exe, loki91.exe — simple ECB encrypt/decrypt with PKCS#7 padding.

CLI usage:
```powershell
./loki89.exe -e|-d -k 00112233445566778899aabbccddeeff -i in.bin -o out.bin
./loki91.exe -e|-d -k 00112233445566778899aabbccddeeff -i in.bin -o out.bin
```

Notes:
- Mode is ECB for simplicity, intended for demo/compat only.
- Key is 8 bytes (16 hex chars). Input can come from stdin; output to stdout if `-o` omitted.
- For certification:
```powershell
type TRIPLE89 | ./cert89.exe
type TRIPLE91 | ./cert91.exe
```


