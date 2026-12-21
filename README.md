# PS4 Fan Control (Offline `.pkg` — Assets locales `Fan/*.bin`)

Aplicación homebrew **100% offline** empaquetable como `.pkg` para PS4 con jailbreak, con los 8 payloads preconstruidos de la carpeta `Fan/` incluidos como assets locales en `/app0/assets/fan/` (sin internet, sin LAN, sin servidor web y sin notificaciones por cambio).

> **Aviso:** bajar mucho la velocidad puede subir la temperatura. Si falla o notas ruido raro, vuelve a Stock.

---

## Estado real del proyecto (honestidad técnica)

| Componente | Estado |
|---|---|
| Assets locales `Fan/fan50..80.bin` y `fanDefault.bin` empaquetados en el `.pkg` | Configurado (`Makefile.orbis` + `pkg/build_pkg.sh`) |
| Integridad SHA-256 de los 8 `.bin` (`7472 B` cada uno) | Documentada en [Fan/SHA256SUMS.txt](Fan/SHA256SUMS.txt) |
| Menú mapeado: `50%..80%` → `fanXX.bin`, `Stock` → `fanDefault.bin`, `40%/90%/100%` marcados `[NO DISPONIBLE - sin .bin]` | Implementado |
| Capa de ejecución aislada (`IPayloadExecutor` / `Ps4PayloadExecutor`) | Implementada con bloqueo seguro y `TODO(hw-verify)` |
| Eliminación total de HTTP `:9095`, UDP `:9096`, `SceNetCtl`, curva térmica y notificaciones | Implementado |
| UI consola DualShock 4 (`sceVideoOut` + `scePad` + fuente 8×8 embebida) | Implementada (sin compilar ni probar en PS4 real) |
| Pruebas host (`tests/test_core.cpp`) | Escritas (no ejecutadas aquí: sin `cmake`/`g++` local) |
| **Ejecución real de los `.bin` desde el `.pkg`** | **NO habilitada / pendiente de verificar en consola real** |

### Sobre los `.bin` sin código fuente

- No se inventan bytes ni se ejecuta código máquina a ciegas con `mmap(PROT_EXEC)` dentro de un `.pkg` sandboxed.
- Verifica en consola real si `fan50.bin..fan80.bin` corresponden a **porcentaje PWM** o a **umbral de temperatura en °C** (común en payloads clásicos de PS4 de `7472` bytes).
- La ejecución queda aislada en [src/hardware/payload_executor.cpp](src/hardware/payload_executor.cpp) con marcadores `TODO(hw-verify)` sobre compatibilidad de firmware, ABI del cargador y permisos desde el `.pkg`.
- También se conserva [src/hardware/icc_fan_backend.cpp](src/hardware/icc_fan_backend.cpp) como backend alternativo auditable sobre `/dev/icc_fan`.

---

## Estructura relevante

```text
├── Fan/                            # 8 payloads preconstruidos (7472 B) + SHA256SUMS.txt
├── pkg/
│   ├── build_pkg.sh                # Copia Fan/*.bin -> assets/fan/ y arma param.sfo / .gp4 / .pkg
│   └── param.sfo.template.json     # Metadatos del paquete
├── src/
│   ├── main_ps4.cpp                # Conecta Ps4PayloadExecutor + PayloadFanBackend + UI
│   ├── core/                       # Tipos (50..80 disponibles; 40/90/100 no disp.), config y controlador
│   ├── hardware/
│   │   ├── i_fan_backend.hpp       # Interfaz IFanBackend
│   │   ├── payload_executor.*      # Capa aislada de validación/ejecución (.bin, TODO hw-verify)
│   │   ├── payload_fan_backend.*   # Mapeo menú -> /app0/assets/fan/*.bin
│   │   ├── icc_fan_backend.*       # Backend alternativo /dev/icc_fan (sin PWM inventado)
│   │   └── mock_fan_backend.*      # Solo para pruebas unitarias host
│   └── ui/                         # MenuModel (11 filas), fuente 8×8 embebida y ConsoleUiPs4
├── docs/
│   ├── ARCHITECTURE.md             # Diagrama, mapeo .bin, riesgos y opciones offline
│   └── PS4_TEST_CHECKLIST.md       # Checklist externa en PS4 real
└── tests/test_core.cpp             # Tests unitarios (incluye probe sobre Fan/*.bin)
```

---

## Compilación y empaquetado

```bash
# 1) Pruebas unitarias en PC (host)
cmake -S . -B build-host -DPS4_FAN_BUILD_TESTS=ON -DPS4_FAN_TARGET_PS4=OFF
cmake --build build-host
ctest --test-dir build-host --output-on-failure

# 2) Compilar eboot.bin (copia Fan/*.bin a pkg/stage/assets/fan/) y generar .pkg
export OO_PS4_TOOLCHAIN=/ruta/a/OpenOrbis-PS4-Toolchain
make -f Makefile.orbis eboot
PKGTOOL=PkgTool.Core bash pkg/build_pkg.sh
```

Antes de publicar para la comunidad, sigue [docs/PS4_TEST_CHECKLIST.md](docs/PS4_TEST_CHECKLIST.md).
