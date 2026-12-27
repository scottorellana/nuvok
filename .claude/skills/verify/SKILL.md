---
name: verify
description: Comprueba un cambio de Nuvok de punta a punta, no solo con pruebas unitarias. Abre la app real en Linux y toma capturas, recorre la tienda en local, sirve el instalador y el sitio. Úsala antes de dar por terminado un cambio de comportamiento, antes de abrir un PR o cuando pidan probar, verificar o ver algo funcionando.
user-invocable: true
---

# Verificar un cambio

Pruebas en verde no bastan: hay que ver el cambio funcionando. Todo se corre
desde la raíz del repo, y cada bloque en una sola llamada: las variables no
sobreviven a la siguiente.

1. Mira qué se tocó: `git status --short` y `git diff --stat`.
2. Corre el bloque de cada área tocada.
3. Usa lo que cambiaste como lo usaría alguien, y prueba también el caso malo:
   sin red, sin permiso, dato roto, otro idioma, pantalla chica.
4. Si algo falla, compáralo con «Fallos conocidos» antes de culpar a tu cambio.
   Si es tuyo, arréglalo y vuelve al paso 2.
5. Entrega la evidencia (abajo).

## App (`lib/`, `assets/`, `test/`, `pubspec.yaml`)

```bash
flutter analyze lib --no-fatal-infos
flutter test test/locale_service_test.dart   # primero la prueba de lo que tocaste
flutter test                                 # luego la suite completa
```

Después abre la app. Receta para Linux sin pantalla, probada en Ubuntu 24.04:

```bash
sudo apt-get install -y ninja-build libgtk-3-dev cmake clang libzstd1 liblzma5 \
  xvfb xdotool imagemagick
flutter build linux --debug
```

```bash
export V=/tmp/nuvok-verify DISPLAY=:97 LIBGL_ALWAYS_SOFTWARE=1
mkdir -p $V/home
Xvfb :97 -screen 0 1280x900x24 >$V/xvfb.log 2>&1 &
sleep 2
HOME=$V/home LANG=es_ES.UTF-8 build/linux/*/debug/bundle/prepper_pad >$V/app.log 2>&1 &
sleep 12
import -window root $V/1.png                              # captura: ábrela y mírala
xdotool mousemove 28 28 click 1; sleep 2                  # la X de «Prepara tu Nuvok»
xdotool mousemove 640 199 click 1; sleep 1                # buscador de Emergencia
xdotool type --delay 80 'sangrado'; sleep 2
import -window root $V/2.png
xdotool windowsize $(xdotool search --onlyvisible --class prepper_pad | tail -1) 412 850
sleep 2; import -window root -crop 412x850+0+0 $V/3.png   # como teléfono (menos de 700 de ancho)
```

- `HOME` va aparte porque la app crea y lee `$HOME/Nuvok`. Para repetir el primer
  arranque, `rm -rf /tmp/nuvok-verify/home`: con la ruta escrita, nunca con `$V`,
  que en otra llamada está vacía y borraría `/home`.
- Con `LANG=en_US.UTF-8` sale en inglés. Llega a tu pantalla tocando la app: hay
  fallos de idioma que no se ven si la montas aislada en una prueba.
- Las coordenadas son de 1280×720, el tamaño inicial de la ventana. Mira la
  captura antes de cada clic; si sale negra, espera más y repítela. Con
  `xdotool click 5` baja la página. En otra llamada, repite `export DISPLAY=:97`.
- No toques «Descargar», «Mejorar IA» ni la tarjeta de un especialista sin
  modelo: baja gigabytes de verdad.
- No lances un SOS si hay otros Nuvok en tu red: la app entra en la malla WiFi al
  abrir y les suena la alarma de verdad.
- Si tocaste el SOS, no te fíes de la pantalla: dijo «seguimos emitiendo» sin que
  saliera nada. Escucha el grupo UDP 239.255.77.77:47777 y decodifica cada paquete
  con `MeshEnvelope.decode`: debe verse un `sos` al pedirlo y otro cada minuto.
- Si tocaste la IA médica, comprueba que la guía contesta cuando no hay motor.
  Antes de abrir la app, `mkdir -p /tmp/nuvok-verify/home/Nuvok/models && touch
  /tmp/nuvok-verify/home/Nuvok/models/qwen2.5-0.5b-instruct-q4_k_m.gguf` (con esa
  carpeta creada ya no sale «Prepara tu Nuvok»). Luego Asistente IA → Vera → «le
  pongo hielo a una quemadura»: debe salir «Respuesta directa de la guía» con la
  de quemaduras.
- Revisa `/tmp/nuvok-verify/app.log`. En un contenedor son normales los avisos de
  Gtk y las excepciones de `/var/run/dbus/system_bus_socket`; cualquier otra, no.
- Al terminar: `pkill prepper_pad; pkill Xvfb`.

Esta receta no prueba Bluetooth, WiFi Direct, el modelo de IA ni las
compilaciones de Android, iPhone, macOS y Windows. Compilar para macOS, Android y
iPhone está en `README.md`; Windows, solo en `.github/workflows/build.yml`; la
malla entre dos aparatos, en `docs/PRUEBAS_OFFLINE.md`. Si tu cambio va por ahí y
no puedes correrlo, dilo como pendiente. Nada de «debería funcionar».

## Tienda (`store-worker/`)

```bash
node --test store-worker/test/lib.test.mjs
```

Eso cubre solo `lib.js`. Para recorrer compra, descarga y reembolso, trabaja en
una copia, para no mezclar datos de prueba con el repo. Todo va con
`--local`. Nunca uses `--remote`: toca la base y los archivos reales.

```bash
rm -rf /tmp/nuvok-worker && cp -r store-worker /tmp/nuvok-worker && cd /tmp/nuvok-worker
echo 'LS_SIGNING_SECRET=prueba-local' > .dev.vars
echo '{"version":"0.0.0","files":[{"os":"android","name":"prueba.apk","bytes":10}]}' > r.json
echo 0123456789 > prueba.apk
npx --yes wrangler@4 d1 execute nuvok-purchases --local --file=schema.sql
npx wrangler@4 r2 object put nuvok-releases/releases.json --local --file=r.json
npx wrangler@4 r2 object put nuvok-releases/prueba.apk --local --file=prueba.apk
npx wrangler@4 dev --local --port 8787 >dev.log 2>&1 &
sleep 12
# EVENTO y SECRETO van con nombre: Claude Code cambia los $ con número por los
# argumentos con que se llama a la skill.
aviso() {
  B="{\"meta\":{\"event_name\":\"$EVENTO\"},\"data\":{\"id\":1,\"attributes\":{\"user_email\":\"prueba@example.com\"}}}"
  F=$(printf '%s' "$B" | openssl dgst -sha256 -hmac "$SECRETO" | awk '{print $NF}')
  curl -s -w ' [%{http_code}]\n' -H "X-Signature: $F" -d "$B" localhost:8787/webhook/lemonsqueezy
}
EVENTO=order_created SECRETO=otro-secreto aviso     # 401
EVENTO=order_created SECRETO=prueba-local aviso     # 200
CLAVE=$(npx wrangler@4 d1 execute nuvok-purchases --local --json \
  --command 'SELECT key FROM purchases' 2>/dev/null | grep -oE '[0-9a-f-]{36}' | head -1)
curl -s -w ' [%{http_code}]\n' "localhost:8787/api/dl/prueba.apk?key=$CLAVE"   # 200
EVENTO=order_refunded SECRETO=prueba-local aviso    # 200
curl -s -w ' [%{http_code}]\n' "localhost:8787/api/dl/prueba.apk?key=$CLAVE"   # 403
pkill -f 'bin/[w]rangler dev'
```

## Instalador en red local (`installer-server/`)

```bash
flutter test test/installer_server_security_test.dart   # levanta el servidor real
```

```bash
mkdir -p /tmp/nuvok-inst/Nuvok/notes && echo privado > /tmp/nuvok-inst/Nuvok/notes/a.md
HOME=/tmp/nuvok-inst PORT=8950 node installer-server/server.js >/tmp/nuvok-inst/log 2>&1 & PID=$!
sleep 2
for p in / /api/status /api/content /version.json /content/notes/a.md; do
  curl -s -o /dev/null -w "%{http_code} $p\n" "localhost:8950$p"
done                                                    # la nota da 403; el resto, 200
kill $PID
```

## Scripts de Python (`scripts/*.py`, guías y tutoriales)

```bash
python3 -m venv /tmp/nuvok-venv && /tmp/nuvok-venv/bin/pip install -q pillow httpx
/tmp/nuvok-venv/bin/python -B -m unittest discover -s scripts -p 'test_*.py'
/tmp/nuvok-venv/bin/python -B scripts/validate_emergency_guide_translations.py
```

No corras los scripts `generate_*`, `translate_*` ni `audit_*`: llaman a servicios
externos o reescriben contenido médico.

## Sitio (`website/`)

```bash
node --check website/app.js && node --check website/i18n.js
python3 -m http.server 4599 --directory website >/dev/null 2>&1 & PID=$!
sleep 1
google-chrome --headless --no-sandbox --window-size=1280,800 \
  --screenshot=/tmp/nuvok-web.png http://127.0.0.1:4599/
kill $PID
```

Mira la captura. Revisa también `/descargas.html`, el ancho de teléfono y el
cambio ES/EN. Sin el Worker delante, `/api/*` da 404 y es normal.

## Fallos conocidos

No los causa tu cambio. Si arreglas uno, bórralo de aquí.

- **`library_survives_storage_failure_test` («SOLO LECTURA») falla como root**,
  porque root escribe donde no debe. Con un usuario normal pasa. Para
  comprobarlo siendo root:
  `capsh --drop=cap_dac_override,cap_dac_read_search -- -c 'flutter test test/library_survives_storage_failure_test.dart'`
- **`test_tutorial_production_gate.py` falla**: busca `.png` y las tiras ya son
  `.jpg`.
- **El validador de guías marca 4 archivos**: `hemorragia_severa` y `rcp_adulto`,
  en ja y zh. Un quinto sí es tuyo.
- **Pruebas omitidas no son pruebas aprobadas.** Sin mapa, modelo ni motor local
  se saltan las que usan contenido real.

## Evidencia

Cierra con esto, en el PR o en la respuesta:

- **Comandos corridos** y su última línea real, no «todo pasa».
- **Qué viste**: la captura o la respuesta HTTP, y qué demuestra del cambio.
- **Antes y después**, si corregiste un fallo: cómo se reproducía y qué hace ahora.
- **Qué no probaste** y qué haría falta (un iPhone, dos teléfonos, un modelo).
- `git status --short` sin archivos ajenos a tu cambio.
