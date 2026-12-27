# Principios de producto

Para decidir cuando un cambio obliga a elegir entre dos cosas buenas. Cada
principio sale de decisiones que ya están en el código, los tests o los diseños
de `docs/superpowers/specs/`; el ejemplo dice dónde mirar.

- Si un documento antiguo y el código no coinciden, vale el código. Los más
  viejos llaman a la app «Prepper Pad» y cuentan decisiones que ya cambiaron.
- Si el código y un principio de esta página no coinciden, no lo tomes como
  precedente: probablemente es un fallo. Dilo en el PR o abre un issue.

## Para quién es

Para alguien sin formación médica y asustado, en un apagón o un desastre, con el
teléfono que ya tenía. No puede comprobar si lo que lee es cierto, y puede que
no hable español: las 67 guías existen en siete idiomas (es, en, pt, fr, zh, ja,
ht).

Antes de añadir algo, responde a la pregunta de la plantilla de propuestas: ¿en
qué momento de una emergencia ayuda esto? Si no hay respuesta, para y pregúntalo
en un issue.

## Principios

### 1. Sin red tiene que funcionar

Internet sirve para prepararse, no para usar la app. Hoy solo se usa para
descargar contenido, mirar si hay versión nueva y, si la persona lo activa,
rellenar huecos del mapa. Nada de eso bloquea el resto de la app.

**Decide:** una función nueva no puede depender de la red en el momento de
usarla. Si necesita datos, se descargan antes o viajan en el instalador.

**Ejemplo:** `lib/main.dart` llega a mostrar la app aunque falle el
almacenamiento, porque Android puede tenerlo cifrado justo después de un
reinicio (`test/library_survives_storage_failure_test.dart`).

### 2. Lo vital no depende de la IA

**Decide:** si algo se resuelve con una guía, una pregunta de sí o no o una
fórmula, no le pongas un modelo delante.

**Ejemplo:** el árbol de decisión no usa IA, las calculadoras rechazan un peso
fuera de rango en vez de extrapolar, y si el motor de IA no arranca los
especialistas médico y de supervivencia contestan con el texto de la guía
(`strictAnswer`).

### 3. La guía manda sobre el modelo

Medido: sin fuentes, el modelo recomienda hielo sobre una quemadura; con la guía
delante, contesta bien ([IA_SEGURIDAD.md](IA_SEGURIDAD.md)).

**Decide:** un cambio que impida que las fuentes lleguen al modelo es un fallo de
seguridad, aunque la app vaya más rápida. Lo que el modelo diga de memoria se
marca como tal.

**Ejemplo:** `prompt_budget.dart` suelta los turnos viejos de la conversación
antes que las fuentes.

### 4. Un SOS va por delante de lo demás

**Decide:** ante la duda, mejor una alarma de más que una persona a la que
dejamos de buscar. Toda medida de ahorro debe comprobar antes si hay un SOS en
marcha.

**Ejemplo:** `resolvePowerMode` pide la radio al máximo si hay un SOS, con
cualquier batería, y el ahorro no puede apagar la malla con un SOS propio en
marcha (`saverMayStopMesh`). `sos_auth.dart` rechaza una cancelación que no puede
comprobar. El canal EMERGENCIA va sin cifrar para que lo oiga un desconocido.

### 5. La batería es lo que se agota

**Decide:** todo lo que quede encendido en segundo plano tiene que justificar su
gasto. El modo ahorro solo se enciende por su cuenta en estado crítico, y si la
persona lo apaga, se respeta.

**Ejemplo:** el modelo se suelta a los 45 segundos en segundo plano. Sin SOS ni
cargador, la escucha Bluetooth se espacia por tramos desde el 50 % de batería
(`power_policy.dart`), y el modo ahorro salta al 10 % o menos
(`battery_policy.dart`).

### 6. El teléfono modesto es el caso normal

**Decide:** una mejora para equipos nuevos se añade al lado; no sube el mínimo.
Si no puedes medir el equipo, propón lo pequeño.

**Ejemplo:** Android lleva varias versiones de la librería de CPU del motor de IA
y elige una al arrancarlo, porque compilar solo para chips recientes cerraría la
app en un Cortex-A53. En el primer arranque se propone un modelo que ocupe como
mucho el 80 % de la RAM libre, o el más pequeño si ninguno cabe; si no se pudo
medir, uno de 1,5 GB o menos (`starter_plan.dart`). El contenido empaquetado no
puede superar 150 MB (`test/bundle_weight_test.dart`).

### 7. Decir la verdad sobre lo que está pasando

Un botón que no hace nada o un estado optimista es peor que no tenerlo: alguien
va a decidir si se queda quieto o camina según lo que diga la pantalla.

**Decide:** si no se sabe, se dice que no se sabe. Si la plataforma no lo
permite, se dice también.

**Ejemplo:** un SOS sin GPS avisa «Te oyen, no saben dónde estás», y las
confirmaciones cuentan vecinos distintos, no mensajes (`sos_receipt.dart`).

### 8. Sin cuentas, sin telemetría, sin candados

**Decide:** no añadas registro, analítica ni activación. Lo que se le pregunta a
la IA se procesa en el equipo.

**Ejemplo:** la app no pide la clave de compra para funcionar, y una
actualización nunca se instala sola.

## Cuando chocan dos cosas buenas

| Gana | Sobre | Dónde está decidido |
|---|---|---|
| Riesgo de muerte inmediato | El entorno que eligió la persona | `emergency_retriever.dart` (`boostByMode`) |
| Cómo contesta un modelo a preguntas médicas, medido | Que sea más nuevo | `model_catalog.dart` |
| Dejar descargar si no se pudo medir el disco | Bloquear por prudencia | `disk_space.dart` |
| Instalador ligero | Traerlo todo dentro | `bundle_weight_test.dart` |
| Pasar la app a un vecino sin red | Vender esa copia | `app_share.dart` y el [diseño del muro de descarga](superpowers/specs/2026-07-29-muro-de-descarga-design.md) |

## Fuera de alcance, a propósito

- **Diagnosticar o sustituir atención médica.** Las guías no copian manuales de
  cursos: usan consenso público ([base científica](medical_evidence_baseline.md)).
- **Que la app dependa de un servidor nuestro.** Tampoco hay sincronización en la
  nube: el contenido se copia entre equipos en una carpeta.
- **Anonimato o resistencia a interferencias en la malla.** Lo que protege y lo
  que no está en [SECURITY.md](../SECURITY.md).
- **Guardar en disco las conversaciones con la IA.**
- **Prometer lo que no se probó en hardware real.** Windows y Linux siguen
  pendientes, y CI solo los compila al lanzar `build.yml` a mano o con un tag. La
  radio LoRa es opcional y viene apagada.
- **App Store, por ahora.** La GPL v3 no es compatible con sus términos. Publicar
  ahí exige doble licencia, y eso lo decide el titular, no un PR.

## Cómo se financia y qué implica

El código es GPL v3 y compilarlo es gratis, siempre. El modelo es vender en
nuvok.org los binarios oficiales ($99, pago único). Se cobra la
descarga, no el uso. De ahí salen reglas concretas:

- **No publiques binarios.** Nada de GitHub Releases ni de subir APK o DMG al
  repo. `build.yml` solo deja artifacts de CI para comprobar que compila, y el
  job que publicaba Releases se quitó a propósito.
- **El camino gratis tiene que seguir sano.** Si un cambio rompe
  `scripts/bootstrap.sh` o los pasos del README, se arregla como cualquier otro
  fallo.
- **No cierres el paso de teléfono a teléfono.** Regala copias y está bien: así
  llega la app a quien no tiene red, y la GPL lo permite.
- **Solo modelos que se puedan distribuir en un producto que se vende.**
  `test/model_licenses_test.dart` rechaza las licencias no comerciales.
- **Los builds de tienda no buscan actualizaciones:** de eso se ocupa la tienda.
  Van con `STORE_BUILD=true`, por `scripts/build_store.sh`.
- **Las contribuciones externas piden CLA** ([CONTRIBUTING.md](../CONTRIBUTING.md)),
  para poder ofrecer esa doble licencia. El nombre y el logo no entran en la GPL.
