# Arquitectura de NativeHDRShot

La versión **0.5.0-beta.2** adquiere fotogramas scRGB lineales de 16 bits flotantes por componente. Convierte cada monitor a SDR **antes** de componer la vista congelada. El archivo, el portapapeles y el editor comparten la imagen SDR resultante.

```text
Impr Pant / Ctrl + Mayús + F11 / bandeja
                │
                ▼
   Preferencias y retardo opcional
                │
                ▼
   Captura WGC en paralelo por monitor
   D3D11 FP16 → blanco SDR → sRGB BGRA8
                │
                ▼
     Escritorio virtual congelado
                │
     ┌──────────┴────────────────────┐
     ▼                               ▼
Región, pantalla o escritorio     Ventana
Recorte de la composición         Nuevo fotograma WGC → SDR
     └──────────┬────────────────────┘
                ▼
   Reducción opcional de resolución
                │
                ▼
Archivo → portapapeles → editor opcional
```

## Teclado, bandeja y temporizadores

[`src/print_screen.h`](../src/print_screen.h) instala `WH_KEYBOARD_LL` en un hilo con cola de mensajes propia. El callback filtra `Impr Pant` sin modificadores y, mientras existe el selector, `Enter` y `Esc`. Publica el mensaje en la ventana residente y conserva la decisión de consumir o reenviar la pulsación hasta que se suelta la tecla. Así se evitan repeticiones aunque se cierre el selector o cambien los modificadores. Si falla la publicación, la tecla sigue su curso.

La interfaz espera el resultado de instalación y comprueba que el selector de destino sigue activo al recibir sus teclas. Al cerrar, un evento despierta el hilo para retirar el hook y terminar. El dibujo del editor, la codificación y los reintentos del portapapeles quedan fuera de ese hilo.

[`src/main.cpp`](../src/main.cpp) intenta reservar `Impr Pant` en paralelo mediante `RegisterHotKey`. Si la reserva recibe `WM_HOTKEY`, la aplicación intenta renovar el hook y procesa esa captura. Conserva la reserva mientras lo reinstala. `Ctrl + Mayús + F11` se registra de forma independiente. La recuperación automática depende de recibir el mensaje de reserva. Si otra herramienta intercepta la tecla antes, el usuario puede renovar el control desde Configuración.

Una ventana superior oculta gestiona la bandeja y recibe `TaskbarCreated`. Se permite ese mensaje de Explorer a través del filtro de mensajes de la ventana elevada. Si fallan el alta y la actualización del icono, se reintenta con intervalos crecientes de 1 a 30 segundos. Un registro correcto reinicia el intervalo.

El modo pertenece a la operación en curso. Los atajos y el doble clic solicitan Región. Cada captura conserva una copia de las preferencias iniciales y excluye solicitudes concurrentes. El retardo emplea un identificador de temporizador distinto por operación. Cancelar invalida ese identificador para descartar mensajes `WM_TIMER` pendientes, incluso si ya se programó otra captura.

[`src/capture_notice.h`](../src/capture_notice.h) mantiene un único aviso sin activar la ventana. Permite cancelar la cuenta atrás o abrir el editor si la apertura automática está desmarcada. Muestra también los fallos de captura. La aplicación cierra el aviso antes de iniciar la adquisición y solicita su exclusión mediante `WDA_EXCLUDEFROMCAPTURE`. Si no puede mostrarlo, usa la notificación de bandeja.

## Adquisición y color

Cada monitor usa un dispositivo D3D11 del adaptador que lo controla y una sesión de Windows Graphics Capture. Se recrean en cada operación para tolerar cambios de pantalla, suspensión y reinicio del controlador. La espera de fotograma está limitada a cinco segundos. El callback conserva las referencias y el estado compartido aunque venza el plazo.

La textura `R16G16B16A16_FLOAT` se copia a una textura de lectura para CPU. [`src/tone_mapping.h`](../src/tone_mapping.h) lee directamente las filas mapeadas, respetando `RowPitch`. Una tabla compartida convierte los 65 536 patrones FP16 a valores lineales. Otra tabla local acelera la salida sRGB de los canales que no precisan compresión.

El multiplicador de blanco se obtiene de `DISPLAYCONFIG_SDR_WHITE_LEVEL` para la ruta activa del monitor. Se divide el nivel por 1000 y se limita a 0,5–10. Si la consulta falla se usa 1. Los canales se normalizan mediante ese multiplicador. El ajuste **Color HDR** determina la transformación posterior.

| Modo | Conversión de los valores lineales normalizados |
|---|---|
| Adaptativo | Mide el pico de luminancia con los coeficientes 0,2126, 0,7152 y 0,0722. Si el pico supera 1,01, aplica una compresión exponencial a partir de 0,20 y escala juntos los tres canales. El pico usado en la curva se limita a 16. |
| Escritorio — SDR exacto | Aplica la transformación sRGB directa por canal. El blanco de referencia se convierte en 255 y los valores superiores quedan recortados. |
| Juego HDR — luces suaves | Usa el máximo de los tres canales. Para un exceso `x` sobre 0,80, el nivel de salida es `0,80 + 0,20 × x / (0,20 + x)`. Los tres canales reciben el mismo factor de escala. |

Solo Adaptativo necesita medir el pico antes de generar la imagen. Los otros dos modos lo calculan durante la conversión para el registro. Cada monitor registra su propio pico y blanco. El resumen de un recorte del escritorio conserva el mayor pico entre los monitores y el multiplicador del monitor de referencia. Estos valores pueden corresponder a zonas fuera del recorte final.

## Selector

La ventana `WS_EX_TOPMOST` muestra la composición congelada en coordenadas físicas del escritorio virtual. Cuando las dimensiones coinciden, utiliza una superficie DIB independiente. Cada movimiento invalida las posiciones antigua y nueva de la cruz, los bordes y la etiqueta de tamaño. El selector restaura los píxeles desde el fotograma original para que las marcas queden fuera del archivo. Si falla la creación de la superficie o hace falta escalar, usa `StretchDIBits`.

El selector recibe el ratón directamente. Libera temporalmente `ClipCursor`, oculta la barra mientras se arrastra y descarta regiones de menos de tres píxeles en cualquiera de sus dimensiones. `Espacio` alterna la barra antes de iniciar el gesto. Un temporizador de 100 ms intenta mantener el selector en primer plano mientras está abierto. Si Windows deniega el foco, todavía puede minimizarse la ventana anterior. Se evitan intentos de vincular la entrada con una ventana que Windows detecte bloqueada.

Al finalizar se intenta restablecer el foco y la restricción del cursor. El hook deja pasar `Alt + Tab` a Windows y avisa al selector para cancelar sin recuperar el foco anterior. El selector aplica la misma regla si detecta que la aplicación pierde la activación con `Alt` pulsado.

Para elegir una ventana se enumeran sus límites extendidos de DWM. Se excluyen ventanas invisibles, minimizadas, ocultas por DWM, auxiliares y aquellas con `WS_EX_LAYERED` y `WS_EX_TRANSPARENT` a la vez. Al confirmar, `IGraphicsCaptureItemInterop::CreateForWindow` adquiere un fotograma nuevo. Se aplica el blanco SDR del monitor correspondiente a la ventana, incluso si ocupa varias pantallas.

## Archivo y portapapeles

[`src/image_output.h`](../src/image_output.h) aplica una reducción proporcional opcional con el filtro Fant de WIC. El límite de resolución afecta a las dos salidas y al editor. WIC etiqueta los archivos como sRGB y codifica PNG en BGRA de 32 bits o JPEG en BGR de 24 bits con calidad y muestreo 4:4:4 o 4:2:0 explícitos.

Tras guardar, la aplicación prepara tres formatos a partir de los píxeles SDR previos a la compresión JPEG. Publica primero PNG, después `CF_DIBV5` sRGB con alfa opaco y finalmente `CF_DIB` de 24 bits con filas alineadas a cuatro bytes y orden de abajo arriba. Windows puede sintetizar `CF_BITMAP`. Si el portapapeles está ocupado, se intenta abrir hasta 40 veces con pausas de 25 ms. La publicación parcial queda registrada. El archivo ya guardado se conserva incluso si fallan todos los formatos.

Para reconocer su propia copia, el programa toma el número de secuencia al cerrar el portapapeles y comprueba el propietario. Si no puede confirmar la propiedad, desactiva la actualización automática de esa copia. El editor observa cambios mediante `WM_CLIPBOARDUPDATE`.

## Edición y privacidad

[`src/capture_editor.h`](../src/capture_editor.h) trabaja sobre una copia de la última captura de la sesión. La vista ajustada y la vista 1:1 transforman las coordenadas del ratón a píxeles de la imagen. La segunda admite desplazamiento por arrastre y rueda. GDI+ dibuja las anotaciones. **Ocultar** escribe negro opaco directamente en el búfer BGRA y redondea hacia fuera los bordes fraccionarios de la máscara.

Al terminar una ocultación se intenta sustituir únicamente la copia de la captura o de la última edición publicada desde esa ventana. Se compara la secuencia antes de codificar y se vuelve a comprobar con el portapapeles abierto, justo antes de vaciarlo. Si hubo cambios, se respeta el contenido ajeno y se señala que falta copiar. Deshacer y rehacer invalidan la secuencia para evitar que una ocultación posterior vuelva a publicar datos revelados. **Copiar edición** permite reemplazar el contenido y registrar una secuencia nueva.

**Guardar como** codifica un temporal junto al destino y lo sustituye al terminar correctamente. El archivo original permanece salvo sobrescritura expresa. Las versiones anteriores pueden seguir presentes en el historial del portapapeles, en disco y en memoria. El historial de deshacer conserva hasta 20 cambios con un presupuesto de 256 MiB y retiene al menos el último paso. El búfer de la última captura y la imagen actual del editor se almacenan aparte.

## Instalación, preferencias y diagnóstico

[`install.ps1`](../install.ps1) prefiere `dist\NativeHDRShot.exe`, después `bin\NativeHDRShot.exe` y por último una compilación Release local. Copia el ejecutable a `%ProgramFiles%\NativeHDRShot` y registra una tarea de inicio de sesión con permisos elevados. El [nivel 4 del Programador de tareas](https://learn.microsoft.com/en-us/windows/win32/taskschd/tasksettings-priority) corresponde a la clase de prioridad normal. Un mutex local limita la aplicación residente a una instancia por sesión.

Las preferencias de formato, calidad, resolución, color, retardo y apertura del editor se guardan en `HKCU\Software\NativeHDRShot`. El registro `%LOCALAPPDATA%\NativeHDRShot\NativeHDRShot.log` rota al superar 1 MiB y conserva la copia anterior como `NativeHDRShot.old.log`.

La línea de composición virtual muestra el tiempo total de preparación y tres tiempos por monitor. `WGC` incluye la consulta del blanco y la adquisición del fotograma, `map` mide el acceso de la CPU a la textura y `SDR` mide la conversión. Los monitores se procesan en paralelo, por lo que sus tiempos se solapan.

Consulta la [revisión de la beta 2](REVIEW-0.5.2.md) para conocer las pruebas y sus límites.
