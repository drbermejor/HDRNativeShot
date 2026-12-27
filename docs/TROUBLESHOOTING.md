# Solución de problemas

## Impr Pant abre Recortes o no responde

1. Haz doble clic en el icono de NativeHDRShot. Si aparece una cuenta atrás, prueba **Retardo → Sin retardo**. Este ajuste también afecta a los atajos y se conserva al reiniciar.
2. Prueba `Ctrl + Mayús + F11`. Si funciona, abre **Configuración** y revisa el estado de **Impr Pant**.
3. Si otra herramienta se adelanta, revisa sus atajos y la opción de abrir Recortes con Impr Pant en **Windows → Configuración → Accesibilidad → Teclado**. El instalador conserva esa preferencia de Windows.

| Estado | Qué hacer |
|---|---|
| **Protegido por hook nativo** | Si se abre otro capturador, pulsa **Renovar control de Impr Pant**. El estado refleja la instalación del hook y puede tardar en detectar una pérdida de control. |
| **Reserva activa** | Si la reserva recibe la tecla, NativeHDRShot intenta reinstalar el hook automáticamente. Si sigue el aviso, pulsa **Recuperar Impr Pant**. |
| **No disponible** | Usa el doble clic de bandeja o el atajo alternativo. Cierra la aplicación que ocupa la tecla y vuelve a intentar recuperarla. |

El registro de inicio muestra por separado el estado del hook, de la reserva y de `Ctrl + Mayús + F11`. Las combinaciones como `Alt + Impr Pant` y `Win + Impr Pant` se dejan pasar a Windows.

## Falta el icono de bandeja

Comprueba los iconos ocultos junto al reloj. Si acaba de arrancar o reiniciarse el Explorador, espera hasta 30 segundos. NativeHDRShot reintenta añadir el icono y responde a la recreación de la barra de tareas.

Si sigue sin aparecer, comprueba en el Administrador de tareas si se ejecuta `NativeHDRShot.exe`. Si está detenido, abre el Programador de tareas y ejecuta la tarea `NativeHDRShot`. Si falta o apunta a otro archivo, guarda las ediciones pendientes y ejecuta `install.cmd` desde el paquete completo.

## Tras actualizar sigo viendo la versión anterior

En **Propiedades → Detalles** de `%ProgramFiles%\NativeHDRShot\NativeHDRShot.exe` comprueba la versión de producto. El instalador elige `dist\NativeHDRShot.exe` antes que `bin\NativeHDRShot.exe`, incluso si acabas de compilar el proyecto.

Para probar tu propia compilación, cierra la instancia residente desde **Salir** y ejecuta el archivo de `bin`. Para actualizar la instalación distribuida y su tarea de inicio con prioridad normal, utiliza `install.cmd` del paquete actualizado. El ejecutable distribuido está sin firmar y Windows puede mostrar una advertencia. Consulta las [instrucciones de instalación y verificación](../README.md#instalación-y-actualización).

## La barra tapa el punto donde quiero empezar

Pulsa `Espacio` antes de arrastrar. La barra se oculta y puedes empezar la selección en esa zona. Usa `R` para Región, `V` para Ventana o `P` para Pantalla. Un clic o un rectángulo de menos de tres píxeles de ancho o alto mantiene abierto el selector. `Enter` guarda todos los monitores.

Si una superposición sigue apareciendo como ventana elegible, prueba Región. Para capturar un instante preciso de un vídeo o juego, usa Región o Pantalla. El modo Ventana obtiene un fotograma nuevo al confirmar.

## El juego se minimiza, la selección pierde el foco o aparece una pantalla negra

La selección utiliza una copia del escritorio obtenida antes de solicitar el primer plano. Si Windows deniega el foco, el selector puede minimizar temporalmente la ventana anterior. Al terminar intenta restaurarla. Para salir sin guardar usa `Esc` o el botón derecho. `Alt + Tab` cancela la selección y deja el foco en la aplicación elegida.

Si el editor interrumpe el juego después de capturar, desmarca **Abrir editor al capturar** en Configuración. El aviso permite abrirlo con un clic. También puedes hacerlo desde **Editar última captura (original)…** en la bandeja.

Si falla la pantalla completa exclusiva, prueba el modo ventana sin bordes. Para capturar aplicaciones elevadas, comprueba que la instalación se inició desde la tarea y que el registro contiene `integridad=elevada`. El escritorio seguro de UAC, los contenidos protegidos y las aplicaciones que excluyen sus ventanas de la captura pueden producir imágenes negras o errores.

## Faltan pantallas o cambia el brillo entre capturas

Comprueba la disposición en **Configuración de Windows → Sistema → Pantalla** y busca `Fotograma virtual compuesto con` en el registro. La línea indica cuántos monitores se capturaron y el tiempo total. Cada monitor incluye resolución, pico, blanco y tiempos de adquisición (`WGC`), acceso a la textura (`map`) y conversión (`SDR`).

El blanco SDR se consulta en cada adquisición. Después de cambiar el brillo de contenido SDR de Windows, toma una captura nueva. En **Configuración → Color HDR** prueba el modo que corresponda al problema.

- Si una ventana blanca se oscurece al aparecer un reflejo en otra zona del monitor, cambia de **Adaptativo** a **Escritorio — SDR exacto**.
- Si las luces intensas se convierten en manchas blancas, prueba **Juego HDR — luces suaves**. Este modo comprime las altas luces y puede bajar ligeramente el blanco de referencia.
- Si necesitas comparar con la beta 1, selecciona **Adaptativo**. Su curva depende del pico de cada monitor, incluso de zonas fuera del recorte.

## He tapado datos y quiero comprobar qué voy a pegar

Mira el estado al pie del editor. **Ocultar** actualiza el portapapeles si todavía pertenece a esa captura o a la última copia de ese editor. Si otra aplicación ha copiado algo, se respeta su contenido. Pulsa **Copiar edición** y comprueba la imagen en el destino antes de enviarla. Con el cursor en el campo de texto, `Ctrl + C` copia la selección de texto.

**Guardar como** y **Recortar** dejan el portapapeles intacto. Tras **Deshacer** o **Rehacer**, debes copiar la edición expresamente para reactivar la actualización automática de **Ocultar**. Para compartir un archivo, selecciona la copia editada. El original en Imágenes y las entradas anteriores del historial del portapapeles pueden seguir mostrando la zona sensible.

Para comprobar una máscara píxel a píxel, pulsa `Ctrl + 1`. Desplázate con el botón central, con `Espacio` y arrastre o con la rueda. `Mayús` y rueda desplazan en horizontal. `Ctrl + 0` vuelve a ajustar la vista.

## No puedo pegar en Steam u otra aplicación

Si el aviso indica **Captura guardada sin copiar**, abre el editor y pulsa **Copiar edición**. El archivo sigue disponible en **Abrir carpeta de capturas**. El registro distingue el portapapeles ocupado de un fallo al publicar alguno de los formatos PNG, DIBV5 y DIB.

Prueba a pegar un recorte pequeño en Paint y después en un campo del destino que admita imágenes. Si solo falla el destino, prueba **Ligera — compartir** o adjunta el archivo. La presencia de varios formatos no garantiza que cada versión de Steam acepte las imágenes en todos los campos.

Si el pegado pesa demasiado, reduce **Lado máximo** a 1280 o 1920 px. La calidad JPEG solo modifica el archivo. El límite de resolución afecta también a los píxeles que se copian.

## No encuentro el archivo o quiero informar de un error

Elige **Abrir carpeta de capturas** y entra en la carpeta del mes, `AAAA-MM`. Si la carpeta Imágenes está redirigida o sincronizada, comprueba que esté disponible y permita escritura.

El registro está en `%LOCALAPPDATA%\NativeHDRShot\NativeHDRShot.log`. Para informar de un error, incluye la versión de NativeHDRShot y de Windows, GPU y controlador, monitores y escalado, estado HDR, modo de color, pasos para reproducirlo y líneas relevantes del registro. Revisa antes las rutas personales. La [revisión de la beta 2](REVIEW-0.5.2.md) recoge las pruebas y limitaciones conocidas.
