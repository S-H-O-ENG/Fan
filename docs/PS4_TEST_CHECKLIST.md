# Checklist externa de pruebas en PS4 real

> Este proyecto **NO ha sido compilado ni ejecutado en una consola PS4 real** desde este entorno (no hay OpenOrbis PS4 Toolchain, LibOrbisPkg ni compilador C++ instalados aquí). Marca cada punto tras probarlo en hardware real.

## A. Integridad de assets, compilación y empaquetado (PC)

- [ ] Verificar los hashes de `Fan/*.bin` contra `Fan/SHA256SUMS.txt`.
- [ ] Ejecutar pruebas host: `cmake -S . -B build-host -DPS4_FAN_BUILD_TESTS=ON && cmake --build build-host && ctest --test-dir build-host --output-on-failure`.
- [ ] Compilar el target PS4 con OpenOrbis (`make -f Makefile.orbis eboot`) y ajustar cualquier símbolo marcado con `TODO(sdk-verify)` en `src/ui/console_ui_ps4.cpp`.
- [ ] Confirmar que `pkg/build_pkg.sh` incluye los 8 archivos en `assets/fan/` dentro del `.gp4` y del `.pkg` final.
- [ ] Verificar que no existan símbolos de red (`sceNet*`, `socket`, `bind`, `listen`, `9090`, `9095`) ni `sceKernelSendNotificationRequest` en `ps4-fan-control.elf`.

## B. Instalación y UI offline en consola

- [ ] Instalar el `.pkg` por USB en una PS4 **sin internet ni LAN**.
- [ ] Confirmar que la UI `1920×1080` renderiza las 11 filas sin cortes ni colores invertidos (`A8R8G8B8` vs `B8G8R8A8`).
- [ ] Confirmar que `40%`, `90%` y `100%` aparecen como `[NO DISPONIBLE - sin .bin]` y no modifican `/data/ps4_fan.cfg` si se pulsa `X`.
- [ ] Confirmar que `50%..80%` muestran `fan50.bin..fan80.bin` y `Restaurar Stock Sony` muestra `fanDefault.bin`.
- [ ] Confirmar que **no salen notificaciones pop-up** en pantalla al elegir opciones.
- [ ] Confirmar que `Triángulo` selecciona `Stock` y `Options` cierra limpiamente.

## C. Lectura de assets `/app0/assets/fan/*.bin` y config `/data/ps4_fan.cfg`

- [ ] Confirmar que `PayloadFanBackend::probe()` reporta `7/7 .bin + Stock listos` leyendo desde `/app0/assets/fan/`.
- [ ] Confirmar lectura/escritura de `/data/ps4_fan.cfg` desde el `.pkg` (documentar si el sandbox requiere ruta alternativa).
- [ ] Probar migración dejando una config antigua (`mode=1\ntarget=68\n`) y confirmar que arranca en `Stock`.

## D. Verificación de ejecución de los `.bin` (`TODO(hw-verify)`)

- [ ] Anotar consola y entorno exacto:
  - Modelo / SKU: `______________`
  - Firmware / Jailbreak: `______________`
- [ ] Confirmar qué permisos/mecanismo requiere ejecutar los `7472 B` desde un `.pkg` sandboxed (W^X, credenciales, ABI de entrada/retorno).
- [ ] Determinar empíricamente si `fan50.bin..fan80.bin` ajustan **porcentaje real PWM** o **umbral de temperatura en °C**.
- [ ] Probar **uno por uno** `fan50.bin`, `fan55.bin`, `fan60.bin`, `fan65.bin`, `fan70.bin`, `fan75.bin`, `fan80.bin` vigilando acústica y temperatura.
- [ ] Confirmar que `fanDefault.bin` restaura correctamente el control de fábrica de Sony.
- [ ] Confirmar si el cambio persiste al cerrar el `.pkg`, al abrir un juego y tras reiniciar la consola.
