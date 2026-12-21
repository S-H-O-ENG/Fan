# Arquitectura — PS4 Fan Control (Offline `.pkg` con payloads locales `.bin`)

## 1. Visión general

Aplicación homebrew `.pkg` **100% offline** (sin HTTP/Web UI `:9095`, sin UDP `:9096`, sin `SceNetCtl` y sin notificaciones por cambio). Los 8 payloads preconstruidos de la carpeta `Fan/` se empaquetan como assets locales dentro del `.pkg` en `/app0/assets/fan/`.

```mermaid
flowchart TD
    A["main_ps4.cpp (eboot.bin)"] --> B["ConsoleUiPs4 (sceVideoOut + scePad)"]
    B --> C["MenuModel (11 opciones + estado .bin)"]
    C --> D["FanController (sin red ni notificaciones)"]
    D --> E["FanConfigStore (/data/ps4_fan.cfg)"]
    D --> F["IFanBackend"]
    F --> G["PayloadFanBackend (mapeo fanXX.bin / fanDefault.bin)"]
    G --> H["IPayloadExecutor / Ps4PayloadExecutor (TODO hw-verify)"]
    H --> I["/app0/assets/fan/*.bin (local read-only)"]
    F -.-> J["IccFanBackend (/dev/icc_fan - alternativo)"]
    F -.-> K["MockFanBackend (solo tests host)"]
```

## 2. Mapeo exacto del menú a los assets en `Fan/`

| Opción del menú | Archivo `.bin` incluido | Tamaño | Estado |
|---|---|---|---|
| `40%` | — | — | **No disponible** (sin `.bin`) |
| `50%` | `fan50.bin` | 7472 B | Mapeado (ejecución `TODO hw-verify`) |
| `55%` | `fan55.bin` | 7472 B | Mapeado (ejecución `TODO hw-verify`) |
| `60%` | `fan60.bin` | 7472 B | Mapeado (ejecución `TODO hw-verify`) |
| `65%` | `fan65.bin` | 7472 B | Mapeado (ejecución `TODO hw-verify`) |
| `70%` | `fan70.bin` | 7472 B | Mapeado (ejecución `TODO hw-verify`) |
| `75%` | `fan75.bin` | 7472 B | Mapeado (ejecución `TODO hw-verify`) |
| `80%` | `fan80.bin` | 7472 B | Mapeado (ejecución `TODO hw-verify`) |
| `90%` | — | — | **No disponible** (sin `.bin`) |
| `100%` | — | — | **No disponible** (sin `.bin`) |
| `Restaurar Stock Sony` | `fanDefault.bin` | 7472 B | Mapeado (ejecución `TODO hw-verify`) |

Los hashes SHA-256 reales de cada archivo están registrados en [Fan/SHA256SUMS.txt](../Fan/SHA256SUMS.txt).

## 3. Advertencia técnica sobre los `.bin` sin código fuente

Como no existe el código fuente de `fan50.bin..fan80.bin` ni `fanDefault.bin`:
1. **No se puede asegurar su significado interno** solo por el nombre: en la comunidad PS4 muchos payloads de `7472` bytes con nombres `fan50..fan80` establecen un **umbral térmico en °C** y no un porcentaje PWM directo.
2. **Compatibilidad de firmware / SKU desconocida**: debe probarse externamente en consola real (Fat / Slim / Pro y cada firmware objetivo).
3. **Aislamiento de ejecución (`Ps4PayloadExecutor`)**: un `.pkg` estándar en OrbisOS corre dentro de un **sandbox** con restricciones W^X (sin `PROT_EXEC` arbitrario ni privilegios root/kernel). Por seguridad y honestidad técnica, `Ps4PayloadExecutor::execute_file()` valida que el `.bin` exista, sea legible y tenga el tamaño esperado (`7472 B`), pero mantiene bloqueada la ejecución con `TODO(hw-verify)` hasta definir y probar el mecanismo seguro.
4. **Prohibido usar TCP `:9090` (BinLoader)**: para cumplir el requisito 100% offline, nunca se abre ningún socket de red (ni siquiera loopback) para enviar los `.bin`.

## 4. Opciones reales para habilitar la ejecución offline (`TODO hw-verify`)

La interfaz `IPayloadExecutor` aísla el cambio en un único punto:
- **Opción A (plugin/helper local privilegiado):** el `.pkg` lee el `.bin` validado y se comunica mediante un mecanismo local sin red con un componente residente en PS4 que sí posea contexto de carga de payloads.
- **Opción B (loader compatible integrado en `.pkg` con privilegios):** solo viable si en el firmware objetivo el `.pkg` obtiene permisos suficientes y se verifica la ABI exacta de entrada/retorno de los `7472 B`.
- **Opción C (volver a `IccFanBackend` en código abierto):** sustituir los blobs opacos por control directo auditable sobre `/dev/icc_fan` (conservado en `src/hardware/icc_fan_backend.*`).

## 5. Regla de seguridad de configuración y `-fno-exceptions`

- Todo el código compila con `-fno-exceptions -fno-rtti` y buffers de tamaño fijo.
- `FanController` **no sobrescribe `/data/ps4_fan.cfg`** cuando el backend devuelve error o `NotSupported`.
- Configuraciones antiguas basadas en temperatura (`mode=1`, `target=68`) se ignoran de forma segura y arrancan en `Stock`.
