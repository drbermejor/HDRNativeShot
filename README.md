<p align="center">
  <img src="assets/NativeHDRShot.png" width="150" alt="NativeHDRShot icon">
</p>

# NativeHDRShot

[![Build](https://github.com/drbermejor/HDRNativeShot/actions/workflows/build.yml/badge.svg)](https://github.com/drbermejor/HDRNativeShot/actions/workflows/build.yml)
[![License: GPL-3.0](https://img.shields.io/badge/License-GPL--3.0-blue.svg)](LICENSE)
[![Platform](https://img.shields.io/badge/Windows-11-0078D4.svg)](#requisitos)

NativeHDRShot captura el escritorio de Windows en HDR y guarda imágenes SDR en PNG o JPEG. Puedes seleccionar una región que cruce varios monitores, una ventana, una pantalla o todo el escritorio. Cada monitor se convierte a sRGB con su propio nivel de blanco SDR.

En **0.5.0-beta.2**, `Impr Pant` vuelve a abrir el selector de región tras una captura desde la bandeja. La tecla se gestiona en un hilo independiente. También hay tres modos de color, cuenta atrás visible y vista 1:1 en el editor. Consulta [los cambios, pruebas y límites de la beta](docs/REVIEW-0.5.2.md).

## Instalación y actualización

1. Descarga [NativeHDRShot 0.5.0-beta.2 para Windows x64](https://github.com/drbermejor/HDRNativeShot/releases/download/v0.5.0-beta.2/NativeHDRShot-0.5.0-beta.2.zip) y extrae el ZIP completo. Comprueba que incluye `dist\NativeHDRShot.exe`.
2. Guarda las ediciones pendientes y sal de la versión anterior. El instalador detiene los procesos de NativeHDRShot que sigan abiertos.
3. Ejecuta [`install.cmd`](install.cmd) y acepta la solicitud de elevación de Windows. Aparecerá el icono en el área de notificación.

El [instalador](install.ps1) da preferencia al ejecutable de [`dist`](dist) frente a una compilación local en `bin`. El binario distribuido está sin firmar. Puedes comparar el resultado de `Get-FileHash .\dist\NativeHDRShot.exe -Algorithm SHA256` con [la suma publicada](dist/SHA256SUMS.txt).

La instalación copia el programa a `%ProgramFiles%\NativeHDRShot\NativeHDRShot.exe` y registra la tarea `NativeHDRShot` al iniciar sesión. La tarea arranca con permisos elevados y prioridad normal. Para actualizar también la prioridad de una tarea antigua, vuelve a ejecutar `install.cmd`. El instalador conserva tus preferencias y la asignación de Impr Pant en Windows.

## Capturar

Pulsa **`Impr Pant`** o **`Ctrl + Mayús + F11`**, o haz doble clic en el icono de bandeja. Se congela el escritorio y aparece la cruz. En modo Región, arrastra con el botón izquierdo y suéltalo para guardar. Mientras arrastras, la barra se oculta y se muestra el tamaño en píxeles antes de cualquier reducción.

| En el selector | Acción |
|---|---|
| `R` | Elegir Región y arrastrar en una o varias pantallas |
| `V` | Elegir Ventana y hacer clic en la ventana deseada |
| `P` | Elegir Pantalla y hacer clic en un monitor |
| `Espacio` | Ocultar o mostrar la barra para poder iniciar la selección debajo |
| `Enter` | Guardar el escritorio completo, incluidos todos los monitores |
| `Esc` o botón derecho | Cancelar |
| `Alt + Tab` | Cancelar y cambiar de aplicación sin recuperar el foco anterior |

**Ventana** obtiene otro fotograma al confirmar la selección, por lo que un vídeo o juego puede avanzar. Región, Pantalla y Escritorio completo usan la imagen congelada. El selector intenta restablecer el foco anterior al terminar.

Al hacer clic derecho en el icono de bandeja puedes iniciar cualquiera de los cuatro modos para **una sola captura**. **Capturar escritorio completo** guarda directamente. La siguiente pulsación del atajo vuelve a Región.

**Retardo** permite esperar 3, 5 o 10 segundos antes de congelar el escritorio. La elección se conserva incluso tras reiniciar y afecta también a los atajos. Para cancelar una captura pendiente, pulsa sobre la cuenta atrás o elige **Cancelar captura programada** en la bandeja. Para volver a capturar al instante, selecciona **Retardo → Sin retardo**.

Las capturas se guardan en la carpeta Imágenes de Windows, dentro de `NativeHDRShot\AAAA-MM`. Usa **Abrir carpeta de capturas** para encontrarla. El aviso confirma si la imagen se copió para pegarla con `Ctrl + V`.

## Elegir el color y la calidad

Haz clic derecho en el icono y abre **Configuración**. **Color HDR** controla la conversión a SDR, independientemente del formato y del tamaño.

| Color HDR | Cuándo elegirlo | Efecto |
|---|---|---|
| **Adaptativo** (predeterminado) | Para conservar el aspecto de la beta 1 | Ajusta la compresión al pico de luz de cada monitor. Un reflejo fuera del recorte puede oscurecer los blancos del recorte. |
| **Escritorio — SDR exacto** | Para texto, interfaces y fondos blancos | Conserva el blanco SDR de referencia y recorta los canales que lo superan. Se pierde detalle en luces HDR intensas. |
| **Juego HDR — luces suaves** | Para escenas con reflejos o explosiones | Aplica una curva fija a las altas luces. Un destello en otra zona deja intacto el resto de la imagen. El blanco SDR puede quedar algo por debajo del blanco máximo. |

Los tres modos producen imágenes SDR de 8 bits por canal. [Compara una misma escena con los tres perfiles de color](assets/HDRNativeShot-perfiles.png).

**Perfil** controla el archivo y la resolución de salida.

| Perfil | Archivo | Resolución |
|---|---|---|
| **Ligera — compartir** | JPEG 80, color 4:2:0 | Lado mayor de hasta 1920 px |
| **Equilibrada — detalle** | JPEG 92, color 4:4:4 | Original |
| **Máxima — PNG original** (predeterminado) | PNG sin pérdida | Original |
| **Personalizada** | PNG o JPEG 30–100, color 4:2:0 o 4:4:4 | Original o lado mayor de hasta 1280, 1920, 2560 o 3840 px |

El límite de tamaño se aplica al archivo y al portapapeles después de seleccionar, conservando las proporciones. Los recortes pequeños mantienen su resolución. El portapapeles recibe los píxeles previos a la compresión JPEG en formatos PNG, DIBV5 y DIB de 24 bits. La aplicación de destino puede volver a comprimirlos.

**Configuración** también reúne el retardo, la apertura del editor y el estado de Impr Pant. Puedes aceptar con `Enter` o cancelar con `Esc`. Si la reserva del atajo recibe la pulsación, NativeHDRShot intenta reinstalar el hook automáticamente. Si otra aplicación sigue quedándose con la tecla, prueba **Renovar control de Impr Pant** o **Recuperar Impr Pant** y consulta la [guía de diagnóstico](docs/TROUBLESHOOTING.md).

## Editar y compartir

El editor se abre por defecto después de guardar el original. Para volver directamente al juego, desmarca **Abrir editor al capturar** en Configuración. Podrás hacer clic en el aviso de captura o elegir **Editar última captura (original)…** en la bandeja durante la misma sesión.

| En el editor | Acción |
|---|---|
| `Ctrl + 0` / `Ctrl + 1` | Ajustar a la ventana / ver a escala 1:1 |
| Botón central o `Espacio` + arrastre | Desplazar la imagen a escala 1:1 |
| Rueda / `Mayús` + rueda | Desplazamiento vertical / horizontal a escala 1:1 |
| `Ctrl + Z` / `Ctrl + Y` | Deshacer / rehacer |
| `Ctrl + C` | Copiar la edición actual |
| `Ctrl + S` | Guardar como PNG o JPEG |

Elige **Lápiz**, **Resaltador**, **Flecha**, **Rectángulo**, **Texto**, **Ocultar** o **Recortar** en el desplegable. Para añadir texto, escríbelo arriba y pulsa sobre la imagen. Mientras escribes, `Ctrl + C` copia el texto seleccionado. El botón **Copiar edición** siempre copia la imagen.

### Antes de compartir datos sensibles

**Ocultar** cubre la zona con píxeles negros opacos. Al soltar el ratón, intenta actualizar el portapapeles solo si aún contiene la captura original o la última copia de este editor. Si entre tanto has copiado otra cosa, la conserva.

Comprueba el estado al pie del editor. Si indica «Imagen actual sin copiar», pulsa **Copiar edición** antes de pegar. Guardar y recortar dejan intacto el portapapeles. **Deshacer** y **Rehacer** suspenden además la copia automática de nuevas ocultaciones hasta que copies la edición expresamente.

**El original se guarda y se intenta copiar antes de editar.** El archivo original y las entradas anteriores del historial del portapapeles pueden conservar datos sensibles. Para adjuntar una imagen, usa **Guardar como** y comprueba el archivo editado antes de enviarlo.

El procesamiento es local. NativeHDRShot no envía telemetría ni sube capturas a servicios externos. La sincronización de Imágenes y del portapapeles depende de tus ajustes de Windows y otras aplicaciones.

## Requisitos

- Windows 11 x64, GPU y controlador compatibles con Direct3D 11 y Windows Graphics Capture.
- Para compilar, Visual Studio 2022 con **Desarrollo para el escritorio con C++**, MSVC v143 y Windows SDK `10.0.26100.0`.

Los escritorios seguros, el contenido protegido y algunos juegos en pantalla completa exclusiva pueden impedir la captura o el acceso al selector. La compatibilidad del pegado depende del destino. Consulta [Solución de problemas](docs/TROUBLESHOOTING.md).

## Compilación y pruebas

Puedes compilar y ejecutar las pruebas desde PowerShell en la raíz del proyecto.

```powershell
.\build.ps1
.\test.ps1
```

El resultado Release x64 queda en `bin\NativeHDRShot.exe`. Para probar esa compilación, sal de la instancia residente y ejecuta el archivo de `bin`. `build.ps1` conserva el ejecutable distribuido en `dist`.

Las pruebas de portapapeles usan una estación de ventanas aislada. `.\test.ps1 -CaptureSmoke` añade tres capturas del escritorio real, una por cada modo de color, y una de una ventana de prueba. Los cuatro fotogramas permanecen en memoria. Consulta [Arquitectura](docs/ARCHITECTURE.md) para seguir el flujo de captura y conversión.

## Desinstalación

Guarda los cambios del editor y ejecuta [`uninstall.cmd`](uninstall.cmd) desde la carpeta extraída. Si ya no la tienes, vuelve a extraer el paquete. El desinstalador detiene el programa y elimina la tarea, los archivos de instalación, las preferencias y los registros de diagnóstico. Conserva las capturas en Imágenes.

## Licencia

[GNU General Public License v3.0](LICENSE).
