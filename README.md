NKPConfig 1.8 - editor de nkpatcher.ini para la Xbox
NKPatcher 1.2 - soilengreen and Claude (Anthropic) 2026
=============================================================================

QUE ES
------
Un XBE que se lanza desde cualquier dash y permite cambiar con el mando
todos los ajustes de E:\NKP12\nkpatcher.ini (NKPatcher 1.2 U17 o posterior).
Usa las mismas reglas que NKPatcher: no deja poner valores no validos.

FICHEROS
--------
 nkpconfig.cpp        programa (pantalla, mando, menus)
 nkpini.cpp / .h      lectura, comprobacion y escritura del .ini
                      (C puro, sin cabeceras de la Xbox)
 ccipatch.cpp / .h    parche del loader CCI (el mismo que
                      parchear_loader_cci.bat; C puro, con su propio SHA1)
 default.jpg          icono para los dashes (256x256): chip de BIOS con un
                      parche de patchwork, dibujado para NKPConfig
 titleimage.bmp       el mismo icono a 128x128, para meterlo dentro del XBE
 titleimage.rdf       receta para bundler (XDK): bmp -> titleimage.xbx (DXT1)
 COPYING              licencia GPL v2 (texto oficial en ingles)
 LICENSE-font.txt     licencia de la fuente (DejaVu / Bitstream Vera)
 README.md            portada para GitHub (en ingles)
 font.h               fuente de 8x16 (sacada de DejaVu Sans Mono, licencia
                      libre de Bitstream Vera / DejaVu)
 NKPConfig.vcproj     proyecto de Visual Studio .NET 2003 para el XDK
 make_nkpconfig.bat   compilar desde la linea de comandos del XDK

COMPILAR
--------
 * Con Visual Studio .NET 2003 + XDK: abrir NKPConfig.vcproj, configuracion
   "Release | Xbox", Generar. El XBE sale en Release\default.xbe.
 * O con make_nkpconfig.bat (deja default.xbe en la carpeta). Desde la 1.6
   tambien mete el icono dentro del XBE: bundler convierte titleimage.bmp en
   obj\titleimage.xbx e imagebld lo usa con /TITLEIMAGE. Si bundler falla,
   avisa y el XBE sale sin icono (todo lo demas igual).
   Title ID: 4E4B0012 ("NK" + 0012, NKPatcher 1.2), con /TESTID en el .bat. Vale con
   doble clic: si no encuentra cl, monta el entorno a partir de la variable
   XDK (carpeta del XDK: xbox\bin\vc71, xbox\bin, xbox\include, xbox\lib).

 Si el compilador se queja de que IoCreateSymbolicLink, HalReturnToFirmware,
 MmAllocateContiguousMemory, MmPersistContiguousMemory o LaunchDataPage ya
 estan declarados (algunas versiones del XDK los traen), borra su
 declaracion del bloque extern "C" del principio de nkpconfig.cpp.

USO
---
 Copia default.xbe y default.jpg (el icono para el dash) a una carpeta de
 aplicaciones, por ejemplo E:\Apps\NKPConfig, y lanzalo.

 Lista de ajustes:
   Arriba / Abajo      elegir ajuste (tambien el stick izquierdo)
   Izquierda / Derecha cambiar el valor
   LT / RT             FAN de 10 en 10
   A                   DASH / DASH_DUALBOOT: explorador de archivos
                       IGR_*: capturar una combinacion
   Y                   DASH / DASH_DUALBOOT: teclado en pantalla
   X                   IGR_*: OFF / volver al valor anterior
   A                   CCI LOADERS: parchear / restaurar los loaders CCI
   Start               guardar
   Back                salir (pregunta si hay cambios sin guardar)

 Explorador (1.1): unidades C: E: F: G:, carpetas y solo los .xbe, por
   orden alfabetico. Empieza en la carpeta del dash actual.
   A entra en la carpeta / elige el .xbe, B sube, LT/RT pagina, Back cancela.
   Rutas de mas de 127 caracteres no se aceptan (limite de NKPatcher).
   Los caracteres que la fuente no tiene se ven como ?, pero la ruta se
   guarda tal cual.

 CCI LOADERS (1.2): lo mismo que parchear_loader_cci.bat en el PC, pero en
   la consola. Parchea el loader de Repackinator (Hermes attach, el antiguo
   y los dos nuevos con .cso) para que acepte los .cci con NKPatcher.
   1) A = parchear, X = restaurar los originales.
   2) A = E:\Games, F:\Games y G:\Games (las que existan),
      X = elegir otra carpeta con el explorador (X elige la carpeta en la
      que estas).
   Solo mira las carpetas que estan justo dentro (sin subcarpetas) con algun
   .cci y un default.xbe. Antes de tocar nada muestra cuantos hay y pide A.
   Parchear: el original pasa a default.xbe.cerbios y el parcheado se
     escribe como default.xbe. Si ya hay default.xbe.cerbios se da por
     parcheado. Lo que no es el loader Hermes o no se reconoce no se toca.
   Restaurar: default.xbe.cerbios vuelve a ser default.xbe.
   Al final, resumen con las carpetas que han dado problemas.

 Teclado en pantalla: A escribe, B borra, X vacia, Y anade "E:\",
   Start acepta (solo si la ruta es valida), Back cancela.

 Captura del IGR: manten pulsados los botones de la combinacion 2 segundos
   (minimo 2 botones). 8 segundos sin pulsar nada = cancelar.

 Al salir: A lanza el dash de DASH, X hace un reinicio completo (para que
   NKPatcher aplique los cambios), B vuelve a los ajustes.

 Al guardar se hace una copia del fichero anterior en E:\NKP12\nkpatcher.bak.
 El fichero se escribe entero con los comentarios en ingles de siempre (las
 lineas que no sean de NKPatcher se pierden; quedan en el .bak).

NOTAS
-----
 * Pantalla de 640x480 (vale con cualquier ajuste de video). Desde la 1.3
   el texto se dibuja en una textura lineal y la GPU la pasa a la pantalla
   (el back buffer de la Xbox va en mosaico y escrito por la CPU salia roto).
 * Monta C: E: F: G: X: Y: Z: igual que NKPatcher, para poder lanzar dashes
   de cualquier particion.
 * No lo he podido compilar ni probar en una Xbox (no tengo el XDK); la parte
   del .ini (nkpini.cpp) si esta probada en el PC con el nkpatcher.ini de
   ejemplo y con valores no validos.
 * ccipatch.cpp esta probado en el PC con los loaders antiguo, .cso y
   nuevo 2: el resultado es identico byte a byte al de parchear_loader_cci.bat.
   Parchear, repetir y restaurar estan probados sobre un disco simulado.

LICENCIA
--------
 * NKPConfig (codigo, icono default.jpg / titleimage.bmp y documentacion):
   GNU General Public License version 2. Texto completo en COPYING.
   Copyright (C) 2026 soilengreen and Claude (Anthropic).
 * La fuente de font.h sale de DejaVu Sans Mono y conserva su propia
   licencia (Bitstream Vera / DejaVu), no la GPL: ver LICENSE-font.txt.
 * Para compilarlo hace falta el XDK de Microsoft, que NO se incluye ni
   forma parte de este proyecto.
