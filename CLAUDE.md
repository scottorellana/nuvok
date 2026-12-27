# Nuvok

App Flutter de emergencias que funciona sin internet: guías médicas, Wikipedia,
mapas, IA local y malla Bluetooth/WiFi. Repo público, GPL v3, en español, con un
solo mantenedor. La app se llama Nuvok; el ejecutable de Linux y Windows todavía
se llama `prepper_pad`.

## Lee antes de decidir

- [docs/PRODUCT.md](docs/PRODUCT.md): qué gana cuando chocan dos cosas buenas.
- [docs/DESIGN.md](docs/DESIGN.md): si tocas una pantalla o un texto visible.
- [docs/SECURITY.md](docs/SECURITY.md): si tocas malla, SOS, IA, descargas,
  servidores o tienda. Ahí está también lo que solo decide el mantenedor.
- [docs/IA_SEGURIDAD.md](docs/IA_SEGURIDAD.md): si tocas `lib/modules/ai/`.
- `docs/superpowers/specs/` y `plans/` son historia. Si no coinciden con el
  código, vale el código.

## Comprobar

```bash
flutter pub get
flutter analyze lib --no-fatal-infos                 # igual que CI
flutter test test/locale_service_test.dart           # una sola prueba
flutter test                                         # todo, unos 2 minutos
node --test store-worker/test/lib.test.mjs
python3 -m unittest discover -s scripts -p 'test_*.py'   # pide pillow y httpx
```

Antes de dar algo por terminado usa `/verify`: abre la app de verdad en Linux y
lista los fallos que ya existían. Todo cambio de comportamiento trae su prueba.

## Trampas

- **Flutter toca dos archivos versionados.** `pub get`, `analyze`, `test` y
  `build` reescriben `analysis_options.yaml` y
  `macos/Flutter/GeneratedPluginRegistrant.swift`. Déjalos fuera del commit si no
  eran tu cambio.
- **Versiones sin fijar.** CI usa el último Flutter estable y `pubspec.lock` no se
  versiona, así que algo puede romperse sin que nadie toque el código. Los avisos
  `info` por APIs obsoletas no son tuyos: no los arregles de paso.
- **CI no compila nada nativo.** Los tests leen Swift y Kotlin como texto.
  `build.yml` sí compila, pero solo con un tag `v*` o a mano. Si cambias código
  nativo, di que falta probarlo.
- **Los canales `nuvok/*` están escritos en Dart, Kotlin y Swift.** Una letra
  distinta deja muda a esa plataforma sin dar error; lo vigila
  `platform_channel_parity_test`.
- **Hay dos motores de IA.** iPhone, Android y macOS cargan `libppllm` dentro del
  proceso; Linux y Windows lanzan `llama-server`, que se busca en `bin/` junto al
  ejecutable y no en el `PATH`.
- **Los `.so` de Android están en el repo.** Cambiar `native/pp_llm/` no tiene
  efecto ahí hasta recompilarlos con `scripts/build_llm_android.sh` (pide el NDK).
- **No hay versión web.** Existe `web/`, pero la app usa `dart:ffi` y no compila
  para navegador. `website/` es el sitio, aparte.
- **Peso.** El contenido pesado se descarga, no se empaqueta. Si falla
  `bundle_weight_test`, el problema es el cambio, no la prueba. En `pubspec.yaml`
  se declara el archivo `wikipedia_mini.zim`, nunca la carpeta `zim/`.
- **Textos.** Van en `AppStrings` (`lib/core/locale_service.dart`) y se piden con
  `tr(context, 'clave')`. Pon los 7 idiomas a mano: para la mayoría de las claves
  la prueba solo exige español e inglés. Depósito y Mapas aún tienen textos fijos
  en español; no copies ese patrón.
- **Guías médicas.** Son 67 en 7 idiomas y las cifras deben coincidir en todos.
  No cambies una cifra o una maniobra sin una fuente de
  `docs/medical_evidence_baseline.md`.
- **Las fuentes del prompt son una barrera de seguridad.** Sin ellas el modelo da
  consejos que hacen daño. No agrandes el bloque de fuentes sin mirar
  `promptBudgetChars()`, ni recortes el system prompt para ahorrar.
- **Nada antes de `runApp` puede tumbar el arranque.** Una excepción en `main()`
  deja la pantalla negra; el almacenamiento puede no estar listo tras un reinicio.
- **Licencias de modelos.** Solo las que permiten uso comercial. Qwen 2.5 3B está
  excluido a propósito.

## No hagas

- Publicar binarios, ni en GitHub Releases ni en el repo: venderlos en nuvok.org es
  lo que financia el proyecto. `build.yml` deja solo artifacts de CI, a propósito.
- Correr despliegues (`wrangler deploy`, `scripts/deploy_website.sh`) ni crear
  tags `v*`. Ese script es anterior al muro de descarga; el proceso vigente está
  en `website/DEPLOY.md`.
- Editar una prueba de seguridad, licencias o peso para que pase.
- Escribir en el repo claves, datos personales, rutas de tu máquina o detalles de
  una vulnerabilidad abierta. Las vulnerabilidades van por
  [SECURITY.md](SECURITY.md).

## Commits y PR

En español. El título dice qué cambia para quien usa la app; el cuerpo, por qué,
qué se midió o se probó y qué quedó sin probar. Usa la plantilla de PR. Los
comentarios del código explican el motivo, no lo que ya se lee.
