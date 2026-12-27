# Diseño de la interfaz de Nuvok

Reglas para quien toque una pantalla, sea persona o agente. Cada regla lleva
una marca:

- **[test]**: hay una prueba que falla si se rompe.
- **[convención]**: el código la sigue, pero ninguna prueba la vigila.
- **[pendiente]**: es la meta; el código todavía no la cumple entera.

Si este documento y el código no coinciden, manda el código: corrige el
documento en el mismo PR.

## Principios

1. **Se diseña para manos temblando y treinta segundos de atención.** Lo que no
   está a la vista en el modo pánico, no existe (`test/panic_mode_test.dart`).
2. **La pantalla no finge.** Si el SOS sale sin coordenadas, nadie lo recibió o
   el Bluetooth está denegado, se dice, y se dice qué hacer.
3. **Lo vital no depende de una sola vía.** La alarma SOS suena, vibra y ocupa
   la pantalla: si una falla, quedan las otras.
4. **El idioma es infraestructura de seguridad.** Una app de emergencia que no
   se entiende está rota (`test/locale_service_test.dart`).
5. **Un aviso que sale siempre deja de leerse.** Se avisa cuando toca
   (`test/ai_bubble_trust_test.dart`).

## Color y contraste

Los colores viven en `lib/core/nuvok_colors.dart`. El tema es oscuro y único
(`lib/app.dart`). Contrastes calculados con la fórmula WCAG de la prueba:

| Color | Texto encima | Contraste |
|---|---|---|
| `background` / `card` / `cardElevated` | `text` | 15.4 / 14.3 / 12.9 |
| `background` / `card` / `cardElevated` | `dimText` | 5.4 / 5.1 / 4.5 (al límite) |
| `emergencyDark`, `emergencyDeep`, `oliveDark` | blanco | 5.6, 6.6, 5.5 |
| `emergency`, `caution`, `safe`, `olive`, `info` | **negro** | 6.0, 11.2, 11.2, 7.2, 9.5 |

- **Mínimo 4.5:1 en acciones críticas y en texto normal.** La app se usa bajo el
  sol, con humo o con el brillo al mínimo. [test] `test/contrast_test.dart`, solo
  para los pares que enumera: si añades un color de acción, añade su par.
- **Sobre un fondo de color, el texto y el icono salen de
  `NuvokColors.onColor(fondo)`**, nunca de un blanco fijo. El helper tiene
  prueba; que cada widget lo use, no. [pendiente]
- **`emergencyDark`, `emergencyDeep` y `oliveDark` son rellenos.** Como texto
  sobre el fondo de la app no llegan a 3.5:1. [convención]
- **Colores por nombre, no por literal hexadecimal.** Ajustes, Herramientas y el
  silbato aún repiten los valores a mano. [pendiente]
- **El color nunca es la única señal.** El estado lleva también icono o texto:
  ver `connection_banner.dart` y los vencimientos en `checklist_page.dart`.
  [convención]

## Marca

La fuente oficial es `assets/brand/nuvok/BRAND.md`. Lo esencial:

- Los PNG originales no se redibujan, recolorean, deforman ni recortan. Se
  comprueba con los SHA-256 de ese archivo. [convención]
- Paleta de identidad: negro o grafito, blanco metálico y oliva o dorado
  apagado. El naranja (`caution`) y el azul (`info`) son de la interfaz, no de
  la marca.
- El icono sale del emblema circular (`assets/branding/`, configurado en
  `pubspec.yaml`), no de una lámina de presentación.
- **Mira la imagen antes de publicarla.** Las letras de NUVOK en los dos lockups
  y en `nuvok_wordmark.png` son casi negras sobre transparencia: en fondo oscuro
  no se leen, aunque BRAND.md recomiende ahí los lockups. Y ambos lockups llevan
  una errata en el lema («SODREVIVE»); el correcto es
  `PREPARA • PROTÉGETE • SOBREVIVE`. Hasta que se regeneren, úsalos sobre fondo
  claro y no publiques ese lema. [pendiente]
- Un fork puede usar el código, no el nombre ni el logo (README, «Marca»).

## Texto e idiomas

Son siete: es, en, pt, fr, zh, ja, ht (`AppLanguage` en
`lib/core/locale_service.dart`).

- **Todo texto visible pasa por `AppStrings` con `tr(context, 'clave')`**,
  incluidos `tooltip` y las etiquetas de `Semantics`. Nada de
  `lang == 'es' ? … : …`: deja en inglés a cinco idiomas. [pendiente]
- **Una clave nueva lleva las 7 traducciones.** La prueba solo exige es y en,
  salvo para `coreKeys`, donde exige las siete. Si el texto es de emergencia, SOS
  o malla, añade la clave a `coreKeys`. [test] `test/locale_service_test.dart`
- **`LocaleProvider` va en el `builder` de `MaterialApp`, no en `home`.** Dentro de
  `home`, las pantallas, diálogos y hojas que se abren después salen en español.
  [test] `test/locale_reaches_pushed_routes_test.dart`
- Si falta un idioma se cae a inglés y luego a español. Sin palabras inglesas
  sueltas en el español. [test] misma prueba
- **Las 67 guías existen en los 7 idiomas, sin mezclar.** Editar una es editar
  siete. [test] `test/emergency_guide_localization_contract_test.dart`
- **Ningún idioma recibe menos pasos.** En chino o japonés una instrucción
  completa cabe en dos caracteres: no filtres por longitud. Tampoco adivines el
  idioma leyendo el texto: se recibe en `guide.lang`. [test]
  `test/critical_steps_cjk_test.dart`, `test/critical_steps_lang_test.dart`
- Las imágenes no llevan texto incrustado; los rótulos los pone la app.
  [convención] `docs/emergency_media_prompt_pack.md`

## Pantallas de emergencia

- **En el modo pánico, LLAMAR va primero y marca de verdad.** En la hoja de
  teléfonos, copiar queda en la pulsación larga. [test]
  `test/panic_mode_test.dart` comprueba que el botón existe y que la hoja no
  copia al tocar; el orden no lo vigila.
- **Siempre hay salida para quien no sabe qué pasa**: la celda «NO SÉ» abre el
  árbol de decisión, con una pregunta por pantalla. [test] la misma, y
  `test/decision_tree_test.dart`
- **Primero qué hacer, después cómo se ve**: los pasos críticos van antes que la
  foto. [test] `test/guide_reader_order_test.dart`
- **Lo que se usa con las manos ocupadas arranca solo.** El metrónomo de RCP
  suena al abrirse. [test] `test/rcp_metronome_test.dart`
- **La pantalla no se duerme** mientras una función vital la necesita:
  `ScreenAwake.acquire/release`, no `WakelockPlus` directo. [test] la lógica, en
  `test/screen_awake_test.dart`
- **Varios SOS conviven en pantalla**; cancelar uno no calla a los demás. [test]
  `test/sos_multiple_test.dart`
- **El estado del SOS es el real**: sin GPS lo dice, y sin acuse no afirma que
  alguien oyó. [test] `test/sos_without_fix_test.dart`, `test/sos_ack_test.dart`
- **No se pide un permiso mientras alguien solo revisa su preparación**: enseña a
  decir «no» por reflejo. [convención] `LocationService.hasPermission`
- **La IA muestra su procedencia** y avisa en terreno clínico. [test]
  `test/ai_trust_test.dart`, `test/ai_bubble_trust_test.dart`
- **Las guías de técnica médica usan fotos de contexto**; la maniobra se explica
  con diagramas y pasos escritos. `test/emergency_guide_media_test.dart` revisa la
  política y el prompt registrados, no la foto: mírala tú. [pendiente]
- **La foto principal de cada guía lleva texto alternativo útil.** [test] la
  misma, solo por longitud

## Accesibilidad

Estas reglas vienen de `AUDIT_WCAG_2026-07-04.md` y de fallos corregidos
después. Esa auditoría es una foto de su fecha: comprueba el hallazgo en el
código antes de citarlo.

- **Todo control hecho con `InkWell` o `GestureDetector` lleva `Semantics` con
  `button: true` y una etiqueta que diga qué hace.** Todo `IconButton` lleva
  `tooltip`. [pendiente]
- **Lo urgente que aparece solo se anuncia** con `liveRegion: true`: SOS entrante,
  alarma y batería baja. [convención] `lib/app.dart`, `sos_alarm.dart`
- **El texto grande del sistema no puede sacar un botón de la pantalla.** Un
  `fontSize` fijo también crece con ese ajuste, así que el contenedor debe poder
  deslizarse. La alarma SOS se prueba a 1.0, 1.6 y 2.0. [test]
  `test/sos_alarm_a11y_test.dart`. En el resto de pantallas vitales: [pendiente]
- **Información vital en 14 o más**; el cuerpo del tema es 16 y 18. [pendiente]
- **Blancos táctiles**: `FilledButton` mide 88×52 como mínimo por tema. Alturas en
  emergencia: 52 en LLAMAR, 64 en la barra de pánico, 76 en el árbol, 80 en la
  alarma. Torniquete, ficha ICE y modos se quedan en 44. [convención]

## Pantallas chicas y grandes

- **Las 11 pantallas principales se dibujan sin desbordes en 6 tamaños**, de
  360×800 a 1440×900. Una pantalla nueva se añade a la matriz. [test]
  `test/responsive_ux_matrix_test.dart`, que corre en un idioma y con texto normal
- Menos de 700 de ancho: barra inferior con 4 módulos y «Más» como máximo. Desde
  700: riel lateral que se desliza. [test] el máximo de 4, en
  `test/ui_button_smoke_test.dart`
- En Emergencia toda la página es un solo scroll. [test]
  `test/emergency_page_phone_scroll_test.dart`
- Botones o chips que quizá no quepan van en `Wrap`, no en `Row`. El lector de
  guías se limita a 760 de ancho. [convención] `emergency_page.dart`

## Antes de dar por terminada una pantalla

```bash
flutter analyze lib --no-fatal-infos   # como en CI
flutter test test/contrast_test.dart test/responsive_ux_matrix_test.dart \
  test/locale_service_test.dart test/panic_mode_i18n_test.dart
flutter test   # la suite completa, como en CI
```

Ábrela además en un idioma que no sea español, llegando a ella por la app y no
aislada, y con el texto del sistema al doble.
