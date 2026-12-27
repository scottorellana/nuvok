# Ilustraciones de RCP de bebé

Fuentes de las dos imágenes de la guía `rcp_nino_bebe`. Son dibujos propios
hechos con código, sin generadores de imágenes ni material de terceros.

- `foto/` → `assets/emergency_guides/images/rcp_nino_bebe.jpg`
- `tira/` → `assets/emergency_guides/tutorials/rcp_nino_bebe.jpg`

Trabaja en una copia, porque los programas escriben a su lado:

```bash
cp -r scripts/illustrations/rcp_nino_bebe /tmp/rcp
cd /tmp/rcp/foto && node scene.js && node render.js   # pide playwright e ImageMagick
cd /tmp/rcp/tira && ./strip.sh                        # pide gcc e ImageMagick; unos 4 minutos
```

Antes de cambiar una imagen, que la mire alguien que no sepa qué intenta
enseñar y diga qué haría con sus manos. Así se descartaron dos versiones que
parecían correctas: una comprimía demasiado abajo y otra, con toda la palma.
La base de la mano y los pulgares van justo debajo de la línea de los pezones,
nunca sobre el abdomen. `strip.sh` imprime esa medida.
