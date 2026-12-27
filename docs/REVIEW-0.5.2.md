# NativeHDRShot 0.5.0-beta.2

Revisión de la beta del 27 de diciembre de 2026, basada en `9b45e5a`. El paquete contiene un ejecutable Release x64 sin firma digital. El instalador utiliza la copia de `dist` y conserva los ajustes existentes. El cambio de prioridad se aplica al ejecutar el instalador.

## Elegir un perfil de color

El ajuste **Configuración → Color HDR** se aplica antes de componer los monitores. Los tres perfiles guardan imágenes SDR. Por compatibilidad se mantiene **Adaptativo** cuando todavía no se ha elegido un perfil.

![Tres versiones SDR de la misma escena HDR sintética, con grises, colores y blanco de interfaz](../assets/HDRNativeShot-perfiles.png)

La prueba mantiene constantes un gris lineal de 0,5 y un blanco de 1. Solo varía la intensidad de un tercer píxel. Los resultados son pares de valores sRGB de 8 bits para gris y blanco.

| Pico del tercer píxel | Adaptativo | Escritorio | Juego HDR |
|---|---:|---:|---:|
| 1 | 188 / 255 | 188 / 255 | 188 / 243 |
| 1,00976562 | 188 / 255 | 188 / 255 | 188 / 243 |
| 1,01074219 | 202 / 254 | 188 / 255 | 188 / 243 |
| 1,5 | 189 / 235 | 188 / 255 | 188 / 243 |
| 4 | 179 / 219 | 188 / 255 | 188 / 243 |

**Escritorio** es adecuado para interfaces y documentos. Los canales que superan el blanco se saturan. **Juego HDR** reserva margen para los reflejos a partir de 0,8. Ambos mantienen estable el resto de la imagen al cambiar un destello. **Adaptativo** mantiene la dependencia del máximo del monitor y el salto en el umbral 1,01 para reproducir el comportamiento anterior con valores finitos. Los infinitos positivos ahora se saturan por canal para evitar resultados negros accidentales.

## Pruebas ejecutadas

La recompilación local de Release x64 con Visual Studio 2022, MSVC v143 y Windows SDK 10.0.26100.0 terminó con cero errores y cero advertencias. El manifiesto incrustado conserva la elevación e incluye Common Controls 6.

Se verificó la actualización desde la beta 1 en Windows. El ejecutable instalado coincidió con el de `dist` por SHA-256. Se inició una sola instancia con la tarea a prioridad 4 y quedaron activos el hook, la reserva de Impr Pant y el atajo alternativo.

| Área | Comprobación |
|---|---|
| Color y archivo | Conversión de los 65 536 patrones FP16, cinco niveles de blanco, filas con relleno, recorte desplazado, curva de juego monótona, colores saturados, PNG, JPEG 4:4:4 y 4:2:0, DIB y reducción proporcional. |
| Portapapeles privado | Formatos, persistencia, bloqueo transitorio, fallo de PNG, dos máscaras consecutivas, bordes fraccionarios y protección ante una copia ajena. La secuencia se lee tras cerrar y se comprueba de nuevo antes de reemplazar. |
| Editor | Anotaciones, deshacer y rehacer, copia explícita, vista 1:1, desplazamiento y comprobación píxel a píxel de un recorte sobre una imagen 4K. |
| Teclado | Lógica de repetición y modificadores, reserva, Enter y Esc, filtrado de teclas ajenas. Las pruebas aisladas evitan registrar atajos globales. |
| Bandeja y retardo | Fallo inicial del icono, reintento y recreación de la barra mediante una API de bandeja simulada. Cancelación con un mensaje real en cola, reprogramación inmediata y rechazo de mensajes duplicados. |
| Configuración | Enter y Esc mediante `IsDialogMessageW`, selección de calidad conservando color, retardo y editor. Se sustituye la escritura de preferencias por una función de prueba. |
| Selector | Arrastre inverso, selección de ventanas, filtrado de estilos, ocultación de barra, cancelación, cambio de aplicación y restauración de la superficie de dibujo sin marcas residuales. |

La prueba real de Windows Graphics Capture adquirió tres monitores en un escritorio virtual de **7024 × 2207** y una ventana de **304 × 232**. La preparación del escritorio tardó 267 ms con Adaptativo, 219 ms con Escritorio y 232 ms con Juego HDR en una ejecución local. Las capturas fueron sucesivas y el pico medido fue 1,00. Estas mediciones incluyen la adquisición y la composición. Sirven para confirmar el funcionamiento en el equipo de prueba. Para evaluar velocidad hay que repetir las capturas con la misma escena y carga. Los fotogramas reales permanecieron en memoria.

## Cómo repetir las pruebas

Desde la carpeta del proyecto, en PowerShell con el entorno de compilación indicado en el [README](../README.md), ejecuta

```powershell
.\build.ps1
.\test.ps1
```

Para añadir una captura del escritorio por cada perfil de color y una captura de ventana, ejecuta `.\test.ps1 -CaptureSmoke` en una sesión interactiva. La prueba no cambia el portapapeles personal. Para regenerar la comparación sintética en el directorio actual, ejecuta `.\bin\tests\NativeHDRShot.Tests.exe --tone-preview` después de compilar las pruebas.

## Límites y comprobaciones pendientes

- Falta comprobar en una sesión de juego exclusiva el comportamiento del hook al saturar la CPU, el foco al usar Alt+Tab y la convivencia con otros capturadores. La reserva solo permite detectar pérdidas cuando Windows entrega la pulsación.
- El reinicio de Explorer se simuló en las pruebas. Queda la validación interactiva del reinicio real, la cuenta atrás sobre juegos y el cambio entre pantallas con distinto DPI.
- La escena comparativa es sintética. Quedan la comparación visual con luces HDR reales y la comprobación del pegado en Steam.
- **Ocultar** conserva el archivo original y puede haber copias anteriores en el historial del portapapeles. Si el portapapeles cambia, o después de deshacer o rehacer, hay que usar **Copiar edición** explícitamente. Comprueba el estado al pie del editor antes de pegar.
