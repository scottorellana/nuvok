# Modelo de amenazas para quien toca el código

Qué protege Nuvok, de quién, y qué se deja abierto a propósito. Sirve para dos
cosas: no romper una protección sin darse cuenta, y no «arreglar» algo que está
así porque salva vidas.

- **¿Encontraste un fallo explotable?** No lo escribas en un issue, un PR, un
  commit ni un documento: este repo es público. Sigue la
  [política de reporte](../SECURITY.md).
- Las medidas detrás de la parte médica están en
  [IA_SEGURIDAD.md](IA_SEGURIDAD.md).

## La regla que ordena todo

Cuando dos riesgos chocan, gana el que evita que alguien se quede sin ayuda.
`sos_auth.dart` lo dice así: ante la duda, es preferible una alarma que sigue
sonando de más a dejar de buscar a alguien. Por eso el SOS viaja sin cifrar,
sale aunque no haya GPS e ignora el ahorro de batería, mientras que la app no
envía por su cuenta una nota ni la clave de un canal.

## Qué se protege y de quién

| Qué | De quién o de qué |
|---|---|
| Que un SOS se oiga, se releve y no lo apague otro | Extraños cercanos, radios que fallan, errores propios |
| Que un consejo médico no haga daño | El propio modelo, que inventa con seguridad |
| Mensajes, voz y posición de un canal privado | Extraños en radio y los equipos que relevan |
| Notas, ajustes, ficha médica y claves de canal | Vecinos de la misma red local |
| Que lo que se instala sea lo que se publicó | Descargas cortadas, archivos alterados |
| Correo y clave de quien compra | Quien llame a la tienda sin permiso |

No se intenta proteger contra quien tiene el teléfono desbloqueado en la mano,
ni contra quien satura la radio.

## Fronteras de confianza

Lo que cruza una de estas líneas llega sin probar, aunque parezca de otro Nuvok.

### 1. Malla y SOS (`lib/modules/mesh/`)

- **Canales privados:** AES-256-GCM con una clave aleatoria de 256 bits que se
  comparte por código o QR. La cabecera va autenticada, menos `hopLimit`, que
  los relés tienen que bajar. Un mensaje alterado no se abre.
- **EMERGENCIA:** en claro. Cualquiera lo lee y cualquiera puede escribir en él.
  El remitente es un dato sin probar: no le des autoridad a nadie por su
  identificador.
- **Cancelar un SOS** tiene que exigir el secreto cuya huella viajó en ese SOS, y
  cierra solo ese. Sin huella conocida, la cancelación se rechaza. Un secreto
  revelado no se usa nunca en otro SOS: lo puede repetir cualquiera.
- **Relevar no es leer:** un equipo pasa mensajes de canales que no conoce sin
  poder abrirlos. De lo ajeno, solo guarda los SOS para entregarlos después,
  hasta 30 minutos y 20 mensajes.
- La posición periódica solo va a los canales a los que la persona se unió. Por
  EMERGENCIA salen coordenadas con un SOS y con cada punto, zona o ruta que la
  persona añade al mapa: se comparten solos, sin preguntar.
- También salen por EMERGENCIA, en claro, la ficha médica y la hora de un
  torniquete, pero solo si la persona pulsa compartir.

Lo vigilan `mesh_envelope_test`, `sos_auth_test`, `sos_carry_test`,
`mesh_service_test`, `sos_multiple_test` y `frag_test`.

### 2. Servidores locales

| Servidor | Quién llega | Qué puede servir |
|---|---|---|
| Lector ZIM (`zim_content_server.dart`) | Solo el propio equipo | Artículos del ZIM abierto |
| Motor de IA en Windows y Linux (`llama_server.dart`) | Solo el propio equipo | El modelo cargado |
| Pasar la app (`app_share.dart`) | La red local, mientras está encendido | Un solo archivo: el APK instalado. Hoy solo funciona en Android |
| `installer-server/` | La red local | Lo que haya en `dist/` y en su `downloads/`, y de la biblioteca solo `.zim`, `.pmtiles` y `.gguf` |
| `demo-server/` | La red local | Su carpeta `public/` |
| `scripts/serve_lan_apk.sh` | La red local | El APK y su página de descarga |

La carpeta `Nuvok/` nunca se sirve entera: ahí están también los ajustes, las
notas y las claves de la malla. Lo comprueba `installer_server_security_test`
contra el servidor real.

### 3. Descargas y actualizaciones

- **Actualizar la app** exige SHA-256 y tamaño exacto en el manifiesto, y que el
  instalador venga del mismo origen que él. Si sobra o falta un byte, se aborta.
  Nuvok nunca instala en silencio: abre el instalador y decide la persona.
- **Llevan hash fijo en el repo** los modelos del catálogo de especialistas y
  el contenido que viaja dentro del instalador. Antes de escribir que algo «se
  verifica por SHA-256», comprueba que esa descarga en concreto pasa el hash.
- Una descarga a medias vive como `.part` y solo toma su nombre al completarse.
  Si el archivo remoto cambió, no se pegan trozos de dos versiones.
- En Android, la firma del APK es lo que permite actualizar sin perder datos.
  Las claves están fuera del repo, y lo que compila CI no lleva firma oficial.

Lo vigilan `update_service_test`, `download_sha256_test`,
`download_resume_test` y `bundled_library_test`.

### 4. IA que responde preguntas médicas (`lib/modules/ai/`)

Aquí el atacante es el propio modelo. Sin fuentes, recomendó hielo sobre una
quemadura y aflojar un torniquete. Con la guía delante, acertó.

- Lo que impida que la guía llegue al prompt es un fallo de seguridad, no de
  calidad: recuperación, filtro de relevancia, recorte o tamaño de contexto.
- Si no cabe todo, `prompt_budget.dart` suelta primero los turnos viejos. Pero
  si las instrucciones y las fuentes ya llenan el contexto por sí solas, se
  recortan por el final, donde van las fuentes: no agrandes ese bloque sin subir
  el contexto. En Windows y Linux este recorte no se aplica.
- Cada respuesta dice si se apoya en fuentes o la generó la IA sin ellas. El
  especialista médico avisa siempre de que no reemplaza atención médica.
- Las guías se leen enteras sin modelo. Ese camino no puede depender de la IA.

Lo vigilan `rag_is_a_safety_barrier_test`, `prompt_budget_test`,
`ai_trust_test`, `ai_bubble_trust_test` y `emergency_guides_evidence_test`.

### 5. Tienda (`store-worker/`)

- El aviso de compra solo vale con su firma HMAC, comparada en tiempo constante
  y con el tamaño del cuerpo limitado antes de leerlo.
- Un reembolso revoca la clave, y repetir el aviso de compra no la revive.
- Clave desconocida y clave revocada reciben la misma respuesta.
- Se guardan número de pedido, correo, clave, estado, fecha y contador mensual.
  Si se configura un CRM, el correo también se envía allí. Los datos de tarjeta
  no se guardan.

Se prueba con `node --test store-worker/test/lib.test.mjs`, que cubre la lógica
de `lib.js`, no la base de datos ni el almacenamiento.

## Aceptado a propósito: no lo «arregles»

| Parece un fallo | Por qué está así |
|---|---|
| EMERGENCIA sin cifrar | Un desconocido sin clave previa tiene que poder oír el SOS. La interfaz lo avisa, y ese aviso no se quita |
| La identidad de malla no lleva firma | Son 8 bytes sin par de claves. Añadirla cambia el protocolo |
| Se releva a equipos y canales desconocidos | Sin eso no hay malla |
| La biblioteca no se cifra en disco | Se copia por USB y se recupera a mano. No tiene más protección que la del propio equipo |
| Pasar la app por red local sin contraseña | En una emergencia la fricción cuesta vidas, no datos |
| La IA puede usar conocimiento general | «Las fuentes son superpoder, no jaula»: se permite si va rotulado. El prompt sigue prohibiendo cambiar las cifras de las guías |
| El chat general, el traductor y el de apoyo emocional no llevan fuentes | No son el especialista médico. El de apoyo muestra primero el aviso de pulsar SOS o buscar ayuda si detecta una crisis |
| Las zonas que faltan en el mapa se piden a internet | Solo si la persona lo activa. Ese servidor ve qué zona mira |
| Sin cuentas ni activación; 25 descargas al mes | El código es GPL. El límite frena abusos, no copias |
| El manifiesto de versiones no lleva firma propia | Pendiente ya publicado en la [auditoría de Android](audits/android-security-audit-2026-07-06.md) |

Tampoco multipliques los avisos: uno que sale siempre deja de leerse
(`ai_bubble_trust_test`).

## Necesita decisión del mantenedor

Prepara la propuesta y las pruebas, pero no lo integres por tu cuenta:

- El formato `PM01`, el cifrado, la identidad, o quién puede cancelar un SOS.
- Qué datos viajan por EMERGENCIA.
- Un servidor nuevo que escuche en la red, o una carpeta más servida por uno que
  ya existe.
- Permisos nuevos, telemetría o cualquier dato que salga del equipo.
- Claves de firma, `applicationId`, `version.json` y publicar versiones.
- Quitar o suavizar un hash, un rótulo de la IA o un aviso médico; cambiar el
  modelo por defecto.
- Contenido médico crítico sin una fuente de
  [medical_evidence_baseline.md](medical_evidence_baseline.md).
- Desplegar la tienda, tocar sus secretos, su esquema, sus límites o precios.
- Divulgar una vulnerabilidad.

## Lo que puedes hacer sin preguntar

Validar mejor una entrada, poner tope a memoria o disco, añadir una prueba de
regresión o corregir un documento que contradice al código. Si la prueba
enseña cómo explotar un fallo que sigue abierto, va por el canal privado.

Antes de abrir el PR:

1. ¿El dato viene de fuera? Rutas, nombres de archivo, tamaños, coordenadas y
   cantidades se validan antes de usarlos.
2. ¿Un dato roto deja la app en pie? Se descarta el mensaje, no la malla.
3. ¿Pasan las pruebas de la frontera que tocaste? No edites una prueba de
   seguridad para que pase: si crees que está mal, explícalo en el PR.
4. ¿El diff lleva claves, `.env`, almacenes de firma o datos de personas?
